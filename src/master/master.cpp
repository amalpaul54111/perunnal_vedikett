#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <HTTPClient.h>
#include <WiFiUdp.h>
#include "../common.h"

WebServer server(80);
WiFiUDP udp;

// Master configuration
struct MasterConfig {
  Layer layers[MAX_LAYERS];
  int layerCount;
  int globalDelay;
  int globalOnDuration;
  bool safetyEnabled;
  Channel channels[MAX_CHANNELS * (MAX_SLAVES + 1)]; // Master + all slaves
  int channelCount;
  SlaveInfo slaves[MAX_SLAVES];
  int slaveCount;
};

MasterConfig config;

// Master GPIO pins (using same safe pins as slaves for active-low relay compatibility)
const int MASTER_GPIO_PINS[] = {16, 17, 21, 23, 25, 26, 27, 32, 33};
const int MASTER_GPIO_COUNT = 9;

bool isFiring = false;
unsigned long firingStartTime = 0;
int currentLayer = 0;

// Function prototypes
void initializeMaster();
void loadConfiguration();
void saveConfiguration();
void setDefaultConfiguration();
void setupWebServer();
void handleFiringSequence();
void handleRoot();
void handleGetConfig();
void handleSaveConfig();
void handleGetChannels();
void handleUpdateChannels();
void handleFire();
void handleStop();
void handleStatus();
void handleNotFound();
void handleSlaveList();
void sendToSlave(int slaveId, MessageType type, int channelId = -1, bool state = false);
void discoverSlaves();
void checkSlaveHeartbeats();
String getIndexHTML();

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("=== ESP32 FIRING SYSTEM MASTER ===");
  
  // Initialize LittleFS
  if (!LittleFS.begin(true)) {
    Serial.println("Failed to mount LittleFS, attempting to format...");
    if (!LittleFS.begin(true)) {
      Serial.println("LittleFS initialization failed!");
      return;
    }
  }
  Serial.println("LittleFS mounted successfully");
  
  // Initialize master
  initializeMaster();
  
  // Load configuration
  loadConfiguration();
  Serial.print("Loaded configuration: ");
  Serial.print(config.layerCount);
  Serial.print(" layers, ");
  Serial.print(config.slaveCount);
  Serial.println(" slaves");
  
  // Setup WiFi Access Point
  WiFi.softAP(MASTER_SSID, MASTER_PASSWORD);
  IPAddress IP = WiFi.softAPIP();
  Serial.print("AP IP address: ");
  Serial.println(IP);
  
  // Setup UDP for slave discovery
  udp.begin(SLAVE_DISCOVERY_PORT);
  
  // Setup web server
  setupWebServer();
  
  server.begin();
  Serial.println("Master HTTP server started");
  Serial.println("Master system ready!");
}

void loop() {
  server.handleClient();
  
  // Handle slave discovery
  discoverSlaves();
  
  // Check slave heartbeats
  static unsigned long lastHeartbeatCheck = 0;
  if (millis() - lastHeartbeatCheck > 10000) { // Check every 10 seconds
    checkSlaveHeartbeats();
    lastHeartbeatCheck = millis();
  }
  
  if (isFiring) {
    handleFiringSequence();
  }
  
  // Safety check: ensure all pins stay HIGH when not firing
  static unsigned long lastGpioCheck = 0;
  if (millis() - lastGpioCheck > 5000) { // Check every 5 seconds
    if (!isFiring) {
      // Check master channels
      for (int i = 0; i < MASTER_GPIO_COUNT; i++) {
        if (digitalRead(MASTER_GPIO_PINS[i]) == LOW) {
          Serial.print("WARNING: Master GPIO ");
          Serial.print(MASTER_GPIO_PINS[i]);
          Serial.println(" went LOW (relay ON), forcing HIGH");
          digitalWrite(MASTER_GPIO_PINS[i], HIGH);
        }
      }
    }
    lastGpioCheck = millis();
  }
}

void initializeMaster() {
  Serial.println("Initializing Master GPIO pins:");
  
  // Initialize master GPIO pins
  for (int i = 0; i < MASTER_GPIO_COUNT && i < MAX_CHANNELS; i++) {
    pinMode(MASTER_GPIO_PINS[i], OUTPUT);
    digitalWrite(MASTER_GPIO_PINS[i], HIGH); // HIGH = OFF for active LOW relays
    
    config.channels[i].gpioPin = MASTER_GPIO_PINS[i];
    config.channels[i].enabled = false;
    config.channels[i].name = "Master CH " + String(i + 1);
    config.channels[i].slaveId = -1; // -1 indicates master channel
    
    Serial.print("  Master Channel ");
    Serial.print(i + 1);
    Serial.print(" -> GPIO ");
    Serial.println(MASTER_GPIO_PINS[i]);
  }
  
  config.channelCount = MASTER_GPIO_COUNT;
  
  // Initialize slaves array
  for (int i = 0; i < MAX_SLAVES; i++) {
    config.slaves[i].id = i;
    config.slaves[i].connected = false;
    config.slaves[i].lastHeartbeat = 0;
  }
  
  Serial.println("Master initialization complete");
}

void discoverSlaves() {
  int packetSize = udp.parsePacket();
  if (packetSize) {
    char packetBuffer[256];
    int len = udp.read(packetBuffer, 255);
    if (len > 0) {
      packetBuffer[len] = 0;
    }
    
    // Parse discovery message
    StaticJsonDocument<200> doc;
    if (deserializeJson(doc, packetBuffer) == DeserializationError::Ok) {
      int messageType = doc["type"].as<int>();
      
      if (messageType == MSG_DISCOVERY) {
        int slaveId = doc["slaveId"];
        String slaveName = doc["name"];
        String slaveIP = udp.remoteIP().toString();
        
        // Register slave
        if (slaveId >= 0 && slaveId < MAX_SLAVES) {
          bool wasAlreadyConnected = config.slaves[slaveId].connected;
          
          config.slaves[slaveId].ip = slaveIP;
          config.slaves[slaveId].name = slaveName;
          config.slaves[slaveId].connected = true;
          config.slaves[slaveId].lastHeartbeat = millis();
          
          Serial.print("Slave discovered: ");
          Serial.print(slaveName);
          Serial.print(" (ID: ");
          Serial.print(slaveId);
          Serial.print(", IP: ");
          Serial.print(slaveIP);
          Serial.println(")");
          
          // Add slave channels to channel list only if this is the first discovery
          if (!wasAlreadyConnected) {
            int channelIndex = config.channelCount;
            for (int i = 0; i < SLAVE_GPIO_COUNT; i++) {
              if (channelIndex < MAX_CHANNELS * (MAX_SLAVES + 1)) {
                config.channels[channelIndex].gpioPin = SLAVE_GPIO_PINS[i];
                config.channels[channelIndex].enabled = false;
                config.channels[channelIndex].name = "Slave" + String(slaveId) + " CH" + String(i + 1);
                config.channels[channelIndex].slaveId = slaveId;
                channelIndex++;
              }
            }
            config.channelCount = channelIndex;
            config.slaveCount++;
          }
        }
      } else if (messageType == MSG_HEARTBEAT) {
        int slaveId = doc["slaveId"];
        String slaveIP = udp.remoteIP().toString();
        
        // Update slave heartbeat
        if (slaveId >= 0 && slaveId < MAX_SLAVES && config.slaves[slaveId].connected) {
          config.slaves[slaveId].lastHeartbeat = millis();
          config.slaves[slaveId].ip = slaveIP; // Update IP in case it changed
        }
      }
    }
  }
}

void checkSlaveHeartbeats() {
  for (int i = 0; i < MAX_SLAVES; i++) {
    if (config.slaves[i].connected) {
      if (millis() - config.slaves[i].lastHeartbeat > 30000) { // 30 seconds timeout
        Serial.print("Slave ");
        Serial.print(i);
        Serial.println(" disconnected");
        config.slaves[i].connected = false;
        config.slaveCount--;
      }
    }
  }
}

void sendToSlave(int slaveId, MessageType type, int channelId, bool state) {
  if (slaveId < 0 || slaveId >= MAX_SLAVES || !config.slaves[slaveId].connected) {
    Serial.print("Cannot send to slave ");
    Serial.print(slaveId);
    Serial.println(" - not connected");
    return;
  }
  
  // Convert global channel ID to local slave channel ID
  int localChannelId = channelId;
  
  // Find the actual first channel index for this slave in the channels array
  int slaveFirstChannelIndex = -1;
  for (int i = 0; i < config.channelCount; i++) {
    if (config.channels[i].slaveId == slaveId) {
      slaveFirstChannelIndex = i;
      break;
    }
  }
  
  if (slaveFirstChannelIndex == -1) {
    Serial.print("No channels found for slave ");
    Serial.println(slaveId);
    return;
  }
  
  localChannelId = channelId - slaveFirstChannelIndex;
  
  Serial.print("Global channel ID: ");
  Serial.print(channelId);
  Serial.print(", Slave first channel index: ");
  Serial.print(slaveFirstChannelIndex);
  Serial.print(", Local channel ID: ");
  Serial.println(localChannelId);
  
  Serial.print("Sending to slave ");
  Serial.print(slaveId);
  Serial.print(" (IP: ");
  Serial.print(config.slaves[slaveId].ip);
  Serial.print(") - Channel: ");
  Serial.print(localChannelId);
  Serial.print(", Type: ");
  Serial.print(type);
  Serial.print(", State: ");
  Serial.println(state);
  
  // Validate local channel ID
  if (localChannelId < 0 || localChannelId >= SLAVE_GPIO_COUNT) {
    Serial.print("Invalid local channel ID: ");
    Serial.print(localChannelId);
    Serial.println(" - skipping command");
    return;
  }
  
  WiFiClient client;
  if (client.connect(config.slaves[slaveId].ip.c_str(), 80)) {
    StaticJsonDocument<200> doc;
    doc["type"] = type;
    doc["channelId"] = localChannelId;
    doc["state"] = state;
    doc["timestamp"] = millis();
    
    String jsonString;
    serializeJson(doc, jsonString);
    
    client.print(String("POST /command HTTP/1.1\r\n") +
                 "Host: " + config.slaves[slaveId].ip + "\r\n" +
                 "Content-Type: application/json\r\n" +
                 "Content-Length: " + jsonString.length() + "\r\n" +
                 "Connection: close\r\n\r\n" +
                 jsonString);
    
    // Wait for response
    unsigned long timeout = millis();
    while (client.available() == 0) {
      if (millis() - timeout > 2000) {
        Serial.println("Client timeout!");
        client.stop();
        return;
      }
    }
    
    // Read response
    while(client.available()) {
      String line = client.readStringUntil('\r');
      Serial.print("Slave response: ");
      Serial.println(line);
    }
    
    client.stop();
  } else {
    Serial.print("Failed to connect to slave ");
    Serial.print(slaveId);
    Serial.print(" at ");
    Serial.println(config.slaves[slaveId].ip);
  }
}

void setupWebServer() {
  server.on("/", HTTP_GET, handleRoot);
  server.on("/config", HTTP_GET, handleGetConfig);
  server.on("/config", HTTP_POST, handleSaveConfig);
  server.on("/channels", HTTP_GET, handleGetChannels);
  server.on("/channels", HTTP_POST, handleUpdateChannels);
  server.on("/fire", HTTP_POST, handleFire);
  server.on("/stop", HTTP_POST, handleStop);
  server.on("/status", HTTP_GET, handleStatus);
  server.on("/slaves", HTTP_GET, handleSlaveList);
  server.onNotFound(handleNotFound);
}

void handleRoot() {
  String html = getIndexHTML();
  server.send(200, "text/html", html);
}

void handleSlaveList() {
  StaticJsonDocument<512> doc;
  JsonArray slaves = doc.createNestedArray("slaves");
  
  for (int i = 0; i < MAX_SLAVES; i++) {
    if (config.slaves[i].connected) {
      JsonObject slave = slaves.createNestedObject();
      slave["id"] = config.slaves[i].id;
      slave["name"] = config.slaves[i].name;
      slave["ip"] = config.slaves[i].ip;
      slave["connected"] = config.slaves[i].connected;
    }
  }
  
  String response;
  serializeJson(doc, response);
  server.send(200, "application/json", response);
}

void handleGetConfig() {
  StaticJsonDocument<2048> doc;
  
  doc["layerCount"] = config.layerCount;
  doc["globalDelay"] = config.globalDelay;
  doc["globalOnDuration"] = config.globalOnDuration;
  doc["safetyEnabled"] = config.safetyEnabled;
  
  JsonArray layers = doc.createNestedArray("layers");
  for (int i = 0; i < config.layerCount; i++) {
    JsonObject layer = layers.createNestedObject();
    layer["delayMs"] = config.layers[i].delayMs;
    JsonArray channels = layer.createNestedArray("channels");
    for (int j = 0; j < config.layers[i].channelCount; j++) {
      channels.add(config.layers[i].channels[j]);
    }
  }
  
  String response;
  serializeJson(doc, response);
  server.send(200, "application/json", response);
}

void handleGetChannels() {
  StaticJsonDocument<4096> doc;
  JsonArray channelArray = doc.createNestedArray("channels");
  
  for (int i = 0; i < config.channelCount; i++) {
    JsonObject channel = channelArray.createNestedObject();
    channel["id"] = i;
    channel["gpioPin"] = config.channels[i].gpioPin;
    channel["enabled"] = config.channels[i].enabled;
    channel["name"] = config.channels[i].name;
    channel["slaveId"] = config.channels[i].slaveId;
  }
  
  String response;
  serializeJson(doc, response);
  server.send(200, "application/json", response);
}

void handleUpdateChannels() {
  String body = server.arg("plain");
  StaticJsonDocument<2048> doc;
  
  if (deserializeJson(doc, body) != DeserializationError::Ok) {
    server.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
    return;
  }
  
  JsonArray channelArray = doc["channels"];
  for (int i = 0; i < channelArray.size() && i < config.channelCount; i++) {
    JsonObject channel = channelArray[i];
    bool newEnabledState = channel["enabled"];
    String newName = channel["name"].as<String>();
    
    // Check if enabled state changed for slave channels
    if (config.channels[i].enabled != newEnabledState && config.channels[i].slaveId >= 0) {
      // Send configuration update to slave
      int slaveId = config.channels[i].slaveId;
      
      Serial.print("Sending config update to slave ");
      Serial.print(slaveId);
      Serial.print(" - Global Channel: ");
      Serial.print(i);
      Serial.print(", Enabled: ");
      Serial.println(newEnabledState);
      
      // Pass the global channel ID (i) to sendToSlave
      sendToSlave(slaveId, MSG_CONFIG, i, newEnabledState);
    }
    
    config.channels[i].enabled = newEnabledState;
    config.channels[i].name = newName;
  }
  
  server.send(200, "application/json", "{\"status\":\"updated\"}");
}

void handleSaveConfig() {
  String body = server.arg("plain");
  StaticJsonDocument<2048> doc;
  
  if (deserializeJson(doc, body) != DeserializationError::Ok) {
    server.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
    return;
  }
  
  config.layerCount = doc["layerCount"] | 1;
  config.globalDelay = doc["globalDelay"] | 1000;
  config.globalOnDuration = doc["globalOnDuration"] | 1000;
  config.safetyEnabled = doc["safetyEnabled"] | true;
  
  if (config.layerCount <= 0 || config.layerCount > MAX_LAYERS) {
    server.send(400, "application/json", "{\"error\":\"Invalid layerCount\"}");
    return;
  }
  
  if (config.globalOnDuration < 100 || config.globalOnDuration > 10000) {
    config.globalOnDuration = 1000;
  }
  
  JsonArray layers = doc["layers"];
  for (int i = 0; i < config.layerCount && i < MAX_LAYERS; i++) {
    JsonObject layer = layers[i];
    config.layers[i].delayMs = layer["delayMs"] | 1000;
    
    if (config.layers[i].delayMs < 0 || config.layers[i].delayMs > 60000) {
      config.layers[i].delayMs = 1000;
    }
    
    JsonArray channels = layer["channels"];
    config.layers[i].channelCount = min((int)channels.size(), MAX_CHANNELS);
    for (int j = 0; j < config.layers[i].channelCount; j++) {
      int channelId = channels[j];
      if (channelId >= 0 && channelId < config.channelCount) {
        config.layers[i].channels[j] = channelId;
      } else {
        config.layers[i].channels[j] = 0;
      }
    }
  }
  
  saveConfiguration();
  server.send(200, "application/json", "{\"status\":\"saved\"}");
}

void handleFire() {
  if (isFiring) {
    server.send(400, "application/json", "{\"error\":\"Already firing\"}");
    return;
  }
  
  if (config.safetyEnabled) {
    server.send(400, "application/json", "{\"error\":\"Safety enabled\"}");
    return;
  }
  
  Serial.println("=== MASTER FIRING SEQUENCE STARTED ===");
  Serial.print("Total layers: ");
  Serial.println(config.layerCount);
  
  isFiring = true;
  currentLayer = 0;
  firingStartTime = millis();
  
  server.send(200, "application/json", "{\"status\":\"firing started\"}");
}

void handleStop() {
  isFiring = false;
  
  // Turn off all master channels
  for (int i = 0; i < MASTER_GPIO_COUNT; i++) {
    digitalWrite(MASTER_GPIO_PINS[i], HIGH);
  }
  
  // Send stop command to all slaves
  for (int i = 0; i < MAX_SLAVES; i++) {
    if (config.slaves[i].connected) {
      sendToSlave(i, MSG_STOP);
    }
  }
  
  server.send(200, "application/json", "{\"status\":\"stopped\"}");
}

void handleStatus() {
  StaticJsonDocument<256> doc;
  doc["isFiring"] = isFiring;
  doc["currentLayer"] = currentLayer;
  doc["safetyEnabled"] = config.safetyEnabled;
  doc["slaveCount"] = config.slaveCount;
  
  String response;
  serializeJson(doc, response);
  server.send(200, "application/json", response);
}

void handleNotFound() {
  server.send(404, "text/plain", "Not found");
}

void handleFiringSequence() {
  static enum { LAYER_OFF, LAYER_ON, LAYER_DELAY } layerState = LAYER_OFF;
  static unsigned long stateStartTime = 0;
  static bool firstRun = true;
  
  if (firstRun) {
    layerState = LAYER_OFF;
    stateStartTime = millis();
    firstRun = false;
  }
  
  if (currentLayer >= config.layerCount) {
    Serial.println("Master firing sequence complete");
    isFiring = false;
    currentLayer = 0;
    firstRun = true;
    
    // Turn off all master channels
    for (int i = 0; i < MASTER_GPIO_COUNT; i++) {
      digitalWrite(MASTER_GPIO_PINS[i], HIGH);
    }
    
    // Send stop to all slaves
    for (int i = 0; i < MAX_SLAVES; i++) {
      if (config.slaves[i].connected) {
        sendToSlave(i, MSG_STOP);
      }
    }
    
    return;
  }
  
  switch (layerState) {
    case LAYER_OFF:
      // Turn off previous layer channels
      if (currentLayer > 0) {
        for (int i = 0; i < config.layers[currentLayer - 1].channelCount; i++) {
          int channelId = config.layers[currentLayer - 1].channels[i];
          if (channelId >= 0 && channelId < config.channelCount) {
            int slaveId = config.channels[channelId].slaveId;
            if (slaveId == -1) {
              // Master channel
              digitalWrite(config.channels[channelId].gpioPin, HIGH);
            } else {
              // Slave channel
              sendToSlave(slaveId, MSG_FIRE, channelId, false);
            }
          }
        }
      }
      
      // Turn on current layer channels
      for (int i = 0; i < config.layers[currentLayer].channelCount; i++) {
        int channelId = config.layers[currentLayer].channels[i];
        if (channelId >= 0 && channelId < config.channelCount) {
          int slaveId = config.channels[channelId].slaveId;
          if (slaveId == -1) {
            // Master channel
            digitalWrite(config.channels[channelId].gpioPin, LOW);
          } else {
            // Slave channel
            sendToSlave(slaveId, MSG_FIRE, channelId, true);
          }
        }
      }
      
      layerState = LAYER_ON;
      stateStartTime = millis();
      break;
      
    case LAYER_ON:
      if (millis() - stateStartTime >= (unsigned long)config.globalOnDuration) {
        // Turn off current layer channels
        for (int i = 0; i < config.layers[currentLayer].channelCount; i++) {
          int channelId = config.layers[currentLayer].channels[i];
          if (channelId >= 0 && channelId < config.channelCount) {
            int slaveId = config.channels[channelId].slaveId;
            if (slaveId == -1) {
              // Master channel
              digitalWrite(config.channels[channelId].gpioPin, HIGH);
            } else {
              // Slave channel
              sendToSlave(slaveId, MSG_FIRE, channelId, false);
            }
          }
        }
        
        layerState = LAYER_DELAY;
        stateStartTime = millis();
      }
      break;
      
    case LAYER_DELAY:
      if (millis() - stateStartTime >= (unsigned long)config.layers[currentLayer].delayMs) {
        currentLayer++;
        layerState = LAYER_OFF;
        stateStartTime = millis();
      }
      break;
  }
}

void saveConfiguration() {
  File file = LittleFS.open("/master_config.json", "w");
  if (!file) {
    Serial.println("Failed to open master config file for writing");
    return;
  }
  
  StaticJsonDocument<2048> doc;
  doc["layerCount"] = config.layerCount;
  doc["globalDelay"] = config.globalDelay;
  doc["globalOnDuration"] = config.globalOnDuration;
  doc["safetyEnabled"] = config.safetyEnabled;
  
  JsonArray layers = doc.createNestedArray("layers");
  for (int i = 0; i < config.layerCount; i++) {
    JsonObject layer = layers.createNestedObject();
    layer["delayMs"] = config.layers[i].delayMs;
    JsonArray channels = layer.createNestedArray("channels");
    for (int j = 0; j < config.layers[i].channelCount; j++) {
      channels.add(config.layers[i].channels[j]);
    }
  }
  
  String jsonString;
  serializeJson(doc, jsonString);
  file.print(jsonString);
  file.close();
}

void loadConfiguration() {
  File file = LittleFS.open("/master_config.json", "r");
  if (!file) {
    Serial.println("No master config file found, using defaults");
    setDefaultConfiguration();
    return;
  }
  
  String content = file.readString();
  file.close();
  
  StaticJsonDocument<2048> doc;
  if (deserializeJson(doc, content) != DeserializationError::Ok) {
    Serial.println("Failed to parse master config file, using defaults");
    setDefaultConfiguration();
    return;
  }
  
  config.layerCount = doc["layerCount"] | 1;
  config.globalDelay = doc["globalDelay"] | 1000;
  config.globalOnDuration = doc["globalOnDuration"] | 1000;
  config.safetyEnabled = doc["safetyEnabled"] | true;
  
  if (config.layerCount <= 0 || config.layerCount > MAX_LAYERS) {
    setDefaultConfiguration();
    return;
  }
  
  if (config.globalOnDuration < 100 || config.globalOnDuration > 10000) {
    config.globalOnDuration = 1000;
  }
  
  JsonArray layers = doc["layers"];
  for (int i = 0; i < config.layerCount && i < MAX_LAYERS; i++) {
    JsonObject layer = layers[i];
    config.layers[i].delayMs = layer["delayMs"] | 1000;
    
    if (config.layers[i].delayMs < 0 || config.layers[i].delayMs > 60000) {
      config.layers[i].delayMs = 1000;
    }
    
    JsonArray channels = layer["channels"];
    config.layers[i].channelCount = min((int)channels.size(), MAX_CHANNELS);
    for (int j = 0; j < config.layers[i].channelCount; j++) {
      int channelId = channels[j];
      if (channelId >= 0 && channelId < config.channelCount) {
        config.layers[i].channels[j] = channelId;
      } else {
        config.layers[i].channels[j] = 0;
      }
    }
  }
}

void setDefaultConfiguration() {
  config.layerCount = 1;
  config.globalDelay = 1000;
  config.globalOnDuration = 1000;
  config.safetyEnabled = true;
  config.layers[0].delayMs = 1000;
  config.layers[0].channelCount = 0;
}

String getIndexHTML() {
  File file = LittleFS.open("/index.html", "r");
  if (!file) {
    return "<html><body><h1>Error: index.html not found</h1></body></html>";
  }
  
  String content = file.readString();
  file.close();
  return content;
}

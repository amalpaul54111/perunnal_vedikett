#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <HTTPClient.h>
#include <WiFiUdp.h>
#include "../common.h"

WebServer server(80);
WiFiUDP udp;

// Slave configuration
struct SlaveConfig {
  int slaveId;
  String slaveName;
  Channel channels[MAX_CHANNELS];
  int channelCount;
  bool connected;
  String masterIP;
  unsigned long lastHeartbeat;
};

SlaveConfig config;

bool isFiring = false;
unsigned long lastDiscoveryTime = 0;
unsigned long lastHeartbeatTime = 0;

// Function prototypes
void initializeSlave();
void loadConfiguration();
void saveConfiguration();
void setDefaultConfiguration();
void setupWebServer();
void handleRoot();
void handleCommand();
void handleStatus();
void handleNotFound();
void broadcastDiscovery();
void sendHeartbeat();
void turnChannelOn(int channelId);
void turnChannelOff(int channelId);
void emergencyStop();
String getIndexHTML();

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("=== ESP32 FIRING SYSTEM SLAVE ===");
  
  // Initialize LittleFS
  if (!LittleFS.begin(true)) {
    Serial.println("Failed to mount LittleFS, attempting to format...");
    if (!LittleFS.begin(true)) {
      Serial.println("LittleFS initialization failed!");
      return;
    }
  }
  Serial.println("LittleFS mounted successfully");
  
  // Initialize slave
  initializeSlave();
  
  // Load configuration
  loadConfiguration();
  Serial.print("Slave ID: ");
  Serial.print(config.slaveId);
  Serial.print(", Name: ");
  Serial.println(config.slaveName);
  
  // Connect to master WiFi
  Serial.println("Connecting to master WiFi...");
  WiFi.begin(MASTER_SSID, MASTER_PASSWORD);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nConnected to master!");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
    config.connected = true;
    config.masterIP = WiFi.gatewayIP().toString();
    
    // Send discovery broadcast immediately upon connection
    Serial.println("Sending immediate discovery broadcast...");
    broadcastDiscovery();
    lastDiscoveryTime = millis();
  } else {
    Serial.println("\nFailed to connect to master!");
    config.connected = false;
  }
  
  // Setup web server
  setupWebServer();
  
  server.begin();
  Serial.println("Slave HTTP server started");
  Serial.println("Slave system ready!");
}

void loop() {
  server.handleClient();
  
  // Broadcast discovery every 30 seconds
  if (millis() - lastDiscoveryTime > 30000) {
    broadcastDiscovery();
    lastDiscoveryTime = millis();
  }
  
  // Send heartbeat every 15 seconds
  if (millis() - lastHeartbeatTime > 15000) {
    sendHeartbeat();
    lastHeartbeatTime = millis();
  }
  
  // Check WiFi connection with more tolerant logic
  static unsigned long disconnectStartTime = 0;
  if (WiFi.status() != WL_CONNECTED) {
    if (disconnectStartTime == 0) {
      disconnectStartTime = millis();
    }
    
    // Only trigger emergency stop after 5 seconds of disconnection
    if (millis() - disconnectStartTime > 5000) {
      if (config.connected) {
        Serial.println("Lost connection to master for 5+ seconds!");
        config.connected = false;
        emergencyStop();
      }
    }
    
    // Try to reconnect
    static unsigned long lastReconnectAttempt = 0;
    if (millis() - lastReconnectAttempt > 10000) {
      Serial.println("Attempting to reconnect...");
      WiFi.begin(MASTER_SSID, MASTER_PASSWORD);
      lastReconnectAttempt = millis();
    }
  } else {
    disconnectStartTime = 0; // Reset timer when reconnected
    if (!config.connected) {
      Serial.println("Reconnected to master!");
      config.connected = true;
      config.masterIP = WiFi.gatewayIP().toString();
      broadcastDiscovery();
    }
  }
  
  // Safety check: ensure all pins stay HIGH when not firing
  static unsigned long lastGpioCheck = 0;
  if (millis() - lastGpioCheck > 5000) { // Check every 5 seconds
    if (!isFiring) {
      for (int i = 0; i < config.channelCount; i++) {
        if (digitalRead(config.channels[i].gpioPin) == LOW) {
          Serial.print("WARNING: GPIO ");
          Serial.print(config.channels[i].gpioPin);
          Serial.println(" went LOW (relay ON), forcing HIGH");
          digitalWrite(config.channels[i].gpioPin, HIGH);
        }
      }
    }
    lastGpioCheck = millis();
  }
}

void initializeSlave() {
  Serial.println("Initializing Slave GPIO pins:");
  
  // Initialize slave GPIO pins
  for (int i = 0; i < SLAVE_GPIO_COUNT && i < MAX_CHANNELS; i++) {
    pinMode(SLAVE_GPIO_PINS[i], OUTPUT);
    digitalWrite(SLAVE_GPIO_PINS[i], HIGH); // HIGH = OFF for active LOW relays
    
    config.channels[i].gpioPin = SLAVE_GPIO_PINS[i];
    config.channels[i].enabled = false;
    char channelBuffer[20];
    snprintf(channelBuffer, sizeof(channelBuffer), "Slave CH %d", i + 1);
    config.channels[i].name = String(channelBuffer);
    config.channels[i].slaveId = config.slaveId;
    
    Serial.print("  Slave Channel ");
    Serial.print(i + 1);
    Serial.print(" -> GPIO ");
    Serial.println(SLAVE_GPIO_PINS[i]);
  }
  
  config.channelCount = SLAVE_GPIO_COUNT;
  
  Serial.println("Slave initialization complete");
}

void broadcastDiscovery() {
  if (!config.connected) {
    return;
  }
  
  StaticJsonDocument<200> doc;
  doc["type"] = (int)MSG_DISCOVERY;
  doc["slaveId"] = config.slaveId;
  doc["name"] = config.slaveName;
  doc["ip"] = WiFi.localIP().toString();
  
  String jsonString;
  serializeJson(doc, jsonString);
  
  // Broadcast to master
  udp.beginPacket(config.masterIP.c_str(), SLAVE_DISCOVERY_PORT);
  udp.write((uint8_t*)jsonString.c_str(), jsonString.length());
  udp.endPacket();
  
  Serial.print("Discovery broadcast sent: ");
  Serial.println(jsonString);
}

void sendHeartbeat() {
  if (!config.connected) {
    return;
  }
  
  StaticJsonDocument<200> doc;
  doc["type"] = (int)MSG_HEARTBEAT;
  doc["slaveId"] = config.slaveId;
  doc["timestamp"] = millis();
  
  String jsonString;
  serializeJson(doc, jsonString);
  
  udp.beginPacket(config.masterIP.c_str(), SLAVE_DISCOVERY_PORT);
  udp.write((uint8_t*)jsonString.c_str(), jsonString.length());
  udp.endPacket();
}

void setupWebServer() {
  server.on("/", HTTP_GET, handleRoot);
  server.on("/command", HTTP_POST, handleCommand);
  server.on("/status", HTTP_GET, handleStatus);
  server.on("/test", HTTP_GET, []() {
    Serial.println("Test endpoint accessed - slave web server is working!");
    server.send(200, "text/plain", "Slave web server is working!");
  });
  server.onNotFound(handleNotFound);
}

void handleRoot() {
  String html = getIndexHTML();
  server.send(200, "text/html", html);
}

void handleCommand() {
  String body = server.arg("plain");
  Serial.print("Received command: ");
  Serial.println(body);
  
  StaticJsonDocument<200> doc;
  
  if (deserializeJson(doc, body) != DeserializationError::Ok) {
    Serial.println("Invalid JSON received");
    server.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
    return;
  }
  
  MessageType type = doc["type"];
  int channelId = doc["channelId"] | -1;
  bool state = doc["state"] | false;
  
  Serial.print("Processing command - Type: ");
  Serial.print(type);
  Serial.print(", Channel: ");
  Serial.print(channelId);
  Serial.print(", State: ");
  Serial.println(state);
  
  switch (type) {
    case MSG_FIRE:
      if (channelId >= 0 && channelId < config.channelCount) {
        if (state) {
          turnChannelOn(channelId);
        } else {
          turnChannelOff(channelId);
        }
        server.send(200, "application/json", "{\"status\":\"ok\"}");
      } else {
        Serial.print("Invalid channel ID: ");
        Serial.println(channelId);
        server.send(400, "application/json", "{\"error\":\"Invalid channel\"}");
      }
      break;
      
    case MSG_CONFIG:
      if (channelId >= 0 && channelId < config.channelCount) {
        config.channels[channelId].enabled = state;
        Serial.print("Channel ");
        Serial.print(channelId);
        Serial.print(" (GPIO ");
        Serial.print(config.channels[channelId].gpioPin);
        Serial.println(") enabled state updated to: " + String(state ? "true" : "false"));
        server.send(200, "application/json", "{\"status\":\"ok\"}");
      } else {
        Serial.print("Invalid channel ID for config: ");
        Serial.println(channelId);
        server.send(400, "application/json", "{\"error\":\"Invalid channel\"}");
      }
      break;
      
    case MSG_STOP:
      Serial.println("Received STOP command");
      emergencyStop();
      server.send(200, "application/json", "{\"status\":\"stopped\"}");
      break;
      
    default:
      Serial.print("Unknown command type: ");
      Serial.println(type);
      server.send(400, "application/json", "{\"error\":\"Unknown command\"}");
      break;
  }
}

void handleStatus() {
  StaticJsonDocument<512> doc;
  doc["slaveId"] = config.slaveId;
  doc["slaveName"] = config.slaveName;
  doc["connected"] = config.connected;
  doc["isFiring"] = isFiring;
  doc["ip"] = WiFi.localIP().toString();
  
  JsonArray channels = doc.createNestedArray("channels");
  for (int i = 0; i < config.channelCount; i++) {
    JsonObject channel = channels.createNestedObject();
    channel["id"] = i;
    channel["gpioPin"] = config.channels[i].gpioPin;
    channel["enabled"] = config.channels[i].enabled;
    channel["name"] = config.channels[i].name;
    channel["state"] = (digitalRead(config.channels[i].gpioPin) == LOW); // LOW = ON
  }
  
  String response;
  serializeJson(doc, response);
  server.send(200, "application/json", response);
}

void handleNotFound() {
  server.send(404, "text/plain", "Not found");
}

void turnChannelOn(int channelId) {
  if (channelId >= 0 && channelId < config.channelCount) {
    if (config.channels[channelId].enabled) {
      digitalWrite(config.channels[channelId].gpioPin, LOW); // LOW = ON
      isFiring = true;
      Serial.print("Channel ");
      Serial.print(channelId);
      Serial.print(" (GPIO ");
      Serial.print(config.channels[channelId].gpioPin);
      Serial.println(") turned ON");
    } else {
      Serial.print("Channel ");
      Serial.print(channelId);
      Serial.print(" (GPIO ");
      Serial.print(config.channels[channelId].gpioPin);
      Serial.println(") NOT fired - channel disabled");
    }
  }
}

void turnChannelOff(int channelId) {
  if (channelId >= 0 && channelId < config.channelCount) {
    digitalWrite(config.channels[channelId].gpioPin, HIGH); // HIGH = OFF
    Serial.print("Channel ");
    Serial.print(channelId);
    Serial.print(" (GPIO ");
    Serial.print(config.channels[channelId].gpioPin);
    Serial.println(") turned OFF");
  }
}

void emergencyStop() {
  Serial.println("EMERGENCY STOP - Turning off all channels");
  isFiring = false;
  
  for (int i = 0; i < config.channelCount; i++) {
    digitalWrite(config.channels[i].gpioPin, HIGH); // HIGH = OFF
  }
}

void saveConfiguration() {
  File file = LittleFS.open("/slave_config.json", "w");
  if (!file) {
    Serial.println("Failed to open slave config file for writing");
    return;
  }
  
  StaticJsonDocument<512> doc;
  doc["slaveId"] = config.slaveId;
  doc["slaveName"] = config.slaveName;
  
  JsonArray channels = doc.createNestedArray("channels");
  for (int i = 0; i < config.channelCount; i++) {
    JsonObject channel = channels.createNestedObject();
    channel["gpioPin"] = config.channels[i].gpioPin;
    channel["enabled"] = config.channels[i].enabled;
    channel["name"] = config.channels[i].name;
  }
  
  String jsonString;
  serializeJson(doc, jsonString);
  file.print(jsonString);
  file.close();
}

void loadConfiguration() {
  File file = LittleFS.open("/slave_config.json", "r");
  if (!file) {
    Serial.println("No slave config file found, using defaults");
    setDefaultConfiguration();
    return;
  }
  
  String content = file.readString();
  file.close();
  
  StaticJsonDocument<512> doc;
  if (deserializeJson(doc, content) != DeserializationError::Ok) {
    Serial.println("Failed to parse slave config file, using defaults");
    setDefaultConfiguration();
    return;
  }
  
  config.slaveId = doc["slaveId"] | 0;
  if (doc["slaveName"].is<String>()) {
    config.slaveName = doc["slaveName"].as<String>();
  } else {
    char nameBuffer[20];
    snprintf(nameBuffer, sizeof(nameBuffer), "Slave%d", config.slaveId);
    config.slaveName = String(nameBuffer);
  }
  
  JsonArray channels = doc["channels"];
  for (int i = 0; i < channels.size() && i < config.channelCount; i++) {
    JsonObject channel = channels[i];
    config.channels[i].enabled = channel["enabled"] | false;
    if (channel["name"].is<String>()) {
      config.channels[i].name = channel["name"].as<String>();
    }
  }
}

void setDefaultConfiguration() {
  // Set slave ID based on last octet of MAC (for uniqueness)
  uint64_t mac = ESP.getEfuseMac();
  config.slaveId = (mac >> 40) & 0xFF; // Use last byte of MAC
  config.slaveId = config.slaveId % MAX_SLAVES; // Ensure within range
  
  char nameBuffer[20];
  snprintf(nameBuffer, sizeof(nameBuffer), "Slave%d", config.slaveId);
  config.slaveName = String(nameBuffer);
  
  for (int i = 0; i < config.channelCount; i++) {
    config.channels[i].enabled = false;
    char channelBuffer[20];
    snprintf(channelBuffer, sizeof(channelBuffer), "Slave CH %d", i + 1);
    config.channels[i].name = String(channelBuffer);
  }
}

String getIndexHTML() {
  return "<!DOCTYPE html>"
         "<html>"
         "<head>"
         "    <title>Firing System Slave)</title>"
         "    <meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">"
         "    <style>"
         "        body { font-family: Arial; margin: 20px; }"
         "        .status { background: #f0f0f0; padding: 10px; border-radius: 5px; }"
         "        .channel { margin: 10px 0; padding: 10px; border: 1px solid #ccc; border-radius: 5px; }"
         "        .on { background: #ffcccc; }"
         "        .off { background: #ccffcc; }"
         "    </style>"
         "</head>"
         "<body>"
         "    <h1>Firing System Slave)</h1>"
         "    <div class=\"status\" id=\"status\">Loading...</div>"
         "    <div id=\"channels\"></div>"
         "    "
         "    <script>"
         "        function updateStatus() {"
         "            fetch('/status')"
         "                .then(response => response.json())"
         "                .then(data => {"
         "                    document.getElementById('status').innerHTML = "
         "                        'Slave ID: ' + data.slaveId + '<br>' +"
         "                        'Name: ' + data.slaveName + '<br>' +"
         "                        'IP: ' + data.ip + '<br>' +"
         "                        'Connected: ' + (data.connected ? 'Yes' : 'No') + '<br>' +"
         "                        'Firing: ' + (data.isFiring ? 'Yes' : 'No');"
         "                    "
         "                    const channelsDiv = document.getElementById('channels');"
         "                    channelsDiv.innerHTML = '';"
         "                    "
         "                    data.channels.forEach(channel => {"
         "                        const div = document.createElement('div');"
         "                        div.className = 'channel ' + (channel.state ? 'on' : 'off');"
         "                        div.innerHTML = "
         "                            channel.name + ' (GPIO ' + channel.gpioPin + ') - ' +"
         "                            (channel.state ? 'ON' : 'OFF') + "
         "                            (channel.enabled ? ' [Enabled]' : ' [Disabled]');"
         "                        channelsDiv.appendChild(div);"
         "                    });"
         "                });"
         "        }"
         "        "
         "        setInterval(updateStatus, 1000);"
         "        updateStatus();"
         "    </script>"
         "</body>"
         "</html>";
}

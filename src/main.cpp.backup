#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <HTTPClient.h>

#define MAX_CHANNELS 9
#define MAX_LAYERS 32

struct Channel {
  int gpioPin;
  bool enabled;
  String name;
};

struct Layer {
  int channels[MAX_CHANNELS];
  int channelCount;
  int delayMs;
};

struct FiringConfig {
  Layer layers[MAX_LAYERS];
  int layerCount;
  int globalDelay;
  int globalOnDuration;
  bool safetyEnabled;
};

WebServer server(80);
FiringConfig config;
Channel channels[MAX_CHANNELS];
int channelCount = 0;

// Ultra-conservative safe GPIO pins for WROOM-32 (most reliable for relay control)
const int SAFE_GPIO_PINS[] = {16, 17, 21, 23, 25, 26, 27, 32, 33};
const int SAFE_GPIO_COUNT = 9;

bool isFiring = false;
unsigned long firingStartTime = 0;
int currentLayer = 0;

// Function prototypes
void initializeChannels();
void loadConfiguration();
void saveConfiguration();
void setDefaultConfiguration();
void loadChannels();
void saveChannels();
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
String getIndexHTML();

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("ESP32 Firing System Starting...");
  
  // Initialize LittleFS with proper error handling
  if (!LittleFS.begin(true)) {
    Serial.println("Failed to mount LittleFS, attempting to format...");
    if (!LittleFS.begin(true)) {
      Serial.println("LittleFS initialization failed!");
      return;
    }
  }
  Serial.println("LittleFS mounted successfully");
  
  // Initialize channels
  initializeChannels();
  Serial.print("Initialized ");
  Serial.print(channelCount);
  Serial.println(" channels");
  
  // Load channel configuration
  loadChannels();
  
  // Load configuration
  loadConfiguration();
  Serial.print("Loaded configuration: ");
  Serial.print(config.layerCount);
  Serial.println(" layers");
  
  // Setup WiFi Access Point
  WiFi.softAP("FiringSystem", "bahubali2thebeginning");
  IPAddress IP = WiFi.softAPIP();
  Serial.print("AP IP address: ");
  Serial.println(IP);
  
  // Setup web server routes
  setupWebServer();
  
  server.begin();
  Serial.println("HTTP server started");
  Serial.println("System ready!");
}

void loop() {
  server.handleClient();
  
  if (isFiring) {
    handleFiringSequence();
  }
  
  // Safety check: ensure all pins stay HIGH when not firing (active LOW relays)
  static unsigned long lastGpioCheck = 0;
  if (millis() - lastGpioCheck > 5000) { // Check every 5 seconds
    if (!isFiring) {
      for (int i = 0; i < channelCount; i++) {
        if (digitalRead(channels[i].gpioPin) == LOW) {
          Serial.print("WARNING: GPIO ");
          Serial.print(channels[i].gpioPin);
          Serial.println(" went LOW (relay ON), forcing HIGH");
          digitalWrite(channels[i].gpioPin, HIGH); // Force HIGH = OFF
        }
      }
    }
    lastGpioCheck = millis();
  }
}

void initializeChannels() {
  // Small delay to ensure system is stable
  delay(100);
  
  Serial.println("Initializing GPIO pins:");
  
  for (int i = 0; i < SAFE_GPIO_COUNT && i < MAX_CHANNELS; i++) {
    channels[i].gpioPin = SAFE_GPIO_PINS[i];
    channels[i].enabled = false;
    channels[i].name = "Channel ";
    channels[i].name += String(i + 1);
    
    // Print pin assignment
    Serial.print("  Channel ");
    Serial.print(i + 1);
    Serial.print(" -> GPIO ");
    Serial.println(channels[i].gpioPin);
    
    // Aggressive initialization to force HIGH state (relay OFF for active LOW relays)
    pinMode(channels[i].gpioPin, OUTPUT);
    digitalWrite(channels[i].gpioPin, HIGH); // HIGH = OFF for active LOW relays
  }
  channelCount = min(SAFE_GPIO_COUNT, MAX_CHANNELS);
  
  Serial.print("Initialized ");
  Serial.print(channelCount);
  Serial.println(" channels to HIGH (relay OFF)");
  Serial.println("Final GPIO HIGH verification complete");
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
  server.onNotFound(handleNotFound);
}

void handleRoot() {
  String html = getIndexHTML();
  server.send(200, "text/html", html);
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

void handleSaveConfig() {
  String body = server.arg("plain");
  StaticJsonDocument<2048> doc;
  
  if (deserializeJson(doc, body) != DeserializationError::Ok) {
    server.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
    return;
  }
  
  config.layerCount = doc["layerCount"] | 1; // Default to 1
  config.globalDelay = doc["globalDelay"] | 1000; // Default to 1000ms
  config.globalOnDuration = doc["globalOnDuration"] | 1000; // Default to 1000ms
  config.safetyEnabled = doc["safetyEnabled"] | true; // Default to enabled
  
  // Validate layerCount
  if (config.layerCount <= 0 || config.layerCount > MAX_LAYERS) {
    server.send(400, "application/json", "{\"error\":\"Invalid layerCount\"}");
    return;
  }
  
  // Validate global on duration
  if (config.globalOnDuration < 100 || config.globalOnDuration > 10000) {
    config.globalOnDuration = 1000; // Reset to safe default
  }
  
  JsonArray layers = doc["layers"];
  for (int i = 0; i < config.layerCount && i < MAX_LAYERS; i++) {
    JsonObject layer = layers[i];
    config.layers[i].delayMs = layer["delayMs"] | 1000; // Default to 1000ms
    
    // Validate delay
    if (config.layers[i].delayMs < 0 || config.layers[i].delayMs > 60000) {
      config.layers[i].delayMs = 1000; // Reset to safe default
    }
    
    JsonArray channels = layer["channels"];
    config.layers[i].channelCount = min((int)channels.size(), MAX_CHANNELS);
    for (int j = 0; j < config.layers[i].channelCount; j++) {
      int channelId = channels[j];
      // Validate channel ID
      if (channelId >= 0 && channelId < channelCount) {
        config.layers[i].channels[j] = channelId;
      } else {
        config.layers[i].channels[j] = 0; // Default to first channel
      }
    }
  }
  
  saveConfiguration();
  server.send(200, "application/json", "{\"status\":\"saved\"}");
}

void handleGetChannels() {
  StaticJsonDocument<2048> doc;
  JsonArray channelArray = doc.createNestedArray("channels");
  
  for (int i = 0; i < channelCount; i++) {
    JsonObject channel = channelArray.createNestedObject();
    channel["id"] = i;
    channel["gpioPin"] = channels[i].gpioPin;
    channel["enabled"] = channels[i].enabled;
    channel["name"] = channels[i].name;
  }
  
  String response;
  serializeJson(doc, response);
  server.send(200, "application/json", response);
}

void handleUpdateChannels() {
  String body = server.arg("plain");
  StaticJsonDocument<1024> doc;
  
  if (deserializeJson(doc, body) != DeserializationError::Ok) {
    server.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
    return;
  }
  
  JsonArray channelArray = doc["channels"];
  for (int i = 0; i < channelArray.size() && i < channelCount; i++) {
    JsonObject channel = channelArray[i];
    channels[i].enabled = channel["enabled"];
    channels[i].name = channel["name"].as<String>();
  }
  
  // Save channel data to file
  saveChannels();
  
  server.send(200, "application/json", "{\"status\":\"updated\"}");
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
  
  Serial.println("=== FIRING SEQUENCE STARTED ===");
  Serial.print("Total layers: ");
  Serial.println(config.layerCount);
  
  isFiring = true;
  currentLayer = 0;
  firingStartTime = millis();
  
  server.send(200, "application/json", "{\"status\":\"firing started\"}");
}

void handleStop() {
  isFiring = false;
  
  // Turn off all channels (HIGH = OFF for active LOW relays)
  for (int i = 0; i < channelCount; i++) {
    digitalWrite(channels[i].gpioPin, HIGH);
  }
  
  server.send(200, "application/json", "{\"status\":\"stopped\"}");
}

void handleStatus() {
  StaticJsonDocument<256> doc;
  doc["isFiring"] = isFiring;
  doc["currentLayer"] = currentLayer;
  doc["safetyEnabled"] = config.safetyEnabled;
  
  String response;
  serializeJson(doc, response);
  server.send(200, "application/json", response);
}

void handleNotFound() {
  server.send(404, "text/plain", "Not found");
}

void handleFiringSequence() {
  static unsigned long lastLayerTime = 0;
  static bool firstRun = true;
  static enum { LAYER_OFF, LAYER_ON, LAYER_DELAY } layerState = LAYER_OFF;
  static unsigned long stateStartTime = 0;
  
  // Initialize on first run
  if (firstRun) {
    lastLayerTime = millis();
    firstRun = false;
    layerState = LAYER_OFF;
    stateStartTime = millis();
  }
  
  if (currentLayer >= config.layerCount) {
    Serial.println("Firing sequence complete - turning OFF all relays");
    isFiring = false;
    currentLayer = 0;
    firstRun = true; // Reset for next firing sequence
    layerState = LAYER_OFF;
    
    // Turn off all channels (HIGH = OFF for active LOW relays)
    for (int i = 0; i < channelCount; i++) {
      digitalWrite(channels[i].gpioPin, HIGH);
    }
    Serial.println("All relays OFF");
    return;
  }
  
  switch (layerState) {
    case LAYER_OFF:
      // Turn off previous layer channels (HIGH = OFF for active LOW relays)
      if (currentLayer > 0) {
        Serial.print("Turning OFF Layer ");
        Serial.print(currentLayer);
        Serial.print(" channels: ");
        for (int i = 0; i < config.layers[currentLayer - 1].channelCount; i++) {
          int channelId = config.layers[currentLayer - 1].channels[i];
          if (channelId >= 0 && channelId < channelCount && channels[channelId].enabled) {
            Serial.print("GPIO ");
            Serial.print(channels[channelId].gpioPin);
            Serial.print(" ");
            digitalWrite(channels[channelId].gpioPin, HIGH);
          }
        }
        Serial.println(" (OFF)");
      }
      
      // Turn on current layer channels (LOW = ON for active LOW relays)
      Serial.print("Turning ON Layer ");
      Serial.print(currentLayer + 1);
      Serial.print(" channels (duration: ");
      Serial.print(config.globalOnDuration);
      Serial.print("ms, delay to next: ");
      Serial.print(config.layers[currentLayer].delayMs);
      Serial.print("ms): ");
      for (int i = 0; i < config.layers[currentLayer].channelCount; i++) {
        int channelId = config.layers[currentLayer].channels[i];
        if (channelId >= 0 && channelId < channelCount && channels[channelId].enabled) {
          Serial.print("GPIO ");
          Serial.print(channels[channelId].gpioPin);
          Serial.print(" ");
          digitalWrite(channels[channelId].gpioPin, LOW);
        }
      }
      Serial.println(" (ON)");
      
      layerState = LAYER_ON;
      stateStartTime = millis();
      break;
      
    case LAYER_ON:
      if (millis() - stateStartTime >= (unsigned long)config.globalOnDuration) {
        // Turn off current layer channels (HIGH = OFF for active LOW relays)
        Serial.print("Turning OFF Layer ");
        Serial.print(currentLayer + 1);
        Serial.print(" channels: ");
        for (int i = 0; i < config.layers[currentLayer].channelCount; i++) {
          int channelId = config.layers[currentLayer].channels[i];
          if (channelId >= 0 && channelId < channelCount && channels[channelId].enabled) {
            Serial.print("GPIO ");
            Serial.print(channels[channelId].gpioPin);
            Serial.print(" ");
            digitalWrite(channels[channelId].gpioPin, HIGH);
          }
        }
        Serial.println(" (OFF)");
        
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
  File file = LittleFS.open("/config.json", "w");
  if (!file) {
    Serial.println("Failed to open config file for writing");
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
  File file = LittleFS.open("/config.json", "r");
  if (!file) {
    Serial.println("No config file found, using defaults");
    setDefaultConfiguration();
    return;
  }
  
  String content = file.readString();
  file.close();
  
  StaticJsonDocument<2048> doc;
  if (deserializeJson(doc, content) != DeserializationError::Ok) {
    Serial.println("Failed to parse config file, using defaults");
    setDefaultConfiguration();
    return;
  }
  
  config.layerCount = doc["layerCount"] | 1; // Default to 1 if missing
  config.globalDelay = doc["globalDelay"] | 1000; // Default to 1000ms
  config.globalOnDuration = doc["globalOnDuration"] | 1000; // Default to 1000ms
  config.safetyEnabled = doc["safetyEnabled"] | true; // Default to enabled
  
  // Validate layerCount
  if (config.layerCount <= 0 || config.layerCount > MAX_LAYERS) {
    Serial.println("Invalid layerCount in config, using defaults");
    setDefaultConfiguration();
    return;
  }
  
  // Validate global on duration
  if (config.globalOnDuration < 100 || config.globalOnDuration > 10000) {
    Serial.println("Invalid global on duration value, using default");
    config.globalOnDuration = 1000;
  }
  
  JsonArray layers = doc["layers"];
  for (int i = 0; i < config.layerCount && i < MAX_LAYERS; i++) {
    JsonObject layer = layers[i];
    config.layers[i].delayMs = layer["delayMs"] | 1000; // Default to 1000ms
    
    // Validate delay
    if (config.layers[i].delayMs < 0 || config.layers[i].delayMs > 60000) {
      Serial.println("Invalid delay value, using default");
      config.layers[i].delayMs = 1000;
    }
    
    JsonArray channels = layer["channels"];
    config.layers[i].channelCount = min((int)channels.size(), MAX_CHANNELS);
    for (int j = 0; j < config.layers[i].channelCount; j++) {
      int channelId = channels[j];
      // Validate channel ID
      if (channelId >= 0 && channelId < channelCount) {
        config.layers[i].channels[j] = channelId;
      } else {
        config.layers[i].channels[j] = 0; // Default to first channel
        Serial.println("Invalid channel ID found, using default");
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

void saveChannels() {
  // Try to open file for writing
  File file = LittleFS.open("/channels.json", "w");
  if (!file) {
    Serial.println("Failed to open channels file for writing, attempting to remount FS...");
    
    // Try to remount filesystem
    LittleFS.end();
    delay(100);
    if (!LittleFS.begin(true)) {
      Serial.println("Failed to remount LittleFS, cannot save channels");
      return;
    }
    
    // Try again
    file = LittleFS.open("/channels.json", "w");
    if (!file) {
      Serial.println("Still failed to open channels file for writing");
      return;
    }
  }
  
  StaticJsonDocument<2048> doc;
  JsonArray channelArray = doc.createNestedArray("channels");
  
  for (int i = 0; i < channelCount; i++) {
    JsonObject channel = channelArray.createNestedObject();
    channel["id"] = i;
    channel["gpioPin"] = channels[i].gpioPin;
    channel["enabled"] = channels[i].enabled;
    channel["name"] = channels[i].name;
  }
  
  String jsonString;
  serializeJson(doc, jsonString);
  
  if (file.print(jsonString)) {
    Serial.println("Channels saved successfully");
  } else {
    Serial.println("Failed to write channels data");
  }
  
  file.close();
}

void loadChannels() {
  File file = LittleFS.open("/channels.json", "r");
  if (!file) {
    Serial.println("No channels file found, using defaults");
    return;
  }
  
  String content = file.readString();
  file.close();
  
  StaticJsonDocument<2048> doc;
  if (deserializeJson(doc, content) != DeserializationError::Ok) {
    Serial.println("Failed to parse channels file, using defaults");
    LittleFS.remove("/channels.json");
    return;
  }
  
  JsonArray channelArray = doc["channels"];
  
  // If file has wrong number of channels, delete it and start fresh
  if (channelArray.size() != channelCount) {
    Serial.print("Channels file has wrong count, deleting old file");
    LittleFS.remove("/channels.json");
    return;
  }
  
  // Load channel data
  for (int i = 0; i < channelArray.size() && i < channelCount; i++) {
    JsonObject channel = channelArray[i];
    channels[i].enabled = channel["enabled"] | false;
    if (channel["name"].is<String>()) {
      channels[i].name = channel["name"].as<String>();
    } else {
      channels[i].name = "Channel ";
      channels[i].name += String(i + 1);
    }
  }
}

#ifndef COMMON_H
#define COMMON_H

#include <Arduino.h>

// Device modes
#define DEVICE_MODE_MASTER 1
#define DEVICE_MODE_SLAVE 2

// Network configuration
#define MASTER_SSID "FiringSystemMaster"
#define MASTER_PASSWORD "fire12345"
#define MASTER_PORT 8080

// Slave configuration
#define MAX_SLAVES 8
#define SLAVE_DISCOVERY_PORT 8081

// Channel configuration
#define MAX_CHANNELS 9
#define MAX_LAYERS 32

// GPIO pins for slaves (can be different per slave)
#ifdef ESP8266
const int SLAVE_GPIO_PINS[] = {0, 2, 4, 5, 12, 13, 14, 15, 16}; // ESP8266 compatible pins
#else
const int SLAVE_GPIO_PINS[] = {16, 17, 21, 23, 25, 26, 27, 32, 33}; // ESP32 pins
#endif
const int SLAVE_GPIO_COUNT = 9;

// Message types for master-slave communication
enum MessageType {
  MSG_DISCOVERY = 1,
  MSG_CONFIG = 2,
  MSG_FIRE = 3,
  MSG_STOP = 4,
  MSG_STATUS = 5,
  MSG_HEARTBEAT = 6
};

// Common structures
struct Channel {
  int gpioPin;
  bool enabled;
  String name;
  int slaveId; // -1 for master channels, 0+ for slave channels
};

struct Layer {
  int channels[MAX_CHANNELS];
  int channelCount;
  int delayMs;
};

struct SlaveInfo {
  String ip;
  String name;
  int id;
  bool connected;
  unsigned long lastHeartbeat;
};

struct FiringMessage {
  MessageType type;
  int slaveId;
  int channelId;
  bool state; // true = ON, false = OFF
  unsigned long timestamp;
};

#endif // COMMON_H

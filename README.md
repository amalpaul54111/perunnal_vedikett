# ESP32 Firing System Controller

A comprehensive, web-based firing system controller for ESP32 that allows you to configure and execute multi-channel firing sequences with precise timing control.

## Features

- **Web-based Interface**: Control your firing system from any device with a web browser
- **Multi-channel Support**: Configure up to 16 independent firing channels
- **Layer-based Sequencing**: Create complex firing sequences with multiple layers
- **Drag & Drop Reordering**: Easily reorder layers using drag-and-drop functionality
- **Configurable Delays**: Set custom delays between each layer (in milliseconds)
- **Persistent Storage**: Configuration saved to ESP32's internal memory
- **Safety Lock**: Prevent accidental firing with built-in safety features
- **Real-time Status**: Monitor firing progress in real-time
- **Responsive Design**: Works on desktop, tablet, and mobile devices

## Hardware Requirements

### ESP32 Board
- Any ESP32 development board (ESP32-DevKitC, NodeMCU-32S, etc.)
- Minimum 4MB flash memory
- USB power supply or external 5V power source

### Recommended GPIO Pins

**CRITICAL SAFETY NOTE**: The following GPIO pins are recommended because they remain in a LOW state during ESP32 boot and restart, preventing accidental firing:

| GPIO Pin | Board Pin | Status | Notes |
|----------|-----------|--------|-------|
| **GPIO 4** | D4 | ✅ SAFE | Safe for firing circuits |
| **GPIO 12** | D12 | ✅ SAFE | Safe for firing circuits |
| **GPIO 13** | D13 | ✅ SAFE | Safe for firing circuits |
| **GPIO 14** | D14 | ✅ SAFE | Safe for firing circuits |
| **GPIO 15** | D15 | ✅ SAFE | Safe for firing circuits |
| **GPIO 16** | D16 | ✅ SAFE | Safe for firing circuits |
| **GPIO 17** | D17 | ✅ SAFE | Safe for firing circuits |
| **GPIO 18** | D18 | ✅ SAFE | Safe for firing circuits |
| **GPIO 19** | D19 | ✅ SAFE | Safe for firing circuits |
| **GPIO 21** | D21 | ✅ SAFE | Safe for firing circuits |
| **GPIO 22** | D22 | ✅ SAFE | Safe for firing circuits |
| **GPIO 23** | D23 | ✅ SAFE | Safe for firing circuits |
| **GPIO 25** | D25 | ✅ SAFE | Safe for firing circuits |
| **GPIO 26** | D26 | ✅ SAFE | Safe for firing circuits |
| **GPIO 27** | D27 | ✅ SAFE | Safe for firing circuits |
| **GPIO 32** | D32 | ✅ SAFE | Safe for firing circuits |
| **GPIO 33** | D33 | ✅ SAFE | Safe for firing circuits |

### GPIO Pins to AVOID

**DO NOT USE** these pins for firing circuits as they may change state during boot:

| GPIO Pin | Board Pin | Status | Reason |
|----------|-----------|--------|--------|
| GPIO 0 | D0 | ❌ AVOID | Boot mode selection, can be HIGH during boot |
| GPIO 1 | D1 | ❌ AVOID | Serial TX debugging output |
| GPIO 2 | D2 | ❌ AVOID | Boot LED, can be HIGH during boot |
| GPIO 3 | D3 | ❌ AVOID | Serial RX debugging input |
| GPIO 5 | D5 | ❌ AVOID | Can be HIGH during boot on some boards |
| GPIO 6-11 | D6-D11 | ❌ AVOID | Connected to flash memory (not usable) |
| GPIO 24 | D24 | ❌ AVOID | Not available on most ESP32 boards |
| GPIO 34-39 | D34-D39 | ❌ AVOID | Input-only pins |

### Firing Circuit Requirements

Each firing channel should be connected as follows:
```
ESP32 GPIO Pin → [470Ω Resistor] → [MOSFET Gate] → [Firing Element] → Ground
```

**Recommended MOSFET**: IRLZ44N, IRLB8721, or similar logic-level MOSFET
**Resistor**: 470Ω 1/4W (gate protection)
**Power Supply**: Separate power supply for firing elements (do not power from ESP32)

## Installation

### Prerequisites

1. **Arduino IDE** (version 1.8.13 or later)
2. **ESP32 Board Support** for Arduino IDE
3. **Required Libraries**:
   - WiFi (built-in)
   - WebServer (built-in)
   - ArduinoJson (version 6+)
   - LittleFS (built-in for ESP32)

### Installing ESP32 Board Support

1. Open Arduino IDE
2. Go to **File → Preferences**
3. Add this URL to "Additional Board Manager URLs":
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
4. Go to **Tools → Board → Boards Manager**
5. Search for "ESP32" and install "ESP32 by Espressif Systems"

### Installing Required Libraries

1. Go to **Tools → Manage Libraries**
2. Search for and install:
   - "ArduinoJson" by Benoit Blanchon (version 6.19.4 or later)

### Uploading the Firmware

1. Connect your ESP32 to your computer via USB
2. Open the `firing_system.ino` file in Arduino IDE
3. Select your board: **Tools → Board → ESP32 Arduino → ESP32 Dev Module**
4. Select the correct COM port
5. Click **Upload** (➔)

## First Time Setup

1. **Power on the ESP32**
2. **Connect to WiFi**: 
   - Look for WiFi network named "FiringSystem"
   - Password: "fire12345"
   - Connect from your computer or mobile device
3. **Open Web Interface**:
   - Open a web browser
   - Navigate to `http://192.168.4.1`
   - You should see the firing system control interface

## Usage Guide

### Channel Configuration

1. **Enable Channels**: Toggle the switch on each channel card to enable/disable
2. **Name Channels**: Click on the channel name to edit it (e.g., "Front Left", "Center", etc.)
3. **Verify GPIO Pins**: Each channel shows its GPIO pin number for wiring reference

### Creating Firing Sequences

1. **Add Layers**: Click "+ Add Layer" to create new timing layers
2. **Configure Delays**: Set the delay time for each layer (in milliseconds)
3. **Assign Channels**: Click on channel names in the layer to add/remove channels
4. **Reorder Layers**: Drag and drop layers to change the firing order

### Safety Features

- **Safety Lock**: Keep the safety lock enabled when not actively firing
- **Emergency Stop**: Click "STOP" button to immediately halt any firing sequence
- **Status Monitoring**: Real-time status shows current system state

### Saving Configuration

1. Click the **"SAVE"** button to store your configuration
2. Settings are saved to the ESP32's internal memory
3. Configuration persists across power cycles

### Firing a Sequence

1. **Disable Safety Lock**: Toggle the safety lock to OFF
2. **Verify Configuration**: Double-check your channel assignments and timing
3. **Start Firing**: Click the **"FIRE"** button
4. **Monitor Progress**: Watch the status bar for real-time updates
5. **Emergency Stop**: Click **"STOP"** if needed to halt the sequence

## Technical Details

### Electrical Specifications

- **Output Voltage**: 3.3V logic level (use MOSFETs for higher voltage/current)
- **Maximum Current**: 40mA per GPIO (use external power for firing elements)
- **Timing Accuracy**: ±1 millisecond (dependent on system load)
- **Maximum Layers**: 32 layers
- **Maximum Channels per Layer**: 16 channels

### Memory Usage

- **Program Storage**: ~200KB of flash memory
- **RAM Usage**: ~40KB during operation
- **Configuration Storage**: ~2KB (JSON format)

### Network Configuration

- **WiFi Mode**: Access Point (AP)
- **SSID**: FiringSystem
- **Password**: fire12345
- **IP Address**: 192.168.4.1
- **Port**: 80 (HTTP)

## Troubleshooting

### Common Issues

**Problem**: Cannot connect to "FiringSystem" WiFi
- **Solution**: Wait 30 seconds after power-on, then try connecting again
- **Check**: ESP32 should have a blinking blue LED when ready

**Problem**: Web interface not loading
- **Solution**: Clear browser cache and try again
- **Check**: Ensure you're connected to the "FiringSystem" network
- **URL**: Use `http://192.168.4.1` (not https)

**Problem**: Channels not firing
- **Solution**: Check MOSFET wiring and power supply connections
- **Check**: Verify channel is enabled in the web interface
- **Test**: Use a multimeter to verify GPIO output (3.3V when active)

**Problem**: Configuration not saving
- **Solution**: Click SAVE button and wait for confirmation
- **Check**: ESP32 may need to restart after first configuration save

### Error Messages

- **"Safety enabled"**: Disable safety lock before firing
- **"Already firing"**: Wait for current sequence to complete or press STOP
- **"Invalid JSON"**: Reload the page and try again

## Safety Precautions

⚠️ **CRITICAL SAFETY WARNINGS**

1. **NEVER** connect firing elements directly to ESP32 GPIO pins
2. **ALWAYS** use appropriate MOSFETs and external power supplies
3. **KEEP** safety lock enabled when not actively firing
4. **TEST** with low-power LEDs before connecting actual firing elements
5. **MAINTAIN** clear line of sight to firing area during operation
6. **HAVE** emergency stop procedures in place
7. **FOLLOW** all local laws and regulations regarding pyrotechnics

### Electrical Safety

- Use insulated wires and proper connectors
- Include fuses in power supply lines
- Provide proper grounding for all equipment
- Use appropriate wire gauge for current requirements

### Operational Safety

- Never leave the system unattended while armed
- Keep a fire extinguisher nearby
- Ensure clear evacuation paths
- Test all connections before each use

## Advanced Configuration

### Custom WiFi Settings

To change the WiFi network name and password, modify these lines in the code:

```cpp
WiFi.softAP("YourNetworkName", "YourPassword");
```

### Modifying GPIO Pins

To change the available GPIO pins, edit the `SAFE_GPIO_PINS` array:

```cpp
const int SAFE_GPIO_PINS[] = {4, 12, 13, 14, 15, 16, 17, 18, 19, 21, 22, 23, 25, 26, 27, 32, 33};
```

**WARNING**: Only use pins from the recommended safe pins list above!

### Timing Precision

For improved timing accuracy:
- Reduce WiFi traffic during firing sequences
- Minimize serial output during operation
- Consider using a real-time clock module for precise timing

## API Reference

### REST Endpoints

- `GET /` - Web interface HTML
- `GET /config` - Get current firing configuration
- `POST /config` - Save firing configuration
- `GET /channels` - Get channel configuration
- `POST /channels` - Update channel configuration
- `POST /fire` - Start firing sequence
- `POST /stop` - Stop firing sequence
- `GET /status` - Get current system status

### JSON Configuration Format

```json
{
  "layerCount": 3,
  "globalDelay": 1000,
  "safetyEnabled": true,
  "layers": [
    {
      "delayMs": 1000,
      "channels": [0, 1, 2]
    },
    {
      "delayMs": 500,
      "channels": [3, 4]
    },
    {
      "delayMs": 2000,
      "channels": [5, 6, 7, 8]
    }
  ]
}
```

## License

This project is provided for educational and hobbyist use. Users are responsible for ensuring compliance with local laws and regulations regarding pyrotechnics and electronic firing systems.

## Support

For issues and questions:
1. Check the troubleshooting section above
2. Verify all hardware connections
3. Ensure you're using recommended GPIO pins
4. Test with simple LED circuits before connecting actual firing elements

---

**Disclaimer**: This software is provided "as-is" for educational purposes. The author is not responsible for any damage, injury, or legal issues resulting from the use of this system. Always follow proper safety procedures and comply with local regulations.

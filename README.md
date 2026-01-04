# ESP32 Multi-Slave Firing System Controller

A comprehensive, web-based multi-slave firing system controller for ESP32 that allows you to configure and execute coordinated firing sequences across multiple devices with precise timing control.

## Features

- **Multi-Slave Architecture**: Support for 1 Master + 8 Slaves = 81 total channels
- **Web-based Interface**: Control your firing system from any device with a web browser
- **Multi-channel Support**: Configure up to 9 channels per device (9 master + 72 slave channels)
- **Layer-based Sequencing**: Create complex firing sequences with multiple layers
- **Drag & Drop Reordering**: Easily reorder layers using drag-and-drop functionality
- **Configurable Delays**: Set custom delays between each layer (in milliseconds)
- **Persistent Storage**: Configuration saved to ESP32's internal memory
- **Safety Lock**: Prevent accidental firing with built-in safety features
- **Real-time Status**: Monitor firing progress and slave connections in real-time
- **Auto-discovery**: Slaves automatically connect and register with the master
- **Emergency Stop**: Coordinated emergency stop across all devices
- **Responsive Design**: Works on desktop, tablet, and mobile devices

## Hardware Requirements

### ESP32 Board
- Any ESP32 development board (ESP32-DevKitC, NodeMCU-32S, etc.)
- Minimum 4MB flash memory
- USB power supply or external 5V power source

### Recommended GPIO Pins

**CRITICAL SAFETY NOTE**: The following GPIO pins are recommended because they remain in a HIGH state during ESP32 boot and restart, preventing accidental firing with **ACTIVE LOW** relays:

#### Master Device GPIO Pins
| GPIO Pin | Board Pin | Status | Notes |
|----------|-----------|--------|-------|
| **GPIO 16** | D16 | ✅ SAFE | Master Channel 1 |
| **GPIO 17** | D17 | ✅ SAFE | Master Channel 2 |
| **GPIO 21** | D21 | ✅ SAFE | Master Channel 3 |
| **GPIO 23** | D23 | ✅ SAFE | Master Channel 4 |
| **GPIO 25** | D25 | ✅ SAFE | Master Channel 5 |
| **GPIO 26** | D26 | ✅ SAFE | Master Channel 6 |
| **GPIO 27** | D27 | ✅ SAFE | Master Channel 7 |
| **GPIO 32** | D32 | ✅ SAFE | Master Channel 8 |
| **GPIO 33** | D33 | ✅ SAFE | Master Channel 9 |

#### Slave Device GPIO Pins
| GPIO Pin | Board Pin | Status | Notes |
|----------|-----------|--------|-------|
| **GPIO 16** | D16 | ✅ SAFE | Slave Channel 1 |
| **GPIO 17** | D17 | ✅ SAFE | Slave Channel 2 |
| **GPIO 21** | D21 | ✅ SAFE | Slave Channel 3 |
| **GPIO 23** | D23 | ✅ SAFE | Slave Channel 4 |
| **GPIO 25** | D25 | ✅ SAFE | Slave Channel 5 |
| **GPIO 26** | D26 | ✅ SAFE | Slave Channel 6 |
| **GPIO 27** | D27 | ✅ SAFE | Slave Channel 7 |
| **GPIO 32** | D32 | ✅ SAFE | Slave Channel 8 |
| **GPIO 33** | D33 | ✅ SAFE | Slave Channel 9 |

### GPIO Pins to AVOID

**DO NOT USE** these pins for firing circuits as they may change state during boot:

| GPIO Pin | Board Pin | Status | Reason |
|----------|-----------|--------|--------|
| GPIO 0 | D0 | ❌ AVOID | Boot mode selection, unpredictable state |
| GPIO 1 | D1 | ❌ AVOID | Serial TX debugging output |
| GPIO 2 | D2 | ❌ AVOID | LED pin, can be LOW during boot |
| GPIO 3 | D3 | ❌ AVOID | Serial RX debugging input |
| GPIO 4, 5 | D4, D5 | ❌ AVOID | Can be LOW during boot (unsafe for active-low) |
| GPIO 6-11 | D6-D11 | ❌ AVOID | Connected to flash memory (not usable) |
| GPIO 12-15 | D12-D15 | ❌ AVOID | Can be LOW during boot (unsafe for active-low) |
| GPIO 18, 19 | D18, D19 | ❌ AVOID | Can be LOW during boot (unsafe for active-low) |
| GPIO 22 | D22 | ❌ AVOID | Used by slave devices |
| GPIO 24 | D24 | ❌ AVOID | Not available on most ESP32 boards |
| GPIO 34-39 | D34-D39 | ❌ AVOID | Input-only pins (except 34, 35 can be used) |

### Firing Circuit Requirements

⚠️ **CRITICAL SAFETY WARNINGS**

1. **NEVER** connect firing elements directly to ESP32 GPIO pins
2. **ALWAYS** use appropriate switching devices (MOSFETs or Relays)
3. **USE** separate power supply for firing elements
4. **INCLUDE** fuses and safety disconnects
5. **TEST** with LEDs before connecting actual firing elements
6. **FOR RELAYS**: Add flyback diodes to protect ESP32 from voltage spikes
7. **TIMING CONSIDERATION**: Relays have slower response time (10-50ms)

## Wiring Guide

### Quick Start: 4-Channel Relay Setup (30 Minutes)

**Required Components:**
- ESP32 development board
- 4-channel or 8-channel 5V relay module
- 12V DC power supply (for firing elements)
- Jumper wires
- LED + 330Ω resistor (for testing)

**Step 1: Relay Module Connections**
```
ESP32 GPIO 4  ─── Relay Module IN1
ESP32 GPIO 12 ─── Relay Module IN2
ESP32 GPIO 13 ─── Relay Module IN3
ESP32 GPIO 14 ─── Relay Module IN4

ESP32 5V      ─── Relay Module VCC
ESP32 GND     ─── Relay Module GND
```

**Step 2: Test with LED**
```
Relay Module COM1 ─── 12V Power (+)
Relay Module NO1   ─── 330Ω Resistor ─── LED (+) ─── 12V Power (-)
```

**Step 3: Connect Firing Elements**
```
12V Power (+) ─── Fuse ─── Relay COM Terminal
Relay NO Terminal ─── Firing Element ─── 12V Power (-)
```

### Circuit Options

#### Option 1: MOSFET Circuit (High-Speed)
```
ESP32 GPIO Pin ──┬── [470Ω Resistor] ──┬── MOSFET Gate
                 │                      │
                 └───────┬──────────────┘
                         │
                        GND (through 10k pull-down)

MOSFET Source ──────────┬───────────────────┐
                        │                   │
                       GND                 │
                                            │
External Power (+) ─────┼── [Fuse] ────────┼── Firing Element ──┐
                        │                   │                    │
                        └── MOSFET Drain ───┘                    │
                                                                     │
External Power (-) ────────────────────────────────────────────────┘
```

#### Option 2: Relay Circuit (Simpler)
```
ESP32 GPIO Pin ─── [470Ω Resistor] ─── Relay Coil ─── GND
                          │
                          └── [Flyback Diode] ───┐
                                                   │
External Power (+) ──────┼── [Fuse] ────────┼── Relay COM ──┬── Firing Element ──┐
                        │                   │             │                    │
                        └── Relay NO ───────┘             └────────────────────┘
External Power (-) ───────────────────────────────────────────────────────────────┘
```

### Component Recommendations

#### MOSFETs (High-Speed Option)
- **IRLZ44N** - Logic level N-channel MOSFET
- **IRLB8721** - Logic level N-channel MOSFET
- **FQP30N06L** - 60V N-channel MOSFET
- **STP55NF06L** - 60V Logic level MOSFET

**Resistors:**
- **470Ω 1/4W** - Gate resistor (protects ESP32 GPIO)
- **10kΩ 1/4W** - Pull-down resistor (prevents false triggering)

#### Relays (Simpler Option)
- **SRD-05VDC-SL-C** - Common 5V relay module
- **JQC-3FF-S-Z** - 12V relay with higher current rating
- **4-Channel 5V Relay Module** - Easy to connect
- **8-Channel 5V Relay Module** - For larger systems

#### Fuses & Power
- **5A fast-blow** - For low-power applications
- **10A fast-blow** - For medium-power applications
- **12V DC** - For standard electric matches
- **24V DC** - For higher power requirements
- **Current rating** - Based on simultaneous channel requirements

## Shopping List

### Recommended Relay Modules

#### Option 1: Complete 8-Channel Relay Module (Recommended)
**Product:** 8-Channel 5V Relay Module with Opto-isolation
**Approximate Cost:** $15-25 USD
**Where to Buy:** Amazon, eBay, AliExpress, SparkFun

**Features:**
- 8 independent relay channels
- Built-in opto-isolators for ESP32 protection
- Flyback diodes included
- LED indicators for each channel
- Screw terminals for easy wiring
- 5V operation (can be powered from ESP32)

**Search Terms:**
- "8-channel 5V relay module ESP32"
- "8 channel opto-isolated relay board"
- "ESP32 relay module 8 channel"

#### Option 2: 4-Channel Relay Modules (2x needed)
**Product:** 4-Channel 5V Relay Module
**Approximate Cost:** $8-12 USD each
**Total Cost:** $16-24 USD

**Benefits:**
- More flexible placement
- Can use 4 channels now, add 4 later
- Easier to replace if one fails

#### Option 3: Individual 5V Relays (Advanced)
**Product:** SRD-05VDC-SL-C 5V SPDT Relay
**Approximate Cost:** $1-2 USD each
**Total Cost for 16:** $16-32 USD

**Additional Components Needed:**
- Relay sockets (optional but recommended)
- 1N4001 diodes (flyback protection)
- Transistors (if relay coil draws >20mA)
- PCB or breadboard for assembly

### Required Additional Components

#### Power Supply
**External Power for Firing Elements:**
- **12V 10A DC Power Supply** - $20-30
  - For standard electric matches
  - Provides plenty of headroom
- **OR 24V 5A DC Power Supply** - $25-35
  - For higher power requirements
  - More efficient for longer wire runs

#### Fuses and Holders
- **5A Fast-Blow Fuses** (pack of 5) - $5
- **Fuse Holder with Screw Terminals** - $3
- **Inline Fuse Holders** (optional) - $2 each

#### Wiring and Connectors
- **22 AWG Wire** (multiple colors) - $10
- **Wire Strippers/Cutters** - $8
- **Screw Terminal Blocks** - $5
- **Barrier Strips** (for power distribution) - $6

#### Testing Equipment
- **Multimeter** - $15-20
- **LED Test Kit** (5mm LEDs + 330Ω resistors) - $5
- **Alligator Clip Leads** - $5

#### Safety Equipment
- **Safety Glasses** - $5
- **Fire Extinguisher (Class ABC)** - $25-30
- **Insulated Tools** - $15-20

### Complete Setup Cost Estimate

#### Budget Setup (4 channels)
- 4-Channel Relay Module: $10
- 12V Power Supply: $20
- Fuses and holders: $8
- Basic wiring: $10
- **Total: ~$48**

#### Full 16-Channel Setup
- 8-Channel Relay Module (x2): $40
- 12V Power Supply: $25
- Fuses and holders: $15
- Complete wiring kit: $20
- Testing equipment: $25
- Safety equipment: $35
- **Total: ~$160**

### Recommended Suppliers

#### Online Retailers
1. **Amazon** - Fast shipping, good returns
2. **AliExpress** - Lowest prices, longer shipping
3. **eBay** - Mixed pricing, check seller ratings
4. **SparkFun** - High quality, good documentation
5. **Adafruit** - Excellent tutorials and support

### Product Specifications to Look For

#### Relay Module Specifications
- **Voltage:** 5V DC (compatible with ESP32)
- **Channels:** 4 or 8 channels
- **Contact Rating:** 10A 250V AC / 10A 30V DC
- **Isolation:** Opto-isolated inputs
- **Input Voltage:** 3.3V-5V compatible
- **LED Indicators:** One per channel
- **Terminal Type:** Screw terminals

#### Power Supply Specifications
- **Output:** 12V DC or 24V DC
- **Current:** 5A minimum (10A recommended)
- **Regulation:** Switching power supply
- **Protection:** Over-current, short-circuit
- **Connector:** Barrel jack or screw terminals

### Quality Considerations

#### Good Quality Indicators
- **Brand name:** Songle, OMRON, or similar
- **Opto-isolation:** Protects your ESP32
- **LED indicators:** Easy troubleshooting
- **Screw terminals:** Secure connections
- **Good reviews:** Check recent feedback

#### Avoid These
- **No-name brands** with poor reviews
- **Missing opto-isolation**
- **Spring terminals** (less reliable)
- **No documentation**
- **Very low prices** (often counterfeit)

### First Purchase Recommendation

**For beginners, I recommend:**

1. **Start with a 4-channel module** ($10-12)
2. **12V 5A power supply** ($20)
3. **Basic wiring kit** ($10)
4. **Multimeter** ($15)

**Initial investment: ~$55**

This gives you a working 4-channel system to test and learn with. You can expand to 8 or 16 channels later once you're comfortable with the setup.

### MOSFET vs Relay Comparison

| Feature | MOSFETs | Relays |
|---------|---------|--------|
| **Switching Speed** | Microseconds | 10-50 milliseconds |
| **Lifespan** | Unlimited (no moving parts) | ~100,000 cycles |
| **Sound** | Silent | Audible click |
| **Heat** | May need heat sink | No heat sink needed |
| **Complexity** | More complex wiring | Simpler (especially modules) |
| **Isolation** | No electrical isolation | Built-in isolation |
| **AC/DC** | DC only | AC or DC |
| **Cost** | Lower per channel | Higher per channel |
| **Timing Precision** | Excellent | Limited by mechanical delay |

**When to Use MOSFETs:**
- Fast timing sequences (sub-100ms delays)
- Silent operation required
- Long-term reliability critical
- Cost-sensitive projects

**When to Use Relays:**
- Simple on/off control
- Beginner projects
- AC switching required
- Electrical isolation needed
- Tolerant to wiring mistakes

### Timing Considerations

**With MOSFETs:**
- Minimum practical delay: ~1ms
- Excellent for rapid sequences
- Precise timing control

**With Relays:**
- Minimum practical delay: ~50ms (due to mechanical switching)
- Add 10-50ms relay response time to your configured delays
- Not suitable for very rapid sequences
- Good for sequences with 100ms+ delays

**Example Configuration Adjustment:**
- If you want 100ms actual delay with relays, configure 150ms in software
- Account for both turn-on and turn-off relay delays

Each firing channel should be connected as follows:
```
ESP32 GPIO Pin → [470Ω Resistor] → [MOSFET Gate] → [Firing Element] → Ground
```

**Recommended MOSFET**: IRLZ44N, IRLB8721, or similar logic-level MOSFET
**Resistor**: 470Ω 1/4W (gate protection)
**Power Supply**: Separate power supply for firing elements (do not power from ESP32)

## Installation

### Prerequisites

1. **PlatformIO IDE** (recommended) or Arduino IDE
2. **ESP32 Board Support** 
3. **Required Libraries**:
   - WiFi (built-in)
   - WebServer (built-in)
   - ArduinoJson (version 6+)
   - LittleFS (built-in for ESP32)

### Multi-Slave System Architecture

The system consists of:
- **1 Master Device**: Creates WiFi hotspot, runs web interface, coordinates firing
- **Up to 8 Slave Devices**: Connect to master WiFi, execute firing commands
- **Total Capacity**: 81 channels (9 master + 72 slave channels)

```
Master (ESP32)                    Slave 1 (ESP32)                    Slave 2 (ESP32)
┌─────────────────┐                ┌─────────────────┐                ┌─────────────────┐
│  WiFi Access Point │                │  WiFi Client   │                │  WiFi Client   │
│  (Hotspot)        │◄──────────────►│  (Connects)   │◄──────────────►│  (Connects)   │
│  Web Server       │                │  HTTP Server  │                │  HTTP Server  │
│  UDP Discovery    │◄──────────────►│  UDP Broadcast│◄──────────────►│  UDP Broadcast│
│  9 Local Channels │                │  9 Channels   │                │  9 Channels   │
│  Coordination     │                │  Relay Control│                │  Relay Control│
└─────────────────┘                └─────────────────┘                └─────────────────┘
```

### Building with PlatformIO (Recommended)

1. **Install PlatformIO** if not already installed
2. **Open the project folder** in PlatformIO
3. **Build Master Firmware**:
   ```bash
   pio run -e master
   ```
4. **Build Slave Firmware**:
   ```bash
   pio run -e slave
   ```
5. **Upload Master**:
   ```bash
   pio run -e master -t upload
   ```
6. **Upload Slaves** (repeat for each slave device):
   ```bash
   pio run -e slave -t upload
   ```

### Building with Arduino IDE

1. **Install ESP32 Board Support** for Arduino IDE
2. **Install Required Libraries**:
   - Go to **Tools → Manage Libraries**
   - Search for and install "ArduinoJson" by Benoit Blanchon (version 6.19.4 or later)

## First Time Setup

### Master Device Setup

1. **Power on the Master ESP32**
2. **Connect to WiFi**: 
   - Look for WiFi network named "FiringSystemMaster"
   - Password: "fire12345"
   - Connect from your computer or mobile device
3. **Open Web Interface**:
   - Open a web browser
   - Navigate to `http://192.168.4.1`
   - You should see the firing system control interface

### Slave Device Setup

1. **Power on each Slave ESP32**
2. **Auto-Connection**: Slaves will automatically:
   - Scan for and connect to "FiringSystemMaster" WiFi
   - Broadcast discovery messages to the master
   - Register themselves with unique IDs (based on MAC address)
3. **Verify Connection**: 
   - Check the master web interface for connected slaves
   - Each slave will appear as "Slave0", "Slave1", etc.
   - Slave status can be viewed at each slave's IP address

### System Verification

1. **Check Slave Status**: In the master interface, verify all slaves are connected
2. **Test Channels**: Enable and test individual channels from both master and slaves
3. **Verify Communication**: Test firing sequences to ensure proper coordination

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

### System Architecture

- **Master Device**: WiFi Access Point, Web Server, UDP Discovery Listener
- **Slave Devices**: WiFi Clients, HTTP Servers, UDP Broadcasters
- **Communication**: HTTP POST for commands, UDP for discovery/heartbeat
- **Coordination**: Master synchronizes firing across all connected slaves

### Electrical Specifications

- **Output Voltage**: 3.3V logic level (use MOSFETs for higher voltage/current)
- **Maximum Current**: 40mA per GPIO (use external power for firing elements)
- **Timing Accuracy**: ±1 millisecond (dependent on network latency)
- **Maximum Layers**: 32 layers
- **Maximum Channels**: 81 total (9 master + 72 slave channels)
- **Maximum Slaves**: 8 slave devices

### Memory Usage

#### Master Device
- **Program Storage**: ~850KB of flash memory
- **RAM Usage**: ~50KB during operation
- **Configuration Storage**: ~4KB (JSON format)

#### Slave Device
- **Program Storage**: ~840KB of flash memory
- **RAM Usage**: ~46KB during operation
- **Configuration Storage**: ~2KB (JSON format)

### Network Configuration

#### Master Device
- **WiFi Mode**: Access Point (AP)
- **SSID**: FiringSystemMaster
- **Password**: fire12345
- **IP Address**: 192.168.4.1
- **HTTP Port**: 80
- **UDP Port**: 8081 (discovery)

#### Slave Devices
- **WiFi Mode**: Station (STA)
- **Target Network**: FiringSystemMaster
- **IP Assignment**: DHCP from master
- **HTTP Port**: 80 (local status server)
- **UDP Port**: 8081 (discovery broadcast)

### Communication Protocol

#### Message Types
- **MSG_DISCOVERY**: Slave registration and heartbeat
- **MSG_FIRE**: Channel activation/deactivation
- **MSG_STOP**: Emergency stop command
- **MSG_STATUS**: System status inquiry
- **MSG_HEARTBEAT**: Connection health check

#### JSON Message Format
```json
{
  "type": 3,
  "slaveId": 1,
  "channelId": 5,
  "state": true,
  "timestamp": 1234567890
}
```

## Troubleshooting

### Hardware Troubleshooting

#### Relay Issues
**Problem**: Relay not clicking
- **Check**: ESP32 is powered (LED on), 5V connection to relay module, GND connection, GPIO pin number
- **Solution**: Verify 5V at relay module VCC pin, check GPIO pin is safe, test with different GPIO pin

**Problem**: Relay clicks but no output
- **Check**: 12V power supply is on, fuse is not blown, connections to COM/NO terminals, firing element continuity
- **Solution**: Measure voltage at COM terminal, test with multimeter on NO terminal, replace fuse if blown

#### MOSFET Issues
**Problem**: MOSFET not switching
- **Check**: Gate resistor value, pull-down resistor, MOSFET condition, GPIO configuration
- **Solution**: Verify resistor values, check MOSFET with multimeter, test GPIO output

**Problem**: False triggering
- **Check**: Missing pull-down resistor, electrical noise, GPIO pin floating during boot
- **Solution**: Add 10kΩ pull-down resistors, use shielded cables, verify safe GPIO pin selection

**Problem**: MOSFET overheating
- **Check**: Heat sinking, current levels, gate voltage
- **Solution**: Add heat sink, use higher current MOSFET, verify gate voltage

#### Intermittent Operation
**Problem**: Intermittent operation
- **Check**: Loose connections, power supply voltage drop, multiple relays activating
- **Solution**: Tighten terminals, use larger power supply, stagger relay activation

### Testing Procedure

#### Phase 1: Basic Connectivity Test
1. **LED Test**: Replace firing elements with LEDs + 330Ω resistors
2. **Power On**: Apply power to both ESP32 and external supply
3. **Web Interface**: Connect to WiFi and open web interface
4. **Channel Test**: Toggle individual channels and verify LEDs light up

#### Phase 2: Timing Test
1. **Sequence Test**: Create a simple 2-layer sequence
2. **Timing Verification**: Use stopwatch to verify delays
3. **Multiple Channels**: Test simultaneous channel activation

#### Phase 3: Load Test
1. **Low Power**: Connect low-power resistive loads (1W resistors)
2. **Current Measurement**: Verify current draw is within limits
3. **Heat Check**: Monitor MOSFET temperature during operation

### Common Issues

**Problem**: Cannot connect to "FiringSystemMaster" WiFi
- **Solution**: Wait 30 seconds after power-on, then try connecting again
- **Check**: Master ESP32 should have a blinking blue LED when ready

**Problem**: Slaves not connecting to master
- **Solution**: Ensure master is powered and WiFi hotspot is active
- **Check**: Verify slaves are within range of master WiFi signal
- **Reset**: Power cycle slave devices to force reconnection

**Problem**: Web interface not loading
- **Solution**: Clear browser cache and try again
- **Check**: Ensure you're connected to the "FiringSystemMaster" network
- **URL**: Use `http://192.168.4.1` (not https)

**Problem**: Channels not firing
- **Solution**: Check MOSFET wiring and power supply connections
- **Check**: Verify channel is enabled in the web interface
- **Test**: Use a multimeter to verify GPIO output (3.3V when active)
- **Network**: Check if slave devices are connected to master

**Problem**: Configuration not saving
- **Solution**: Click SAVE button and wait for confirmation
- **Check**: ESP32 may need to restart after first configuration save

**Problem**: Slave devices showing as disconnected
- **Solution**: Check WiFi signal strength between master and slaves
- **Check**: Verify slave devices are powered on
- **Reset**: Restart slave devices to re-establish connection

### Error Messages

- **"Safety enabled"**: Disable safety lock before firing
- **"Already firing"**: Wait for current sequence to complete or press STOP
- **"Invalid JSON"**: Reload the page and try again

### Safety Precautions

⚠️ **CRITICAL SAFETY WARNINGS**

1. **NEVER** connect firing elements directly to ESP32 GPIO pins
2. **ALWAYS** use appropriate MOSFETs and external power supplies
3. **KEEP** safety lock enabled when not actively firing
4. **TEST** with low-power LEDs before connecting actual firing elements
5. **MAINTAIN** clear line of sight to firing area during operation
6. **HAVE** emergency stop procedures in place
7. **FOLLOW** all local laws and regulations regarding pyrotechnics

### Before Each Use
1. **Test with LEDs** before connecting firing elements
2. **Check all connections** are secure
3. **Verify fuse is installed** and not blown
4. **Clear area** of flammable materials
5. **Have fire extinguisher** nearby

### During Operation
1. **Never leave system unattended** when armed
2. **Keep safety lock enabled** when not firing
3. **Use emergency stop** if needed
4. **Monitor for unusual sounds** or smells

### After Use
1. **Disconnect all power** sources
2. **Store in dry location**
3. **Check for damage** to wires or components
4. **Replace any suspect components**

### Maintenance Schedule

#### Monthly
- Check all wire connections
- Test each channel with LED
- Inspect for corrosion or damage

#### Quarterly
- Clean terminal contacts
- Check fuse integrity
- Verify power supply output

#### Annually
- Replace any worn wires
- Test relay operation with load
- Update firmware if available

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

### Master Device REST Endpoints

- `GET /` - Web interface HTML
- `GET /config` - Get current firing configuration
- `POST /config` - Save firing configuration
- `GET /channels` - Get channel configuration (includes slave channels)
- `POST /channels` - Update channel configuration
- `POST /fire` - Start firing sequence (coordinates across all devices)
- `POST /stop` - Stop firing sequence (sends stop to all slaves)
- `GET /status` - Get current system status
- `GET /slaves` - Get list of connected slave devices

### Slave Device REST Endpoints

- `GET /` - Slave status web interface
- `POST /command` - Receive commands from master (fire, stop)
- `GET /status` - Get slave device status

### JSON Configuration Format

#### Master Configuration
```json
{
  "layerCount": 3,
  "globalDelay": 1000,
  "globalOnDuration": 1000,
  "safetyEnabled": true,
  "layers": [
    {
      "delayMs": 1000,
      "channels": [0, 1, 2, 9, 10, 11]
    },
    {
      "delayMs": 500,
      "channels": [3, 4, 12, 13]
    },
    {
      "delayMs": 2000,
      "channels": [5, 6, 7, 8, 14, 15, 16, 17]
    }
  ]
}
```

#### Channel Configuration (includes slaves)
```json
{
  "channels": [
    {
      "id": 0,
      "gpioPin": 4,
      "enabled": true,
      "name": "Master CH 1",
      "slaveId": -1
    },
    {
      "id": 9,
      "gpioPin": 16,
      "enabled": true,
      "name": "Slave0 CH1",
      "slaveId": 0
    }
  ]
}
```

#### Slave Status Response
```json
{
  "slaveId": 0,
  "slaveName": "Slave0",
  "connected": true,
  "isFiring": false,
  "ip": "192.168.4.2",
  "channels": [
    {
      "id": 0,
      "gpioPin": 16,
      "enabled": true,
      "name": "Slave0 CH1",
      "state": false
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

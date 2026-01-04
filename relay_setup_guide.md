# Relay Module Setup Guide

## Quick Start: 4-Channel Relay Setup

This guide walks you through setting up your ESP32 firing system with relay modules in under 30 minutes.

## What You'll Need

### Required Components
- ESP32 development board
- 4-channel or 8-channel 5V relay module
- 12V DC power supply (for firing elements)
- Jumper wires
- LED + 330Ω resistor (for testing)

### Tools
- Small screwdriver
- Wire strippers
- Multimeter (optional but recommended)

## Step-by-Step Setup

### Step 1: Relay Module Connections

**Connect ESP32 to Relay Module:**

```
ESP32 GPIO 4  ─── Relay Module IN1
ESP32 GPIO 12 ─── Relay Module IN2
ESP32 GPIO 13 ─── Relay Module IN3
ESP32 GPIO 14 ─── Relay Module IN4

ESP32 5V      ─── Relay Module VCC
ESP32 GND     ─── Relay Module GND
```

**Important Notes:**
- Use the safe GPIO pins listed in the README
- Double-check VCC and GND connections
- Don't connect external power to relay module yet

### Step 2: Test Setup with LED

**Before connecting firing elements, test with an LED:**

```
Relay Module COM1 ─── 12V Power (+)
Relay Module NO1   ─── 330Ω Resistor ─── LED (+) ─── 12V Power (-)
```

**Repeat for each channel you want to test.**

### Step 3: Power Up and Test

1. **Connect ESP32 to USB** (powers the ESP32)
2. **Connect 12V power supply** to the relay module COM terminals
3. **Upload the firing system firmware** to ESP32
4. **Connect to WiFi network** "FiringSystem"
5. **Open web browser** to http://192.168.4.1
6. **Test each channel** using the web interface

**Expected Results:**
- When you enable a channel in the web interface, you should hear a "click" from the relay
- The LED should light up when the relay activates
- The relay module should have an LED indicator for each active channel

### Step 4: Connect Firing Elements

**Once LED testing is successful:**

```
12V Power (+) ─── Fuse ─── Relay COM Terminal
Relay NO Terminal ─── Firing Element ─── 12V Power (-)
```

**Safety Check:**
- Use a 5A fuse in the positive line
- Double-check polarity
- Ensure all connections are secure
- Keep firing elements away from flammable materials

## Detailed Wiring Diagram

### Complete 4-Channel Setup

```
ESP32 Connections:
┌─────────────────┐
│   ESP32         │
│                 │
│ GPIO 4    ──────┼── IN1
│ GPIO 12   ──────┼── IN2
│ GPIO 13   ──────┼── IN3
│ GPIO 14   ──────┼── IN4
│ 5V        ──────┼── VCC
│ GND       ──────┼── GND
└─────────────────┘

Relay Module:
┌─────────────────────────────────┐
│        4-Channel Relay          │
│                                 │
│ IN1  IN2  IN3  IN4  VCC  GND    │
│  │    │    │    │    │    │     │
│  └────┴────┴────┴────┴────┴─────┤
│                                 │
│ COM1  NO1   COM2  NO2          │
│  │     │     │     │           │
│  └─────┼─────┼─────┼───────────┤
│        │     │     │           │
│ COM3  NO3   COM4  NO4          │
│  │     │     │     │           │
│  └─────┼─────┴─────┼───────────┤
└─────────────────────────────────┘

Power and Firing Elements:
12V Power (+) ─── 5A Fuse ──┬── COM1
                              ├── COM2
                              ├── COM3
                              └── COM4

NO1 ─── Firing Element 1 ───┐
NO2 ─── Firing Element 2 ───┼── 12V Power (-)
NO3 ─── Firing Element 3 ───┘
NO4 ─── Firing Element 4 ───┘
```

## Configuration for Relay Timing

### Adjusting for Relay Delays

Since relays have mechanical delays (10-50ms), adjust your timing:

**Example Configuration:**
- **Desired delay:** 100ms
- **Configure in software:** 150ms
- **Actual result:** ~100ms (50ms relay delay + 100ms configured)

**Recommended Minimum Delays with Relays:**
- **Between layers:** Minimum 100ms
- **Layer duration:** Minimum 50ms
- **Total sequence:** Account for cumulative relay delays

### Web Interface Setup

1. **Open the web interface** at http://192.168.4.1
2. **Configure channels:**
   - Enable channels 0-3 (GPIO 4, 12, 13, 14)
   - Name them (e.g., "Front Left", "Front Right", etc.)
3. **Create firing sequence:**
   - Add layers with appropriate delays
   - Assign channels to each layer
   - Set minimum 100ms delays between layers
4. **Save configuration**
5. **Test with LEDs first**
6. **Connect actual firing elements**

## Troubleshooting Guide

### Relay Not Clicking

**Check:**
- ESP32 is powered (LED on)
- 5V connection to relay module
- GND connection between ESP32 and relay module
- GPIO pin number matches configuration

**Solution:**
- Verify 5V at relay module VCC pin with multimeter
- Check GPIO pin is one of the safe pins
- Test with different GPIO pin

### Relay Clicks but No Output

**Check:**
- 12V power supply is on
- Fuse is not blown
- Connections to COM and NO terminals
- Firing element continuity

**Solution:**
- Measure voltage at COM terminal (should be 12V)
- Test with multimeter on NO terminal when relay is active
- Replace fuse if blown

### Intermittent Operation

**Check:**
- Loose wire connections
- Power supply voltage drop
- Multiple relays activating at once

**Solution:**
- Tighten all screw terminals
- Use larger power supply if needed
- Stagger relay activation if possible

### Web Interface Issues

**Check:**
- Connected to "FiringSystem" WiFi
- Correct URL: http://192.168.4.1
- ESP32 is running (blinking LED)

**Solution:**
- Reconnect to WiFi network
- Restart ESP32 (power cycle)
- Check for error messages in Serial Monitor

## Safety Precautions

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

## Advanced Setup Options

### Using Multiple Relay Modules

For 8+ channels:

```
ESP32 GPIO 4  ─── Relay Module 1, IN1
ESP32 GPIO 12 ─── Relay Module 1, IN2
ESP32 GPIO 13 ─── Relay Module 1, IN3
ESP32 GPIO 14 ─── Relay Module 1, IN4

ESP32 GPIO 15 ─── Relay Module 2, IN1
ESP32 GPIO 16 ─── Relay Module 2, IN2
ESP32 GPIO 17 ─── Relay Module 2, IN3
ESP32 GPIO 18 ─── Relay Module 2, IN4

Both relay modules share VCC and GND connections
```

### Power Supply Considerations

**For 4 channels:** 12V 5A power supply
**For 8 channels:** 12V 10A power supply
**For 16 channels:** 12V 20A power supply

**Calculate your needs:**
- Each firing element: ~1-2A
- Add 20% safety margin
- Consider simultaneous firing requirements

## Maintenance Schedule

### Monthly
- Check all wire connections
- Test each channel with LED
- Inspect for corrosion or damage

### Quarterly
- Clean terminal contacts
- Check fuse integrity
- Verify power supply output

### Annually
- Replace any worn wires
- Test relay operation with load
- Update firmware if available

---

**Final Tip:** Start simple with 4 channels and LED testing. Once you're comfortable with the operation, you can expand to more channels and connect actual firing elements. The relay modules make it very safe and easy to get started!

# Wiring Diagram and Instructions

## Overview

This document provides detailed wiring instructions for connecting firing elements to your ESP32 firing system controller.

## Safety First

⚠️ **CRITICAL SAFETY WARNINGS**

1. **NEVER** connect firing elements directly to ESP32 GPIO pins
2. **ALWAYS** use appropriate switching devices (MOSFETs or Relays)
3. **USE** separate power supply for firing elements
4. **INCLUDE** fuses and safety disconnects
5. **TEST** with LEDs before connecting actual firing elements
6. **FOR RELAYS**: Add flyback diodes to protect ESP32 from voltage spikes
7. **TIMING CONSIDERATION**: Relays have slower response time (10-50ms)

## Basic Circuit Diagram

### MOSFET Circuit (High-Speed Option)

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

### Relay Circuit (Simpler Option)

#### Using Individual Relays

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

#### Using Relay Modules (Recommended)

```
ESP32 GPIO Pin ─── Relay Module IN
ESP32 5V ──────── Relay Module VCC
ESP32 GND ─────── Relay Module GND

External Power (+) ─── [Fuse] ─── Relay Module COM Terminal
External Power (-) ─────────────── Relay Module GND Terminal
Firing Element ─────────────────── Relay Module NO Terminal
```

**Note**: Relay modules often have built-in flyback diodes and opto-isolators.

## Recommended Components

### Option 1: MOSFETs (Recommended for High-Speed Applications)

**MOSFETs:**
- **IRLZ44N** - Logic level N-channel MOSFET
- **IRLB8721** - Logic level N-channel MOSFET
- **FQP30N06L** - 60V N-channel MOSFET
- **STP55NF06L** - 60V Logic level MOSFET

**Resistors:**
- **470Ω 1/4W** - Gate resistor (protects ESP32 GPIO)
- **10kΩ 1/4W** - Pull-down resistor (prevents false triggering)

**Advantages:**
- Fast switching (microseconds)
- No moving parts (longer lifespan)
- Silent operation
- Can handle high-frequency switching
- Lower power consumption

**Disadvantages:**
- Require heat sinking for high current
- More complex wiring
- Sensitive to static discharge

### Option 2: Relays (Simpler but Slower)

**Relays:**
- **5V or 12V SPDT relays** - Single Pole Double Throw
- **SRD-05VDC-SL-C** - Common 5V relay module
- **JQC-3FF-S-Z** - 12V relay with higher current rating
- **G5LE-14** - Industrial grade relay

**Relay Modules (Recommended):**
- **2-Channel 5V Relay Module** - Easy to connect
- **4-Channel 5V Relay Module** - Multiple channels
- **8-Channel 5V Relay Module** - For larger systems

**Advantages:**
- Simple wiring (often plug-and-play with modules)
- Electrical isolation between control and load
- No heat sinking required
- Can switch AC or DC loads
- More tolerant of wiring mistakes

**Disadvantages:**
- Slower switching (10-50ms response time)
- Limited switching speed (not suitable for rapid sequences)
- Mechanical wear (limited lifespan ~100,000 cycles)
- Audible click sound when switching
- Higher power consumption
- Not suitable for very fast timing sequences

### Fuses
- **5A fast-blow** - For low-power applications
- **10A fast-blow** - For medium-power applications
- **Custom rating** - Based on your specific firing elements

### Power Supply
- **12V DC** - For standard electric matches
- **24V DC** - For higher power requirements
- **Current rating** - Based on simultaneous channel requirements

## Detailed Wiring Instructions

### Option A: MOSFET Wiring (High-Speed)

#### Step 1: Prepare the ESP32

1. Mount the ESP32 on a breadboard or PCB
2. Ensure all power connections are secure
3. Verify the ESP32 is working (LED should blink on boot)

#### Step 2: Connect Gate Resistors

For each channel you plan to use:

```
ESP32 GPIO Pin ─── 470Ω Resistor ─── MOSFET Gate Pin
```

**Example for Channel 0 (GPIO 4):**
- Connect GPIO 4 to one end of a 470Ω resistor
- Connect the other end of the resistor to the MOSFET gate pin

#### Step 3: Add Pull-Down Resistors

For each MOSFET gate:

```
MOSFET Gate Pin ─── 10kΩ Resistor ─── GND
```

This ensures MOSFET stays OFF when ESP32 is starting up.

#### Step 4: Connect MOSFET Source

```
MOSFET Source Pin ─── GND
```

Connect all MOSFET source pins to a common ground rail.

#### Step 5: Connect Firing Elements

```
External Power (+) ─── Fuse ─── Firing Element ─── MOSFET Drain
External Power (-) ────────────────────────┬───────────────────────┐
                                            │                       │
                                           GND (Common Ground) ───┘
```

### Option B: Relay Wiring (Simpler)

#### Step 1: Choose Your Relay Setup

**Option 1: Relay Modules (Recommended for Beginners)**
- Use pre-built relay modules with opto-isolation
- Built-in flyback diodes and protection circuits
- Simple 3-wire connection (VCC, GND, IN)

**Option 2: Individual Relays**
- More wiring but more flexible
- Requires flyback diodes
- Better for custom PCB designs

#### Step 2: Relay Module Wiring

For each relay module channel:

```
ESP32 GPIO Pin ─── Relay Module IN
ESP32 5V ──────── Relay Module VCC
ESP32 GND ─────── Relay Module GND
```

#### Step 3: Individual Relay Wiring

For each individual relay:

```
ESP32 GPIO Pin ─── 470Ω Resistor ─── Relay Coil (+)
Relay Coil (-) ─── GND
ESP32 GPIO Pin ─── [1N4001 Diode] ─── Relay Coil (+)  (Flyback diode)
```

**Flyback Diode Orientation:**
- Cathode (banded end) to Relay Coil (+)
- Anode to Relay Coil (-)

#### Step 4: Connect Firing Elements to Relays

```
External Power (+) ─── Fuse ─── Relay COM Terminal
Relay NO Terminal ─── Firing Element ─── External Power (-)
```

**Note**: Use Normally Open (NO) contacts for safety - circuit is open when relay is off.

#### Step 5: Power Considerations for Relays

**5V Relays:**
- Can be powered from ESP32 5V pin
- Check total current draw (multiple relays may exceed ESP32 capacity)

**12V Relays:**
- Require separate 12V power supply
- Better for multiple relays
- More robust switching

### Step 6: Power Connections

**ESP32 Power:**
- 5V from USB or external 5V supply
- GND connected to common ground

**External Power:**
- Positive terminal to fuse block
- Negative terminal to common ground

**Important**: All grounds must be connected together for proper operation.

## MOSFET vs Relay Comparison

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
| **Power Consumption** | Low | Higher (coil current) |

### When to Use MOSFETs
- **Fast timing sequences** (sub-100ms delays)
- **High-frequency switching**
- **Silent operation required**
- **Long-term reliability critical**
- **Cost-sensitive projects**

### When to Use Relays
- **Simple on/off control**
- **Beginner projects**
- **AC switching required**
- **Electrical isolation needed**
- **Tolerant to wiring mistakes**
- **Longer delays acceptable** (>100ms)

### Timing Considerations for Firing Sequences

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

### 4-Channel Setup

```
ESP32:
GPIO 4 ── 470Ω ──┬── MOSFET1 Gate
GPIO 12 ── 470Ω ──┼── MOSFET2 Gate
GPIO 13 ── 470Ω ──┼── MOSFET3 Gate
GPIO 14 ── 470Ω ──┘── MOSFET4 Gate

Each MOSFET Gate ── 10kΩ ── GND

Power Distribution:
+12V ── 5A Fuse ──┬── Firing Element1 ── MOSFET1 Drain
                  ├── Firing Element2 ── MOSFET2 Drain
                  ├── Firing Element3 ── MOSFET3 Drain
                  └── Firing Element4 ── MOSFET4 Drain

Ground Connections:
ESP32 GND ──┬── MOSFET1 Source
            ├── MOSFET2 Source
            ├── MOSFET3 Source
            ├── MOSFET4 Source
            └── External Power (-)
```

## Testing Procedure

### Phase 1: Basic Connectivity Test

1. **LED Test**: Replace firing elements with LEDs + 330Ω resistors
2. **Power On**: Apply power to both ESP32 and external supply
3. **Web Interface**: Connect to WiFi and open web interface
4. **Channel Test**: Toggle individual channels and verify LEDs light up

### Phase 2: Timing Test

1. **Sequence Test**: Create a simple 2-layer sequence
2. **Timing Verification**: Use a stopwatch to verify delays
3. **Multiple Channels**: Test simultaneous channel activation

### Phase 3: Load Test

1. **Low Power**: Connect low-power resistive loads (1W resistors)
2. **Current Measurement**: Verify current draw is within limits
3. **Heat Check**: Monitor MOSFET temperature during operation

## PCB Design Recommendations

### Layout Considerations

1. **Power Ground Plane**: Use a solid ground plane for power connections
2. **Signal Ground**: Keep ESP32 ground separate from power ground, connect at one point
3. **Gate Resistors**: Place gate resistors close to ESP32 pins
4. **MOSFET Placement**: Allow for heat sinking if needed

### Trace Width

- **Power Traces**: Minimum 1mm for 5A current
- **Gate Traces**: 0.3mm sufficient (low current)
- **Ground Traces**: Use wide traces or ground plane

### Component Placement

- **ESP32**: Away from power components
- **MOSFETs**: Grouped together with heat sink access
- **Fuse Block**: Easy access for replacement
- **Connectors**: Clearly labeled for external connections

## Troubleshooting Guide

### MOSFET Not Switching

**Symptoms**: Channel enabled but no output
**Causes**:
- Gate resistor too large (use 470Ω)
- Pull-down resistor missing
- MOSFET damaged
- GPIO pin not configured correctly

**Solutions**:
- Verify resistor values
- Check MOSFET with multimeter
- Test GPIO output with logic probe

### False Triggering

**Symptoms**: Channel fires without command
**Causes**:
- Missing pull-down resistor
- Electrical noise
- GPIO pin floating during boot

**Solutions**:
- Add 10kΩ pull-down resistors
- Use shielded cables for long runs
- Verify safe GPIO pin selection

### MOSFET Overheating

**Symptoms**: MOSFET gets hot during operation
**Causes**:
- Insufficient heat sinking
- Too much current
- MOSFET not fully saturated

**Solutions**:
- Add heat sink
- Use higher current MOSFET
- Verify gate voltage is sufficient

## Advanced Features

### Current Monitoring

Add current sensing resistors for monitoring each channel:

```
MOSFET Source ── [0.1Ω Sense Resistor] ── GND
                           │
                           └── ADC Input (for current monitoring)
```

### Status LEDs

Add status LEDs for each channel:

```
ESP32 GPIO ── 330Ω ── LED ── GND
```

### Emergency Stop

Hardware emergency stop button:

```
Emergency Stop ──┬── ESP32 GPIO (interrupt)
                 └── Reset Circuit
```

## Safety Circuits

### Watchdog Timer

Implement hardware watchdog for automatic shutdown:

```
555 Timer ── Reset Circuit ── ESP32 Reset
ESP32 Heartbeat ── 555 Timer Reset
```

### Interlock System

Safety interlock to prevent accidental firing:

```
Interlock Switch ── Enable Circuit ── MOSFET Gates
```

## Maintenance

### Regular Checks

1. **Inspect Connections**: Check for loose wires or corrosion
2. **Test Channels**: Verify each channel works with LEDs
3. **Check Fuses**: Replace any blown fuses
4. **Clean Contacts**: Remove any oxidation or debris

### Storage

1. **Disconnect Power**: Remove all power sources
2. **Cover Connections**: Use protective covers on terminals
3. **Dry Storage**: Keep in dry environment to prevent corrosion
4. **Periodic Testing**: Test system monthly to ensure reliability

---

**Disclaimer**: These wiring diagrams are provided for educational purposes. Users are responsible for ensuring all connections meet local electrical codes and safety standards. When in doubt, consult with a qualified electrician.

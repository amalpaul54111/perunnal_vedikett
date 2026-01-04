# Relay Module Shopping List

## Recommended Relay Modules

### Option 1: Complete 8-Channel Relay Module (Recommended)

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

### Option 2: 4-Channel Relay Modules (2x needed)

**Product:** 4-Channel 5V Relay Module
**Approximate Cost:** $8-12 USD each
**Total Cost:** $16-24 USD

**Benefits:**
- More flexible placement
- Can use 4 channels now, add 4 later
- Easier to replace if one fails

### Option 3: Individual 5V Relays (Advanced)

**Product:** SRD-05VDC-SL-C 5V SPDT Relay
**Approximate Cost:** $1-2 USD each
**Total Cost for 16:** $16-32 USD

**Additional Components Needed:**
- Relay sockets (optional but recommended)
- 1N4001 diodes (flyback protection)
- Transistors (if relay coil draws >20mA)
- PCB or breadboard for assembly

## Required Additional Components

### Power Supply
**External Power for Firing Elements:**
- **12V 10A DC Power Supply** - $20-30
  - For standard electric matches
  - Provides plenty of headroom
- **OR 24V 5A DC Power Supply** - $25-35
  - For higher power requirements
  - More efficient for longer wire runs

### Fuses and Holders
- **5A Fast-Blow Fuses** (pack of 5) - $5
- **Fuse Holder with Screw Terminals** - $3
- **Inline Fuse Holders** (optional) - $2 each

### Wiring and Connectors
- **22 AWG Wire** (multiple colors) - $10
- **Wire Strippers/Cutters** - $8
- **Screw Terminal Blocks** - $5
- **Barrier Strips** (for power distribution) - $6

### Testing Equipment
- **Multimeter** - $15-20
- **LED Test Kit** (5mm LEDs + 330Ω resistors) - $5
- **Alligator Clip Leads** - $5

### Safety Equipment
- **Safety Glasses** - $5
- **Fire Extinguisher (Class ABC)** - $25-30
- **Insulated Tools** - $15-20

## Complete Setup Cost Estimate

### Budget Setup (4 channels)
- 4-Channel Relay Module: $10
- 12V Power Supply: $20
- Fuses and holders: $8
- Basic wiring: $10
- **Total: ~$48**

### Full 16-Channel Setup
- 8-Channel Relay Module (x2): $40
- 12V Power Supply: $25
- Fuses and holders: $15
- Complete wiring kit: $20
- Testing equipment: $25
- Safety equipment: $35
- **Total: ~$160**

## Recommended Suppliers

### Online Retailers
1. **Amazon** - Fast shipping, good returns
2. **AliExpress** - Lowest prices, longer shipping
3. **eBay** - Mixed pricing, check seller ratings
4. **SparkFun** - High quality, good documentation
5. **Adafruit** - Excellent tutorials and support

### Local Stores
1. **RadioShack** (if still available)
2. **Fry's Electronics**
3. **Micro Center**
4. **Local electronics suppliers**

## Product Specifications to Look For

### Relay Module Specifications
- **Voltage:** 5V DC (compatible with ESP32)
- **Channels:** 4 or 8 channels
- **Contact Rating:** 10A 250V AC / 10A 30V DC
- **Isolation:** Opto-isolated inputs
- **Input Voltage:** 3.3V-5V compatible
- **LED Indicators:** One per channel
- **Terminal Type:** Screw terminals

### Power Supply Specifications
- **Output:** 12V DC or 24V DC
- **Current:** 5A minimum (10A recommended)
- **Regulation:** Switching power supply
- **Protection:** Over-current, short-circuit
- **Connector:** Barrel jack or screw terminals

## Quality Considerations

### Good Quality Indicators
- **Brand name:** Songle, OMRON, or similar
- **Opto-isolation:** Protects your ESP32
- **LED indicators:** Easy troubleshooting
- **Screw terminals:** Secure connections
- **Good reviews:** Check recent feedback

### Avoid These
- **No-name brands** with poor reviews
- **Missing opto-isolation**
- **Spring terminals** (less reliable)
- **No documentation**
- **Very low prices** (often counterfeit)

## First Purchase Recommendation

**For beginners, I recommend:**

1. **Start with a 4-channel module** ($10-12)
2. **12V 5A power supply** ($20)
3. **Basic wiring kit** ($10)
4. **Multimeter** ($15)

**Initial investment: ~$55**

This gives you a working 4-channel system to test and learn with. You can expand to 8 or 16 channels later once you're comfortable with the setup.

## Assembly Tips

### When Your Parts Arrive
1. **Test the relay module** with LEDs first
2. **Verify power supply voltage** with multimeter
3. **Check all connections** before powering up
4. **Start with one channel** and expand gradually

### Wiring Organization
- **Use different colors** for different functions
- **Label all connections** with tape or markers
- **Keep power wires** separate from signal wires
- **Secure all connections** with screw terminals

---

**Safety Reminder:** Always test with low-power LEDs before connecting actual firing elements. Double-check all connections before applying power.

# Build and Flash Instructions

## Option 1: Arduino IDE (Recommended for Beginners)

### Step 1: Install Arduino IDE
1. Download from https://www.arduino.cc/en/software
2. Install Arduino IDE
3. Open Arduino IDE

### Step 2: Add ESP32 Board Support
1. Go to **Arduino → Preferences**
2. Add this URL to "Additional Board Manager URLs":
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
3. Go to **Tools → Board → Boards Manager**
4. Search for "ESP32" and install "ESP32 by Espressif Systems"

### Step 3: Install Required Libraries
1. Go to **Tools → Manage Libraries**
2. Search for and install:
   - "ArduinoJson" by Benoit Blanchon (version 6.19.4 or later)

### Step 4: Configure Arduino IDE
1. Go to **Tools → Board → ESP32 Arduino → ESP32 Dev Module**
2. Select the correct COM port for your ESP32
3. Set these settings:
   - Flash Frequency: "80MHz"
   - Flash Mode: "QIO"
   - Partition Scheme: "Default 4MB with spiffs"
   - Core Debug Level: "None"

### Step 5: Upload the Code
1. Open `firing_system.ino` in Arduino IDE
2. Click **Upload** (➔ button)
3. Wait for compilation and upload to complete

### Step 6: Verify Installation
1. Open Serial Monitor (**Tools → Serial Monitor**)
2. Set baud rate to 115200
3. You should see output like:
   ```
   Firing System Starting...
   AP IP address: 192.168.4.1
   HTTP server started
   ```

## Option 2: PlatformIO (Advanced)

### Install PlatformIO
```bash
# Install Python3 if not already installed
# Then install PlatformIO
python3 -m pip install platformio

# Or use homebrew on Mac
brew install platformio
```

### Build and Flash
```bash
cd /Users/amalpaul/Development/firing_system
pio run
pio device monitor  # To view serial output
```

## Option 3: VS Code with PlatformIO Extension

### Step 1: Install VS Code
1. Download from https://code.visualstudio.com/
2. Install VS Code

### Step 2: Install PlatformIO Extension
1. Open VS Code
2. Go to Extensions (Ctrl+Shift+X)
3. Search for "PlatformIO IDE" and install

### Step 3: Open Project
1. Open VS Code
2. Go to **File → Open Folder**
3. Select `/Users/amalpaul/Development/firing_system`
4. PlatformIO will detect the project automatically

### Step 4: Build and Upload
1. Click the PlatformIO icon in the sidebar
2. Click the **Build** button (checkmark icon)
3. Click the **Upload** button (arrow icon)

## Troubleshooting

### Common Issues

**"No board available" error:**
- Check USB cable connection
- Install ESP32 drivers (CH340 or CP210x)
- Try different USB port

**"Upload failed" error:**
- Press and hold BOOT button while uploading
- Try slower upload speed
- Check board selection in Tools

**"Compilation error" for ArduinoJson:**
- Make sure ArduinoJson library is installed
- Use version 6.19.4 or later

**"Access denied" on COM port:**
- Close Serial Monitor before uploading
- Restart Arduino IDE
- Check if another program is using the port

### ESP32 Board Detection

**Mac:**
```bash
ls /dev/cu.*
# Look for /dev/cu.usbserial-XXXX or /dev/cu.wchusbserialXXXXX
```

**Windows:**
- Open Device Manager
- Look under "Ports (COM & LPT)"
- Note the COM port number

### First Boot Verification

After successful upload, the ESP32 should:
1. Create WiFi network "FiringSystem"
2. Show IP address 192.168.4.1
3. Start web server on port 80
4. Blue LED should be blinking

## Testing the System

### Step 1: Connect to WiFi
1. Connect your computer/phone to "FiringSystem" network
2. Password: "fire12345"

### Step 2: Open Web Interface
1. Open web browser
2. Go to http://192.168.4.1
3. You should see the firing system control interface

### Step 3: Test with LEDs
Before connecting firing elements:
1. Connect an LED + 330Ω resistor to a relay channel
2. Test the channel from the web interface
3. Verify the LED turns on/off

## Next Steps

Once the firmware is successfully flashed:
1. Follow the relay setup guide
2. Test with LEDs first
3. Connect actual firing elements
4. Create your firing sequences

---

**Need Help?** If you encounter any issues during installation, check the troubleshooting section above or refer to the wiring diagram for proper connections.

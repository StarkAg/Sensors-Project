# Uploading to ESP8266 from Cursor

## Option 1: Using Arduino CLI (Recommended)

1. **Install Arduino CLI:**
   ```bash
   brew install arduino-cli
   ```

2. **Install ESP8266 board support:**
   ```bash
   arduino-cli core update-index
   arduino-cli core install esp8266:esp8266
   ```

3. **Install required libraries:**
   ```bash
   arduino-cli lib install "DHT sensor library"
   ```

4. **Find your ESP8266 port:**
   ```bash
   arduino-cli board list
   ```
   (Look for something like `/dev/cu.usbserial-*` or `/dev/cu.wchusbserial*`)

5. **Compile and upload:**
   ```bash
   cd sketch_nov4a
   arduino-cli compile --fqbn esp8266:esp8266:nodemcuv2 sketch_nov4a.ino
   arduino-cli upload -p /dev/cu.YOUR_PORT --fqbn esp8266:esp8266:nodemcuv2 sketch_nov4a.ino
   ```

## Option 2: Using Arduino IDE

1. Open Arduino IDE
2. Install ESP8266 board support:
   - File → Preferences → Additional Board Manager URLs
   - Add: `https://arduino.esp8266.com/stable/package_esp8266com_index.json`
   - Tools → Board → Boards Manager → Search "ESP8266" → Install
3. Open `sketch_nov4a/sketch_nov4a.ino` in Arduino IDE
4. Select board: Tools → Board → NodeMCU 1.0 (ESP-12E Module)
5. Select port: Tools → Port → (your ESP8266 port)
6. Click Upload

## Option 3: PlatformIO (if extension available)

1. Install PlatformIO IDE extension in Cursor
2. Open project folder
3. Use PlatformIO toolbar to build/upload


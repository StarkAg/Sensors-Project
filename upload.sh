#!/bin/bash
# Upload script for ESP8266

echo "🔍 Checking ESP8266 board support..."
arduino-cli core list | grep -q esp8266 || {
  echo "📦 Installing ESP8266 board support..."
  arduino-cli core update-index
  arduino-cli core install esp8266:esp8266
}

echo "📦 Installing DHT library..."
arduino-cli lib install "DHT sensor library" 2>/dev/null || echo "Library may already be installed"

echo "🔍 Finding ESP8266 board..."
PORT=$(arduino-cli board list | grep -i "esp8266\|nodemcu\|ch340\|cp210\|usbserial" | head -1 | awk '{print $1}')

if [ -z "$PORT" ]; then
  echo "❌ No ESP8266 board found!"
  echo "Available boards:"
  arduino-cli board list
  echo ""
  echo "Please connect your ESP8266 and run again, or specify port manually:"
  echo "  ./upload.sh /dev/cu.YOUR_PORT"
  exit 1
fi

echo "✅ Found board at: $PORT"
echo ""
echo "🔨 Compiling..."
cd sketch_nov4a
arduino-cli compile --fqbn esp8266:esp8266:nodemcuv2 sketch_nov4a.ino

if [ $? -eq 0 ]; then
  echo ""
  echo "⬆️  Uploading to $PORT..."
  arduino-cli upload -p "$PORT" --fqbn esp8266:esp8266:nodemcuv2 sketch_nov4a.ino
  if [ $? -eq 0 ]; then
    echo ""
    echo "✅ Upload successful!"
    echo "📡 Connect to WiFi: ESP_Sensor_Station (password: stark954)"
    echo "🌐 Open: http://192.168.4.1"
  else
    echo "❌ Upload failed!"
  fi
else
  echo "❌ Compilation failed!"
fi


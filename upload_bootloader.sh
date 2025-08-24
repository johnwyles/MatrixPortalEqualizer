#!/bin/bash

echo "Double-tap the RESET button on Matrix Portal M4 NOW..."
echo "Watching for bootloader mode..."

# Wait for device to disappear (entering bootloader)
while [ -e /dev/ttyACM0 ]; do
    sleep 0.1
done

echo "Device entering bootloader mode..."

# Wait for bootloader device to appear
for i in {1..50}; do
    if [ -e /dev/ttyACM0 ] || [ -e /dev/ttyACM1 ]; then
        echo "Bootloader detected! Uploading..."
        
        # Try with the detected port
        if [ -e /dev/ttyACM0 ]; then
            PORT="ttyACM0"
        else
            PORT="ttyACM1"
        fi
        
        ~/.arduino15/packages/adafruit/tools/bossac/1.8.0-48-gb176eee/bossac -i -d --port=$PORT -U --offset=0x4000 -w ~/.cache/arduino/sketches/D6A4C59CC140195861E7877FBBD8E41C/MatrixPortalEqualizer.ino.bin -R
        
        if [ $? -eq 0 ]; then
            echo "✅ Upload successful!"
            exit 0
        fi
    fi
    sleep 0.1
done

echo "❌ Bootloader not detected in time"
exit 1
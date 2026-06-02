#!/bin/bash
# MQTT IoT Demo Build Script

set -e

TSN_DIR="../../tsn"
HTML_NATIVE_IOT_DIR="../../html-native-iot"
NATIVE_DIR="./Native"

echo "=== MQTT IoT Demo Build ==="

# Step 1: Generate TypeScript from HTML
echo "[1/4] Generating ui.ts from ui.html..."
$HTML_NATIVE_IOT_DIR/target/debug/html-native-iot.exe ui.html -o ui.ts

# Step 2: Compile TypeScript to native object
echo "[2/4] Compiling ui.ts to ui.o..."
$TSN_DIR/target/debug/tsn.exe ui.ts -o ui.o

# Step 3: Link with modular C runtime
echo "[3/4] Linking mqtt-iot.exe..."
gcc ui.o \
    runtime/runtime_core.c \
    runtime/runtime_dom.c \
    runtime/runtime_mqtt.c \
    $NATIVE_DIR/device_simulator.c \
    -o mqtt-iot.exe -lmosquitto -lpthread

# Step 4: Done
echo "[4/4] Build complete: mqtt-iot.exe"
echo ""
echo "Run: ./mqtt-iot.exe"
echo ""
echo "Prerequisites:"
echo "  1. Start MQTT broker: mosquitto -v"
echo "  2. Install mosquitto: apt-get install mosquitto"
echo "  3. Build tsn: cd ../../tsn && cargo build"
echo "  4. Build html-native-iot: cd ../../html-native-iot && cargo build"
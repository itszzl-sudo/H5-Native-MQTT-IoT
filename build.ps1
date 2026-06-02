# MQTT IoT Demo Build Script (Windows)

$ErrorActionPreference = "Stop"

$TSN_DIR = "..\..\tsn"
$HTML_NATIVE_IOT_DIR = "..\..\html-native-iot"
$NATIVE_DIR = ".\Native"

Write-Host "=== MQTT IoT Demo Build ==="

# Step 1: Generate TypeScript from HTML
Write-Host "[1/4] Generating ui.ts from ui.html..."
& $HTML_NATIVE_IOT_DIR\target\debug\html-native-iot.exe ui.html -o ui.ts

# Step 2: Compile TypeScript to native object
Write-Host "[2/4] Compiling ui.ts to ui.o..."
& $TSN_DIR\target\debug\tsn.exe ui.ts -o ui.o

# Step 3: Link with modular C runtime
Write-Host "[3/4] Linking mqtt-iot.exe..."
gcc ui.o `
    runtime\runtime_core.c `
    runtime\runtime_dom.c `
    runtime\runtime_mqtt.c `
    $NATIVE_DIR\device_simulator.c `
    -o mqtt-iot.exe -lmosquitto -lpthread

# Step 4: Done
Write-Host "[4/4] Build complete: mqtt-iot.exe"
Write-Host ""
Write-Host "Run: .\mqtt-iot.exe"
Write-Host ""
Write-Host "Prerequisites:"
Write-Host "  1. Start MQTT broker: mosquitto -v"
Write-Host "  2. Install mosquitto: choco install mosquitto"

# MQTT IoT Demo

A pure-software simulated MQTT IoT control panel — no hardware required.

## Architecture

```
ui.html (HTML + inline script)
    ↓ html-native-iot
ui.ts (TypeScript)
    ↓ tsn (Cranelift)
ui.o (Native object)
    ↓ gcc + mosquitto
mqtt-iot.exe (Native executable)
    ├── Native Layer (C)
    │   ├── Local MQTT Broker (mosquitto)
    │   ├── MQTT Client
    │   └── Virtual IoT Device Simulator
    └── UI Layer (tsn-compiled)
        ├── Device status card
        ├── Remote control buttons
        └── Temperature trend display
```

## Build

### Prerequisites

1. **tsn**: `cd ../../tsn_new && cargo build`
2. **html-native-iot**: `cd ../../html-native-iot && cargo build`
3. **mosquitto**: Windows: `choco install mosquitto` or download from https://mosquitto.org/download/
4. **gcc**: MinGW or MSVC with C support

### Windows (PowerShell)

```powershell
.\build.ps1
```

### Linux/macOS

```bash
chmod +x build.sh
./build.sh
```

## Run

```bash
# Start local MQTT broker (in another terminal)
mosquitto -v

# Run the demo
.\mqtt-iot.exe
```

## MQTT Topics

| Topic | Direction | Payload |
|-------|----------|---------|
| `/device/sensor/data` | Device → UI | `{"temp":24.5,"humidity":55,"relay":0}` |
| `/device/cmd/relay` | UI → Device | `{"relay":1}` |

## UI Features

- **Device Status Card**: Online/offline status, temperature, humidity, relay state
- **Remote Control**: ON/OFF buttons for relay control
- **Temperature Trend**: ASCII art chart (last 30 samples)

## How It Works

1. Native layer starts virtual device simulator (1s telemetry cycle)
2. UI connects to local MQTT broker, subscribes to `/device/sensor/data`
3. Device publishes telemetry → UI auto-updates
4. User clicks ON/OFF → UI publishes `/device/cmd/relay` → Device updates state

## tsn Plugins Used

- **tsn-dom-iot**: Minimal DOM API (`document.*`, `element.*`, `dom.mainLoop`)
- **tsn-mqtt**: MQTT client API (`mqtt.connect`, `mqtt.subscribe`, `mqtt.publish`)

## License

MIT
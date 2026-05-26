# Smart Pet Feeder

An ESP32-based smart pet feeder that combines scheduled feeding, MQTT communication, weight sensing, and RFID-based pet identification.

The mobile app sends feeding schedules to the ESP32 through MQTT. The device stores the schedules, dispenses food at the configured time, measures the remaining food weight, and publishes the feeding result back to the app.

A key hardware feature is the RFID collar recognition system. Each pet can wear an RFID tag on its collar, and the feeder identifies the individual pet before opening or closing the access door. This allows the system to control feeding access per pet, instead of treating every animal the same.

## Demo

### Demo Video

<video src="assets/ILLI_demo.mp4" controls width="640"></video>

If the video does not play directly on GitHub, use the link below.

[Watch demo video](assets/ILLI_demo.mp4)

### Project Images

<p>
  <img src="assets/ILLO_poster.jpg" alt="Project poster" width="420">
</p>

<p>
  <img src="assets/ILLO_competition.jpg" alt="Competition photo" width="420">
</p>

<p>
  <img src="assets/ILLO_award.jpg" alt="Award certificate" width="360">
</p>

## My Role

My main responsibility in this project was designing and implementing the **MQTT communication layer between the ESP32 device and the mobile app**.

- Initialized the ESP32 MQTT client and connected it to a HiveMQ Cloud broker
- Designed MQTT topics for app-to-device commands and device-to-app status messages
- Received feeding schedule add, update, and delete commands from the app
- Parsed JSON command payloads and applied them to the internal feeding schedule
- Stored schedules persistently using ESP32 `Preferences`
- Published feeding completion status, including schedule ID, time, and remaining weight
- Separated the MQTT callback from the actual message-processing logic to keep the main loop responsive
- Added periodic reconnection logic for more stable MQTT operation

## Features

- Mobile app controlled feeding schedule
- MQTT-based communication between the app and ESP32
- JSON command protocol for schedule management
- Automatic feeding based on saved schedules
- RFID collar recognition for individual pet identification
- Servo-controlled access door that opens or closes based on the recognized pet
- Load cell based food weight measurement
- Stepper motor based food dispensing
- Feeding completion status publishing through MQTT

## MQTT Communication

MQTT communication is implemented in `src/pet-feeder/MqttHandler.cpp` and `src/pet-feeder/MqttHandler.h`.

### Topics

| Direction | Topic | Description |
| --- | --- | --- |
| App -> ESP32 | `feeder/ESP_FEEDER_01/command` | Sends schedule add, update, and delete commands |
| ESP32 -> App | `feeder/ESP_FEEDER_01/response` | Returns the real schedule ID after a new schedule is created |
| ESP32 -> App | `feeder/ESP_FEEDER_01/status` | Sends feeding completion status with time, schedule ID, and remaining weight |

### Command Examples

Add a schedule:

```json
{
  "action": "set_schedule",
  "temp_id": "tmp-1",
  "time": "08:30",
  "amount": 50
}
```

Update a schedule:

```json
{
  "action": "set_schedule",
  "id": 123456,
  "time": "19:00",
  "amount": 70
}
```

Delete a schedule:

```json
{
  "action": "delete_schedule",
  "id": 123456
}
```

### Response Examples

Schedule creation response:

```json
{
  "action": "schedule_added",
  "temp_id": "tmp-1",
  "id": 123456,
  "time": "08:30",
  "amount": 50
}
```

Feeding completion status:

```json
{
  "id": 123456,
  "time": "08:31",
  "weight": 42.5
}
```

## Project Structure

```text
src/pet-feeder/
|-- pet-feeder.ino       # Main loop, Wi-Fi, NTP, MQTT, and UnitTask initialization
|-- MqttHandler.cpp      # MQTT connection, command handling, and status publishing
|-- MqttHandler.h
|-- Unit_task.cpp        # Feeding schedule execution and device-level integration
|-- Feeder.cpp           # Food dispensing motor control
|-- WeightSensor.cpp     # Load cell weight measurement
|-- Rfid.cpp             # RFID collar recognition and access control
`-- config.h             # Wi-Fi, MQTT, topic, and pin configuration
```

Prototype and module-level test code is included in `loadcell_*`, `RFID_ver_01`, `Speaker_ver_01`, and `main_structure`.

## Tech Stack

- ESP32
- Arduino IDE
- MQTT
- HiveMQ Cloud
- PubSubClient
- ArduinoJson
- Preferences
- HX711 Load Cell
- MFRC522 RFID
- ESP32Servo
- AccelStepper / TMCStepper

## Setup

1. Open `src/pet-feeder/pet-feeder.ino` in Arduino IDE.
2. Install the required libraries.
   - PubSubClient
   - ArduinoJson
   - HX711
   - MFRC522
   - ESP32Servo
   - AccelStepper
   - TMCStepper
3. Update `src/pet-feeder/config.h` with your Wi-Fi, MQTT broker, topic, and pin settings.
4. Select the ESP32 board and upload the sketch.
5. Publish JSON commands to the command topic from the app or an MQTT client.

## Configuration Notice

`config.h` uses placeholder values for Wi-Fi and MQTT credentials. Replace them with your own local settings before uploading to the ESP32.

```cpp
namespace Config {
    namespace WIFI {
        static const char* SSID = "YOUR_WIFI_SSID";
        static const char* PASSWORD = "YOUR_WIFI_PASSWORD";
    }

    namespace MQTT {
        static const char* SERVER = "YOUR_MQTT_SERVER";
        static constexpr int PORT = 8883;
        static const char* USER = "YOUR_MQTT_USER";
        static const char* PASSWORD = "YOUR_MQTT_PASSWORD";
    }
}
```

## Reflection

This project helped me understand the full communication flow of an IoT device connected to a mobile app. I focused especially on keeping MQTT communication stable on the ESP32 by separating message reception from heavier JSON parsing and schedule update logic.

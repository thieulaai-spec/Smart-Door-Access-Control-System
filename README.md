# Smart Door Access Control System

Two-door access control project with two ESP8266 (NodeMCU) nodes talking over UDP. Supports keypad password entry, servo locking, PIR motion alerts, scheduled access hours (RTC + NTP), and a simple status web page served directly from ESP1.

## Files

- `ESP1.ino` - door 1 controller, DS1307 RTC + NTP scheduling, HTTP status/schedule page, UDP relay
- `ESP2.ino` - door 2 controller, PIR motion sensor, keypad, servo, UDP communication with ESP1

## Hardware / Libraries

ESP8266 (NodeMCU), 4x3 keypad, servo motor, DS1307 RTC, I2C 16x2 LCD, PIR sensor, `ESP8266WiFi`, `ESP8266WebServer`, `WiFiUdp`, `NTPClient`, `RTClib`, `Keypad`, `LiquidCrystal_I2C`, `Servo`.

## Setup

Before flashing `ESP1.ino` and `ESP2.ino`:
1. Replace `YOUR_WIFI_SSID` and `YOUR_WIFI_PASSWORD` with your network credentials.
2. Set `remoteIP` in `ESP1.ino` to ESP2's IP and `receiverIP` in `ESP2.ino` to ESP1's IP.
3. Update the example `passwords[]` array with your own passcodes.
4. Check Serial Monitor at `115200` baud to get each board's LAN IP.

#include <Wire.h>
#include <ESP8266WiFi.h>
#include <Keypad.h>
#include <WiFiUdp.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo myServo;
unsigned int localUdpPort = 1234;
char incomingPacket[255];

const int SENSOR_PIN = D3;
const byte ROWS = 4;
const byte COLS = 3;

char keys[ROWS][COLS] = {
  {'1', '2', '3'},
  {'4', '5', '6'},
  {'7', '8', '9'},
  {'*', '0', '#'}
};

byte rowPins[ROWS] = {9, 10, 1, 2};
byte colPins[COLS] = {14, 12, 13};
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

// Example passcodes; replace before flashing
String passwords[] = {"1234", "5678", "0000"};
int num_passwords = sizeof(passwords) / sizeof(passwords[0]);

String input_password = "";
bool access_granted = false;

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

const char* receiverIP = "YOUR_ESP1_IP";
const int UDP_PORT = 12345;
WiFiUDP udp;

bool motionDetected = false;

void setup() {
  Serial.begin(115200);
  setupPins();
  connectWiFi();

  udp.begin(localUdpPort);
  Serial.printf("UDP listening on port %d\n", localUdpPort);

  myServo.attach(16); // NodeMCU D0
  myServo.write(0);
  delay(2000);
  lcd.begin();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Enter Password:");
}

void pass() {
  char key = keypad.getKey();
  if (!key) return;

  if (key == '#') {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Checking...");

    if (checkPassword(input_password)) {
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Access Granted!");
      lcd.setCursor(0, 1);
      lcd.print("Cua 2 mo");
      delay(3000);
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Enter Password:");
      myServo.write(70);
      delay(10000);
      myServo.write(0);
    } else {
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Access Denied!");
      delay(2000);
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Enter Password:");
    }
    input_password = "";
  } else if (key == '*') {
    input_password = "";
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Enter Password:");
  } else if (input_password.length() < 16) {
    input_password += key;
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Password:");
    lcd.setCursor(0, 1);
    lcd.print(input_password);
  }
}

bool checkPassword(String input) {
  for (int i = 0; i < num_passwords; i++) {
    if (input == passwords[i]) {
      return true;
    }
  }
  return false;
}

void loop() {
  checkMotion();
  sendSensorAlert();
  receiveUDP();
  delay(200);
}

void setupPins() {
  pinMode(SENSOR_PIN, INPUT);
}

void connectWiFi() {
  Serial.println();
  Serial.print("Connecting WiFi: ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi connected");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
}

void checkMotion() {
  bool currentMotion = isMotionDetected();
  if (currentMotion && !motionDetected) {
    motionDetected = true;
  } else if (!currentMotion && motionDetected) {
    motionDetected = false;
  }
}

bool isMotionDetected() {
  return digitalRead(SENSOR_PIN) == HIGH;
}

void sendSensorAlert() {
  String sensorData = motionDetected ? "Cảnh báo: Có đột nhập" : "Không có đột nhập";
  udp.beginPacket(receiverIP, UDP_PORT);
  udp.print(sensorData);
  udp.endPacket();
  Serial.println(sensorData);
}

void receiveUDP() {
  int packetSize = udp.parsePacket();
  if (!packetSize) return;

  int len = udp.read(incomingPacket, sizeof(incomingPacket) - 1);
  if (len > 0) {
    incomingPacket[len] = '\0';
  }
  Serial.printf("UDP command: %s\n", incomingPacket);

  if (strcmp(incomingPacket, "START_SERVO") == 0) {
    myServo.write(70);
    delay(200);
  }
  if (strcmp(incomingPacket, "START_SERVO1") == 0) {
    myServo.write(0);
    delay(200);
    pass();
  }
}

#include <ESP8266WiFi.h>
#include <WiFiUdp.h>
#include <NTPClient.h>
#include <RTClib.h>
#include <ESP8266WebServer.h>
#include <Keypad.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

RTC_DS1307 rtc;
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", 7 * 3600); // UTC+7
ESP8266WebServer webServer(80);
LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo servo;

const char* remoteIP = "YOUR_ESP2_IP";
unsigned int remoteUdpPort = 1234;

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

// Default allowed access windows (hour:minute)
int START_HOUR = 6;
int START_MINUTE = 0;
int END_HOUR = 8;
int END_MINUTE = 35;

int START_HOUR2 = 6;
int START_MINUTE2 = 0;
int END_HOUR2 = 8;
int END_MINUTE2 = 35;

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
const int UDP_PORT = 12345;
WiFiUDP udp;
bool motionDetected = false;
bool sensorActive = true;
String udpMessage = "";

void setup() {
  Serial.begin(115200);
  setupPins();
  setupRTC();
  connectWiFi();
  setupWebServer();
  timeClient.begin();
  servo.attach(16); // NodeMCU D0
  servo.write(35);
  delay(2000);
  udp.begin(UDP_PORT);
  lcd.begin();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Enter Password:");
}

void setupPins() {
  pinMode(SENSOR_PIN, INPUT);
}

void setupRTC() {
  Wire.begin();
  if (!rtc.begin()) {
    Serial.println("RTC not found");
    while (1) delay(10);
  }
  if (!rtc.isrunning()) {
    Serial.println("RTC not running, setting compile time");
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }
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
      lcd.print("Cua 1 mo");
      delay(3000);
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Enter Password:");
      servo.write(150);
      delay(10000);
      servo.write(35);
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

void checkMotionSensor() {
  motionDetected = isMotionDetected();
}

bool isMotionDetected() {
  return digitalRead(SENSOR_PIN) == HIGH;
}

void receiveUDP() {
  int packetSize = udp.parsePacket();
  if (packetSize) {
    char packetBuffer[255];
    int len = udp.read(packetBuffer, sizeof(packetBuffer) - 1);
    if (len > 0) {
      packetBuffer[len] = '\0';
      udpMessage = String(packetBuffer);
      Serial.println("UDP received: " + udpMessage);
    }
  }
}

void sendUDP() {
  const char* command = "START_SERVO";
  udp.beginPacket(remoteIP, remoteUdpPort);
  udp.write(command);
  udp.endPacket();
  Serial.println("Sent: START_SERVO");
  delay(200);
}

void sendUDP1() {
  const char* command = "START_SERVO1";
  udp.beginPacket(remoteIP, remoteUdpPort);
  udp.write(command);
  udp.endPacket();
  Serial.println("Sent: START_SERVO1");
  delay(200);
}

void loop() {
  webServer.handleClient();
  timeClient.update();

  DateTime now = timeClient.getEpochTime();
  DateTime now2 = timeClient.getEpochTime();

  if (isWithinAllowedTime(now) && isWithinAllowedTime2(now2)) {
    servo.write(150);
    sendUDP();
    delay(200);
  } else if (!isWithinAllowedTime(now) && isWithinAllowedTime2(now2)) {
    if (!access_granted) {
      servo.write(35);
      sendUDP();
      pass();
    }
  } else if (isWithinAllowedTime(now) && !isWithinAllowedTime2(now2)) {
    if (!access_granted) {
      servo.write(150);
      delay(200);
      sendUDP1();
    } else {
      delay(200);
    }
  } else {
    if (!access_granted) {
      servo.write(35);
      sendUDP1();
      pass();
    } else {
      delay(200);
    }
  }

  checkMotionSensor();
  receiveUDP();
  delay(200);
}

bool isWithinAllowedTime(DateTime currentTime) {
  int currentHour = currentTime.hour();
  int currentMinute = currentTime.minute();
  return (currentHour > START_HOUR || (currentHour == START_HOUR && currentMinute >= START_MINUTE)) &&
         (currentHour < END_HOUR || (currentHour == END_HOUR && currentMinute <= END_MINUTE));
}

bool isWithinAllowedTime2(DateTime currentTime2) {
  int currentHour2 = currentTime2.hour();
  int currentMinute2 = currentTime2.minute();
  return (currentHour2 > START_HOUR2 || (currentHour2 == START_HOUR2 && currentMinute2 >= START_MINUTE2)) &&
         (currentHour2 < END_HOUR2 || (currentHour2 == END_HOUR2 && currentMinute2 <= END_MINUTE2));
}

void setupWebServer() {
  webServer.on("/", HTTP_GET, []() {
    DateTime now = timeClient.getEpochTime();
    DateTime now2 = timeClient.getEpochTime();
    if (isWithinAllowedTime(now) && isWithinAllowedTime2(now2)) {
      sendAllowedTimeAlertToWebClient("Hệ thống chống trộm 1", "Đang trong thời gian cho phép vào/ra", now);
    } else if (!isWithinAllowedTime(now) && isWithinAllowedTime2(now2)) {
      sendAllowedTimeAlertToWebClient("Hệ thống chống trộm 1", motionDetected ? "Cảnh báo: Có đột nhập" : "Không có đột nhập", now);
    } else if (isWithinAllowedTime(now) && !isWithinAllowedTime2(now2)) {
      sendAlertToWebClient("Hệ thống chống trộm 1", "Đang trong thời gian cho phép vào/ra", now, udpMessage);
    } else {
      sendAlertToWebClient("Hệ thống chống trộm 1", motionDetected ? "Cảnh báo: Có đột nhập" : "Không có đột nhập", now, udpMessage);
    }
  });

  webServer.on("/edit-time", HTTP_GET, []() {
    String editPage =
      "<!DOCTYPE html><html lang=\"en\"><head><meta charset=\"UTF-8\">"
      "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">"
      "<title>Chỉnh sửa thời gian</title>"
      "</head><body>"
      "<h2>Chỉnh sửa thời gian</h2>"
      "<form action='/save-time' method='post'>"
      "<label for='start-time'>Thời gian bắt đầu 1:</label><br>"
      "<input type='time' id='start-time' name='start-time'><br>"
      "<label for='end-time'>Thời gian kết thúc 1:</label><br>"
      "<input type='time' id='end-time' name='end-time'><br><br>"
      "<label for='start-time2'>Thời gian bắt đầu 2:</label><br>"
      "<input type='time' id='start-time2' name='start-time2'><br>"
      "<label for='end-time2'>Thời gian kết thúc 2:</label><br>"
      "<input type='time' id='end-time2' name='end-time2'><br><br>"
      "<input type='submit' value='Lưu'>"
      "</form></body></html>";

    webServer.send(200, "text/html", editPage);
  });

  webServer.on("/save-time", HTTP_POST, []() {
    String startTime = webServer.arg("start-time");
    String endTime = webServer.arg("end-time");
    String startTime2 = webServer.arg("start-time2");
    String endTime2 = webServer.arg("end-time2");

    START_HOUR = startTime.substring(0, 2).toInt();
    START_MINUTE = startTime.substring(3).toInt();
    END_HOUR = endTime.substring(0, 2).toInt();
    END_MINUTE = endTime.substring(3).toInt();

    START_HOUR2 = startTime2.substring(0, 2).toInt();
    START_MINUTE2 = startTime2.substring(3).toInt();
    END_HOUR2 = endTime2.substring(0, 2).toInt();
    END_MINUTE2 = endTime2.substring(3).toInt();

    webServer.sendHeader("Location", "/", true);
    webServer.send(302, "text/plain", "");
  });

  webServer.begin();
}

void sendAlertToWebClient(String title, String message, DateTime currentTime, String udpMessage) {
  String timeStr = String(currentTime.hour()) + ":" + String(currentTime.minute());

  String alertPage =
    "<!DOCTYPE html><html lang=\"en\"><head><meta charset=\"UTF-8\">"
    "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">"
    "<meta http-equiv=\"refresh\" content=\"5\">"
    "<title>" + title + "</title>"
    "<style>"
    "body {font-family: Arial, sans-serif; text-align: center; margin: 24px;}"
    ".alert {padding: 20px; margin: 16px auto; max-width: 480px; background-color: #f44336; color: white; border-radius: 10px;}"
    "</style>"
    "</head><body>"
    "<div class='alert'>"
    "<h2>" + title + "</h2>"
    "<p>" + message + "</p>"
    "<p>Thời gian: " + timeStr + "</p>"
    "</div>"
    "<div class='alert'>"
    "<h2>Hệ thống chống trộm 2</h2>"
    "<p>" + udpMessage + "</p>"
    "<p>Thời gian: " + timeStr + "</p>"
    "</div></body></html>";

  webServer.send(200, "text/html", alertPage);
}

void sendAllowedTimeAlertToWebClient(String title, String message, DateTime currentTime) {
  String timeStr = String(currentTime.hour()) + ":" + String(currentTime.minute());

  String alertPage =
    "<!DOCTYPE html><html lang=\"en\"><head><meta charset=\"UTF-8\">"
    "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">"
    "<meta http-equiv=\"refresh\" content=\"5\">"
    "<title>" + title + "</title>"
    "<style>"
    "body {font-family: Arial, sans-serif; text-align: center; margin: 24px;}"
    ".alert {padding: 20px; margin: 16px auto; max-width: 480px; background-color: #f44336; color: white; border-radius: 10px;}"
    ".ok {padding: 20px; margin: 16px auto; max-width: 480px; background-color: #4CAF50; color: white; border-radius: 10px;}"
    "</style>"
    "</head><body>"
    "<div class='alert'>"
    "<h2>" + title + "</h2>"
    "<p>" + message + "</p>"
    "<p>Thời gian: " + timeStr + "</p>"
    "</div>"
    "<div class='ok'>"
    "<h2>Hệ thống chống trộm 2</h2>"
    "<p>Đang trong thời gian cho phép vào/ra</p>"
    "<p>Thời gian: " + timeStr + "</p>"
    "</div></body></html>";

  webServer.send(200, "text/html", alertPage);
}

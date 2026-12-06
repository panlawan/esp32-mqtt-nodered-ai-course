// Lab 2.4 + 2.5 - ESP32 publish telemetry เป็น JSON และ subscribe รับคำสั่งควบคุม
// โค้ดนี้คือ "ตัวจบ" ของวันที่ 2 และเป็นฐานของโครงงานวันที่ 3
//
// ไลบรารีที่ต้องมี
//   WiFi (มากับ core), PubSubClient, ArduinoJson,
//   LiquidCrystal I2C (จอ LCD 20x4 ที่ 0x27)
//
// การเตรียมแผง
//   - จัมเปอร์ JGPIO36 JGPIO39 ต่อชิดฝั่ง P  (P1 P2 เข้า GPIO36 GPIO39)
//   - จัมเปอร์ J-LCD OLED ต่อชิดซ้ายมือ (จ่ายไฟให้จอ LCD)
//   - จัมเปอร์ JVo เลือก 12V ถ้าจะให้บัสเซอร์ทำงาน มิฉะนั้นเลือก 3.3V
//   - ถ้าจะใช้บัสเซอร์ ต่อสายจากเทอร์มินอล Do19 ที่ CON2 ไปเข้าขั้ว Buzzer ที่ CON3
//
// สิ่งที่ผู้เรียนต้องแก้มีสามบรรทัด คือ MQTT_USER, MQTT_PASS, DEVICE_ID (ใช้เลขที่นั่งเดียวกัน)
//
// PlatformIO: environment ชื่อ lab2_5
//   คอมไพล์และอัปโหลด   pio run -e lab2_5 -t upload
//   เปิดหน้าต่างอนุกรม   pio device monitor
//
// ไฟล์นี้เป็น .cpp ไม่ใช่ .ino จึงต้อง include Arduino.h เอง
// และต้องนิยามฟังก์ชันก่อนบรรทัดที่เรียกใช้เสมอ

#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ---------- ตั้งค่า ----------
const char* WIFI_SSID = "YOUR_WIFI_SSID";       // ชื่อ Wi-Fi 2.4 GHz ของตัวเอง
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";   // รหัส Wi-Fi ของตัวเอง

// broker คือ Mosquitto บน Raspberry Pi ในวง LAN เดียวกับบอร์ด
// ชื่อผู้ใช้ตรงกับ DEVICE_ID เพราะ acl ของ broker ให้แต่ละบอร์ดเขียนได้เฉพาะ topic ของตัวเอง
const char* MQTT_HOST = "192.168.1.50";       // ไอพีของ Raspberry Pi ที่รัน Mosquitto (คู่มือ docs/ บทที่ 2)
const int   MQTT_PORT = 1883;
const char* MQTT_USER = "esp32-07";            // ตรงกับ DEVICE_ID เสมอ
const char* MQTT_PASS = "รหัสของ esp32-07 จากไฟล์ .env บน Raspberry Pi";

const char* SITE      = "lab1";
const char* DEVICE_ID = "esp32-07";           // ใช้เลขที่นั่งของตัวเอง ห้ามซ้ำกับเพื่อน

// ---------- ขาตามผังของชุดทดลอง ----------
const int PIN_LEVEL  = 36;    // P1 ค่ากระบวนการ  อยู่กลุ่ม ADC1 จึงใช้กับ WiFi ได้
const int PIN_SETPT  = 39;    // P2 ค่าตั้งหน้างาน อยู่กลุ่ม ADC1 เช่นกัน
const int PIN_OUT    = 23;    // Do23 มี LED บนแผง ใช้เป็นเอาต์พุตที่สั่งจากระยะไกล
const int PIN_ALARM  = 19;    // Do19 ต่อไปบัสเซอร์ได้
const int PIN_SW_MAN = 15;    // SW1 ใช้สั่งด้วยมือที่หน้างาน

// ---------- topic ----------
char topicTelemetry[64];
char topicStatus[64];
char topicCmdOut[64];
char topicCmdInterval[64];

// ---------- object ----------
WiFiClient   net;
PubSubClient mqtt(net);
LiquidCrystal_I2C lcd(0x27, 20, 4);

// ---------- สถานะ ----------
bool outState = false;
unsigned long publishInterval = 10000;        // สั่งเปลี่ยนได้จาก Node-RED
unsigned long lastPublish = 0;
unsigned long lastReconnectAttempt = 0;
unsigned long lastScreen = 0;
float level = 0, setpoint = 0, volt = 0;

// ปิด Do ทั้งแปดช่องก่อนเริ่มงาน ขาที่ลอยทำให้หลอดบนแผงติดเองได้ (ดู Lab 1.5)
void allOutputsOff() {
  const int DO[] = {23, 19, 18, 5, 17, 16, 4, 0};
  for (int pin : DO) { pinMode(pin, OUTPUT); digitalWrite(pin, LOW); }
}

// เขียนทับทีละบรรทัดเต็มยี่สิบช่อง ไม่ใช้ clear() เพราะจอจะกะพริบ (ดู Lab 1.5)
void lcdLine(int row, const char* fmt, ...) {
  char buf[21];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);
  lcd.setCursor(0, row);
  lcd.print(buf);
  for (int i = strlen(buf); i < 20; i++) lcd.print(' ');
}

void buildTopics() {
  snprintf(topicTelemetry,   sizeof(topicTelemetry),   "iot/%s/%s/telemetry",    SITE, DEVICE_ID);
  snprintf(topicStatus,      sizeof(topicStatus),      "iot/%s/%s/status",       SITE, DEVICE_ID);
  snprintf(topicCmdOut,      sizeof(topicCmdOut),      "iot/%s/%s/cmd/out",      SITE, DEVICE_ID);
  snprintf(topicCmdInterval, sizeof(topicCmdInterval), "iot/%s/%s/cmd/interval", SITE, DEVICE_ID);
}

void applyOutput(bool on) {
  outState = on;
  digitalWrite(PIN_OUT, on ? HIGH : LOW);     // LED บนแผงติดทันที เห็นผลด้วยตา
  Serial.printf("Do23 -> %s\n", on ? "ON" : "OFF");
}

// ---------- รับข้อความที่บอกรับไว้ ----------
void onMessage(char* topic, byte* payload, unsigned int len) {
  String msg;
  msg.reserve(len);
  // เนื้อความไม่ได้ปิดท้ายด้วยอักขระศูนย์ ต้องคัดลอกตามความยาวที่ระบุเท่านั้น
  for (unsigned int i = 0; i < len; i++) msg += (char)payload[i];

  Serial.printf("รับ [%s] %s\n", topic, msg.c_str());

  if (strcmp(topic, topicCmdOut) == 0) {
    msg.toLowerCase();
    if (msg == "1" || msg == "on" || msg == "true")        applyOutput(true);
    else if (msg == "0" || msg == "off" || msg == "false") applyOutput(false);
    else {
      StaticJsonDocument<128> doc;
      if (deserializeJson(doc, msg) == DeserializationError::Ok && doc["state"].is<bool>()) {
        applyOutput(doc["state"].as<bool>());
      }
    }
    lastPublish = 0;              // ส่ง telemetry ทันทีเพื่อยืนยันสถานะกลับไป
  }
  else if (strcmp(topic, topicCmdInterval) == 0) {
    long v = msg.toInt();
    if (v >= 1 && v <= 3600) {
      publishInterval = (unsigned long)v * 1000UL;
      Serial.printf("interval -> %ld s\n", v);
    }
  }
}

void wifiConnect() {
  if (WiFi.status() == WL_CONNECTED) return;
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("WiFi ");
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
    Serial.print(".");
    delay(400);
  }
  Serial.println(WiFi.status() == WL_CONNECTED
                 ? WiFi.localIP().toString() : String(" ล้มเหลว"));
}

// คืนค่า true เมื่อเชื่อม broker สำเร็จ เขียนแยกไว้เพื่อไม่ให้ loop บล็อก
bool mqttConnect() {
  Serial.print("MQTT connecting ... ");
  // พินัยกรรมสุดท้าย ถ้าบอร์ดหลุดไปเฉยๆ broker จะประกาศ offline แทนให้เอง
  bool ok = mqtt.connect(DEVICE_ID, MQTT_USER, MQTT_PASS,
                         topicStatus, 1, true, "offline");
  if (!ok) {
    Serial.printf("ล้มเหลว rc=%d\n", mqtt.state());
    return false;
  }
  Serial.println("สำเร็จ");
  mqtt.publish(topicStatus, "online", true);  // retain ให้ client ที่มาทีหลังเห็นทันที
  mqtt.subscribe(topicCmdOut, 1);
  mqtt.subscribe(topicCmdInterval, 1);
  return true;
}

void readInputs() {
  int rawL = 0, rawS = 0;
  for (int i = 0; i < 8; i++) {            // เฉลี่ยแปดครั้งเพื่อลดสัญญาณรบกวน
    rawL += analogRead(PIN_LEVEL);
    rawS += analogRead(PIN_SETPT);
    delayMicroseconds(150);
  }
  rawL /= 8; rawS /= 8;

  volt     = rawL * 3.3f / 4095.0f;
  level    = rawL * 100.0f / 4095.0f;
  setpoint = rawS * 100.0f / 4095.0f;
}

void publishTelemetry() {
  StaticJsonDocument<224> doc;
  doc["id"]       = DEVICE_ID;
  doc["level"]    = round(level * 10) / 10.0;      // ร้อยละ จาก P1
  doc["setpoint"] = round(setpoint * 10) / 10.0;   // ร้อยละ จาก P2
  doc["volt"]     = round(volt * 1000) / 1000.0;   // โวลต์ ใช้เทียบกับมิเตอร์บนแผง
  doc["out"]      = outState ? 1 : 0;
  doc["rssi"]     = WiFi.RSSI();
  doc["uptime"]   = millis() / 1000;

  char buf[224];
  size_t n = serializeJson(doc, buf);
  // ระบุชนิด uint8_t* ให้ชัด มิฉะนั้นตัวแปลภาษาเลือกแบบที่อาร์กิวเมนต์ที่สามคือ retain
  // แล้วค่าเก่าจะค้างที่ broker คนที่เข้ามาทีหลังจะเข้าใจผิดว่าบอร์ดยังส่งอยู่
  mqtt.publish(topicTelemetry, (const uint8_t*)buf, n);
  Serial.printf("ส่ง [%s] %s\n", topicTelemetry, buf);
}

void updateScreen() {
  lcdLine(0, "%-10s %s", DEVICE_ID, mqtt.connected() ? "MQTT" : "----");
  lcdLine(1, "LEVEL %3.0f%%  SET %3.0f%%", level, setpoint);
  lcdLine(2, "OUT %s", outState ? "ON" : "OFF");
  lcdLine(3, "RSSI %d  up %lus", WiFi.RSSI(), millis() / 1000);
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\nLab 2.4 / 2.5 - ESP32 MQTT");

  allOutputsOff();
  pinMode(PIN_OUT, OUTPUT);
  pinMode(PIN_ALARM, OUTPUT);
  pinMode(PIN_SW_MAN, INPUT);        // สวิตช์บนแผงเป็น active HIGH ห้ามใช้ INPUT_PULLUP
  applyOutput(false);
  digitalWrite(PIN_ALARM, LOW);

  analogReadResolution(12);
  analogSetPinAttenuation(PIN_LEVEL, ADC_11db);
  analogSetPinAttenuation(PIN_SETPT, ADC_11db);

  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();

  buildTopics();
  Serial.printf("telemetry topic: %s\n", topicTelemetry);

  wifiConnect();
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(onMessage);
  mqtt.setKeepAlive(30);
  mqtt.setBufferSize(384);
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    // สั่งต่อใหม่ทุก 15 วินาทีโดยไม่รอผล สวิตช์และจอด้านล่างจึงยังทำงานได้
    static unsigned long lastWifiTry = 0;
    if (millis() - lastWifiTry >= 15000) {
      lastWifiTry = millis();
      Serial.println("WiFi หลุด กำลังต่อใหม่");
      WiFi.disconnect();
      WiFi.begin(WIFI_SSID, WIFI_PASS);
    }
  } else if (!mqtt.connected()) {
    // ลองใหม่ทุกห้าวินาที ไม่วนรัวจนบอร์ดค้าง
    if (millis() - lastReconnectAttempt > 5000) {
      lastReconnectAttempt = millis();
      mqttConnect();
    }
  } else {
    mqtt.loop();                     // ต้องเรียกบ่อย ไม่งั้นข้อความขาเข้าไม่ถูกประมวลผล
    if (millis() - lastPublish >= publishInterval) {
      lastPublish = millis();
      readInputs();
      publishTelemetry();
    }
  }

  // สั่งด้วยมือที่หน้างานได้เสมอ แม้เครือข่ายจะล่ม
  static unsigned long lastManual = 0;
  if (digitalRead(PIN_SW_MAN) == HIGH && millis() - lastManual > 300) {
    lastManual = millis();
    applyOutput(!outState);
    lastPublish = 0;
  }

  if (millis() - lastScreen >= 500) {     // จอ LCD วาดครบสี่บรรทัดใช้เวลาหลายสิบมิลลิวินาที
    lastScreen = millis();
    readInputs();
    updateScreen();
  }
}

// แบบฝึกท้าย lab
// คำสั่งด้านล่างพิมพ์บนโน้ตบุ๊กของตัวเอง (ติดตั้ง mosquitto-clients ไว้แล้วตามเอกสารเตรียมตัว)
// 1) สั่งเอาต์พุตจากโน้ตบุ๊ก
//    mosquitto_pub -h <ไอพี Raspberry Pi> -u esp32-07 -P <รหัส> -t "iot/lab1/esp32-07/cmd/out" -m "1"
// 2) ดูข้อมูลของทั้งห้อง
//    mosquitto_sub -h <ไอพี Raspberry Pi> -u esp32-07 -P <รหัส> -t "iot/lab1/+/telemetry" -v
// 3) เปลี่ยนรอบส่งเป็นทุก 2 วินาที
//    mosquitto_pub -h <ไอพี Raspberry Pi> -u esp32-07 -P <รหัส> -t "iot/lab1/esp32-07/cmd/interval" -m "2"
// 4) ถอดปลั๊กบอร์ดแล้วดู topic status ว่ากลายเป็น offline ภายในกี่วินาที
//    สัมพันธ์กับค่า keepAlive ที่ตั้งไว้อย่างไร
// 5) หมุน P1 เทียบกับมิเตอร์บนแผง แล้วดูว่าค่า volt ใน JSON ตรงกับมิเตอร์หรือไม่

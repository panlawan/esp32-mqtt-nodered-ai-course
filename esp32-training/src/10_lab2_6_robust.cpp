// Lab 2.6 - โครงร่างโปรแกรมที่ทนทาน (45 นาที)
// ต่อยอดจาก Lab 2.5 เพิ่มสามอย่างที่ระบบใช้งานจริงขาดไม่ได้
//   1. exponential backoff  ไม่ถล่ม broker เวลามันล่ม
//   2. บัฟเฟอร์ข้อมูลตอนออฟไลน์ ไม่ให้ข้อมูลหายระหว่างเน็ตหลุด
//   3. watchdog  ถ้าโปรแกรมค้างเกินเวลา ให้รีสตาร์ตตัวเอง
//
// การเตรียมแผง  จัมเปอร์ JGPIO36 ต่อชิดฝั่ง P เพื่อให้ P1 เข้า GPIO36
//
// โค้ดนี้ตัดส่วนแสดงผลและสั่งงานออก ให้เหลือแต่โครง เพื่อให้เห็นกลไกชัด
// ผู้เรียนนำไปประกบกับ Lab 2.5 เองในโครงงานวันที่ 3
//
// PlatformIO: environment ชื่อ lab2_6
//   คอมไพล์และอัปโหลด   pio run -e lab2_6 -t upload
//   เปิดหน้าต่างอนุกรม   pio device monitor
//
// ไฟล์นี้เป็น .cpp ไม่ใช่ .ino จึงต้อง include Arduino.h เอง
// และต้องนิยามฟังก์ชันก่อนบรรทัดที่เรียกใช้เสมอ

#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <esp_task_wdt.h>

const char* WIFI_SSID = "YOUR_WIFI_SSID";       // ชื่อ Wi-Fi 2.4 GHz ของตัวเอง
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";   // รหัส Wi-Fi ของตัวเอง
const char* MQTT_HOST = "192.168.1.50";       // ไอพีของ Raspberry Pi ที่รัน Mosquitto (คู่มือ docs/ บทที่ 2)
const char* MQTT_USER = "esp32-07";           // ตรงกับ DEVICE_ID
const char* MQTT_PASS = "รหัสของ esp32-07 จากไฟล์ .env บน Raspberry Pi";
const char* DEVICE_ID = "esp32-07";

const int PIN_LEVEL     = 36;   // P1 กลุ่ม ADC1 จึงอ่านได้แม้เปิด WiFi
const int WDT_TIMEOUT_S = 30;

WiFiClient   net;
PubSubClient mqtt(net);

// ---------- 1. backoff ----------
// ล้มครั้งแรกรอ 1 วินาที ครั้งถัดไป 2 4 8 16 แล้วหยุดที่ 60 วินาที
unsigned long retryDelay = 1000;
const unsigned long RETRY_MIN = 1000;
const unsigned long RETRY_MAX = 60000;
unsigned long lastAttempt = 0;

void retrySucceeded() { retryDelay = RETRY_MIN; }
void retryFailed()    { retryDelay = min(retryDelay * 2, RETRY_MAX); }

// ---------- 2. บัฟเฟอร์วงกลม ----------
// เก็บได้ 20 ระเบียน ถ้าเต็มจะทับตัวเก่าสุด
// ตัดสินใจแบบนี้เพราะข้อมูลใหม่มีค่ากว่าข้อมูลเก่าในงานเฝ้าระวัง
// ถ้าเป็นงานที่ห้ามข้อมูลหายเลย ต้องเขียนลง flash หรือ SD แทน
#define BUF_SIZE 20
struct Record { unsigned long ts; float value; };
Record  buf[BUF_SIZE];
int     bufHead = 0;
int     bufCount = 0;

void bufPush(float v) {
  buf[bufHead] = { millis() / 1000, v };
  bufHead = (bufHead + 1) % BUF_SIZE;
  if (bufCount < BUF_SIZE) bufCount++;
  Serial.printf("เก็บเข้าบัฟเฟอร์ (%d/%d)\n", bufCount, BUF_SIZE);
}

void bufFlush() {
  if (bufCount == 0) return;
  Serial.printf("ส่งข้อมูลค้าง %d ระเบียน\n", bufCount);

  int idx = (bufHead - bufCount + BUF_SIZE) % BUF_SIZE;
  char topic[64], payload[96];
  snprintf(topic, sizeof(topic), "iot/lab1/%s/telemetry", DEVICE_ID);

  while (bufCount > 0) {
    snprintf(payload, sizeof(payload),
             "{\"id\":\"%s\",\"level\":%.1f,\"age\":%lu,\"buffered\":1}",
             DEVICE_ID, buf[idx].value, millis() / 1000 - buf[idx].ts);
    if (!mqtt.publish(topic, payload)) break;   // ส่งไม่ผ่าน หยุดไว้ก่อน ค่อยส่งรอบหน้า
    idx = (idx + 1) % BUF_SIZE;
    bufCount--;
    mqtt.loop();
  }
}

bool connectAll() {
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    unsigned long t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 10000) {
      esp_task_wdt_reset();
      delay(200);
    }
    if (WiFi.status() != WL_CONNECTED) return false;
  }
  char willTopic[64];
  snprintf(willTopic, sizeof(willTopic), "iot/lab1/%s/status", DEVICE_ID);
  if (!mqtt.connect(DEVICE_ID, MQTT_USER, MQTT_PASS, willTopic, 1, true, "offline")) return false;
  mqtt.publish(willTopic, "online", true);
  return true;
}

// ปิด Do ทั้งแปดช่องของแผงก่อนเริ่มงาน
// ขาที่ไม่ได้กำหนดจะลอย หลอดบนแผงจึงติดเองได้ ส่วน Do0 กับ Do5 มีตัวต้านทานดึงขึ้นตอนบูต จะติดค้าง
void allOutputsOff() {
  const int DO[] = {23, 19, 18, 5, 17, 16, 4, 0};
  for (int pin : DO) { pinMode(pin, OUTPUT); digitalWrite(pin, LOW); }
}

void setup() {
  Serial.begin(115200);
  allOutputsOff();
  delay(300);
  Serial.println("\nLab 2.6 - โครงร่างที่ทนทาน");

  // ---------- 3. watchdog ----------
  // ถ้า loop() ไม่เรียก esp_task_wdt_reset() ภายใน 30 วินาที บอร์ดจะรีสตาร์ตเอง
  esp_task_wdt_init(WDT_TIMEOUT_S, true);
  esp_task_wdt_add(NULL);

  analogReadResolution(12);
  analogSetPinAttenuation(PIN_LEVEL, ADC_11db);

  WiFi.mode(WIFI_STA);
  mqtt.setServer(MQTT_HOST, 1883);
  mqtt.setKeepAlive(30);
}

void loop() {
  esp_task_wdt_reset();          // บอก watchdog ว่าโปรแกรมยังไม่ค้าง

  static unsigned long lastSample = 0;

  if (!mqtt.connected()) {
    if (millis() - lastAttempt >= retryDelay) {
      lastAttempt = millis();
      Serial.printf("ลองเชื่อมต่อ (หน่วงถัดไป %lu ms)\n", retryDelay);
      if (connectAll()) { retrySucceeded(); bufFlush(); }
      else              { retryFailed(); }
    }
  } else {
    mqtt.loop();
  }

  // เก็บค่าทุก 10 วินาทีไม่ว่าจะออนไลน์หรือไม่
  if (millis() - lastSample >= 10000) {
    lastSample = millis();
    float level = analogRead(PIN_LEVEL) * 100.0f / 4095.0f;   // ร้อยละ จาก P1

    if (mqtt.connected()) {
      char topic[64], payload[96];
      snprintf(topic, sizeof(topic), "iot/lab1/%s/telemetry", DEVICE_ID);
      snprintf(payload, sizeof(payload), "{\"id\":\"%s\",\"level\":%.1f,\"buffered\":0}",
               DEVICE_ID, level);
      mqtt.publish(topic, payload);
      Serial.printf("ส่ง %.1f\n", level);
    } else {
      bufPush(level);                         // ออฟไลน์ ให้เก็บไว้ก่อน
    }
  }
}

// การทดลองที่ต้องทำให้ครบ
// 1) broker อยู่บนเซิร์ฟเวอร์ ผู้เรียนปิดเองไม่ได้ จึงจำลองด้วยการแก้ MQTT_HOST เป็นชื่อที่ไม่มีอยู่จริง
//    หรือให้วิทยากรหยุด broker ชั่วคราว 2 นาที แล้วดูว่าหน่วงเวลาเพิ่มเป็นเท่าตัวจริงไหม
// 2) ปล่อยไว้ 2 นาที แล้วเปิดกลับ ดูว่าข้อมูลค้างถูกส่งตามขึ้นไปครบไหม
// 3) ใส่ while(1){} ไว้ใน loop เพื่อจำลองโปรแกรมค้าง จับเวลาว่าบอร์ดรีสตาร์ตในกี่วินาที
// 4) หมุน P1 ไปมาระหว่างที่ออฟไลน์ แล้วดูว่าค่าที่ส่งตามขึ้นไปสะท้อนการหมุนจริงหรือไม่

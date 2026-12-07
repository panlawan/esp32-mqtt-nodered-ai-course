// โจทย์ตั้งฉบับ ESP32 เปล่า  ใช้เมื่อไม่มีแผงชุดทดลอง IOXESP32+
//
// ทำไมต้องมีไฟล์นี้
//   ผู้อ่านคู่มือส่วนใหญ่มีแค่บอร์ด ESP32 DevKit ราคาถูก ไม่มีโพเทนชิโอมิเตอร์ จอ LCD หรือรีเลย์
//   ไฟล์นี้จึงพูด "ภาษาเดียวกับ" 12_final_tank.cpp ทุกอย่าง (topic  JSON  คำสั่ง  รั้วความปลอดภัย)
//   ทำให้ Node-RED InfluxDB Grafana บน Raspberry Pi ใช้ได้ทันทีโดยไม่ต้องแก้ flow เลย
//
// อะไรจริง อะไรจำลอง
//   จริง    Wi-Fi  MQTT พร้อมรหัสผ่าน  LWT online offline  รับคำสั่ง  หลอด LED บนบอร์ด (ขา 2) แทนปั๊ม
//           อุณหภูมิในชิป  ความแรงสัญญาณ Wi-Fi  ค่า ADC ขา 34
//   จำลอง   ระดับน้ำในบ่อ  น้ำไหลเข้าเองทุกวินาที ปั๊มเปิดแล้วระดับลด  เหมือน sim-esp32 ใน pi-stack
//           ถ้าต่อโพเทนชิโอมิเตอร์ที่ขา 34 (ขากลาง) 3V3 และ GND แล้วตั้ง USE_POT เป็น 1 จะใช้ค่าจริงแทน
//
// การตั้งค่า  ไม่ใส่รหัสในไฟล์นี้  เพราะไฟล์นี้อยู่ใน git
//   คัดลอก src/secrets.example.h เป็น src/secrets.h แล้วแก้ค่าในนั้น  (.gitignore กันไม่ให้ secrets.h ขึ้น git)
//
// PlatformIO: environment ชื่อ bare
//   คอมไพล์และอัปโหลด   pio run -e bare -t upload -t monitor
//
// เช็กพอยต์
//   หน้าต่างอนุกรมพิมพ์ "MQTT ต่อแล้ว" แล้วพิมพ์ JSON ทุก 5 วินาที
//   บน Pi   docker exec mosquitto mosquitto_sub -u nodered -P <รหัส> -t 'iot/#' -v   เห็นข้อความของบอร์ด
//   กดปุ่มปั๊มบนแผงควบคุม Node-RED หรือ Grafana  หลอด LED บนบอร์ดติดดับตาม

#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

#if __has_include("secrets.h")
#include "secrets.h"
#else
#error "ยังไม่มี src/secrets.h  คัดลอกจาก src/secrets.example.h แล้วแก้ค่า"
#endif

#ifndef USE_POT
#define USE_POT 0        // 0 = จำลองระดับน้ำ   1 = อ่านโพเทนชิโอมิเตอร์ที่ขา 34
#endif

const int PIN_PUMP  = 2;     // หลอด LED บนบอร์ด DevKit ส่วนใหญ่อยู่ขา 2  ใช้แทนปั๊มเพื่อให้เห็นผลคำสั่งด้วยตา
const int PIN_LEVEL = 34;    // ขา 34 เป็น ADC1 ใช้พร้อม Wi-Fi ได้ (ADC2 ใช้ไม่ได้ขณะเปิด Wi-Fi  Lab 1.4)

WiFiClient net;
PubSubClient mqtt(net);

char tTelemetry[64], tStatus[64], tCmdBase[64], tCmdSub[64];

float level = 40;            // ร้อยละ
int   setpoint = 60;
bool  pump = false, alarmOn = false;
String mode = "net", by = "boot";
unsigned long interval = 5000, lastPub = 0, lastPhys = 0, lastNet = 0, lastSwitch = 0, lastTry = 0;

// รั้วความปลอดภัยชุดเดียวกับบอร์ดจริง ทุกผู้สั่ง (Node-RED  Grafana  AI  โหมด LOCAL) ต้องผ่านฟังก์ชันนี้
// เหตุที่รั้วอยู่ในบอร์ด ไม่ใช่ใน Node-RED  เพราะถ้าเน็ตหลุดหรือ flow ผิด บอร์ดยังกันความเสียหายได้เอง
bool setPump(bool on, const char* who) {
  if (!on && level >= 90) { on = true; who = "fence-high"; }   // น้ำถึง 90 ต้องระบายเสมอ
  if (on && level < 5)    { on = false; who = "fence-dry"; }   // ต่ำกว่า 5 ห้ามเปิด ปั๊มจะเดินตัวเปล่า
  if (on != pump && strcmp(who, "ai") == 0 && millis() - lastSwitch < 10000) return pump;
  if (on != pump) {
    pump = on; by = who; lastSwitch = millis();
    digitalWrite(PIN_PUMP, pump ? HIGH : LOW);
    Serial.printf("ปั๊ม %s โดย %s\n", pump ? "ON" : "OFF", who);
  }
  return pump;
}

bool localMode() { return !mqtt.connected() && millis() - lastNet > 30000; }

void publishTelemetry() {
  StaticJsonDocument<320> d;
  d["id"] = DEVICE_ID;
  d["level"] = roundf(level * 10) / 10.0;
  d["setpoint"] = setpoint;
  d["volt"] = roundf(level / 100.0 * 3.3 * 1000) / 1000.0;
  d["out"] = pump ? 1 : 0;
  d["alarm"] = alarmOn ? 1 : 0;
  d["mode"] = localMode() ? "local" : mode.c_str();
  d["by"] = by;
  d["rssi"] = WiFi.RSSI();
  d["uptime"] = millis() / 1000;
  d["chip_temp"] = roundf(temperatureRead() * 10) / 10.0;   // ค่าจริงจากเซนเซอร์ในชิป ให้เห็นว่าข้อมูลมาจากบอร์ดจริง
  d["adc34"] = analogRead(PIN_LEVEL);
  char buf[320];
  size_t n = serializeJson(d, buf);
  mqtt.publish(tTelemetry, (const uint8_t*)buf, n);
  Serial.println(buf);
}

void onMessage(char* topic, byte* payload, unsigned int len) {
  String msg; for (unsigned int i = 0; i < len; i++) msg += (char)payload[i];
  msg.trim(); msg.toLowerCase();
  String cmd = String(topic).substring(strlen(tCmdBase));
  lastNet = millis();
  Serial.printf("รับคำสั่ง %s = %s\n", cmd.c_str(), msg.c_str());
  if (cmd == "out") {
    if (mode == "ai") { Serial.println("โหมด AI อยู่ ไม่รับ cmd/out"); return; }
    if (msg == "1" || msg == "on" || msg == "true")       setPump(true, "net");
    else if (msg == "0" || msg == "off" || msg == "false") setPump(false, "net");
    publishTelemetry();                                     // ตอบทันที แดชบอร์ดจะได้ไม่ต้องรอรอบถัดไป
  } else if (cmd == "interval") {
    long v = msg.toInt(); if (v >= 1 && v <= 3600) interval = v * 1000UL;
  } else if (cmd == "mode") {
    if (msg == "ai" || msg == "net") { mode = msg; publishTelemetry(); }
  }
}

void ensureMqtt() {
  if (mqtt.connected() || WiFi.status() != WL_CONNECTED) return;
  if (millis() - lastTry < 5000) return;                   // เว้น 5 วินาที ไม่ถล่ม broker ด้วยการต่อซ้ำถี่ๆ
  lastTry = millis();
  // LWT  ถ้าบอร์ดหายไปเฉยๆ broker จะประกาศ offline แทนให้  แดชบอร์ดจึงรู้ว่าบอร์ดหลุด
  if (mqtt.connect(DEVICE_ID, MQTT_USER, MQTT_PASS, tStatus, 1, true, "offline")) {
    Serial.println("MQTT ต่อแล้ว");
    mqtt.publish(tStatus, "online", true);
    mqtt.subscribe(tCmdSub, 1);
    lastNet = millis();
    publishTelemetry();
  } else {
    // rc=5 รหัสผิด  rc=-2 ต่อเครื่องไม่ได้  ดูตารางในคู่มือบทที่ 12
    Serial.printf("MQTT ต่อไม่ได้ rc=%d\n", mqtt.state());
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_PUMP, OUTPUT);
  digitalWrite(PIN_PUMP, LOW);
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_LEVEL, ADC_11db);            // ให้อ่านได้เต็มช่วง 0-3.3 V

  snprintf(tTelemetry, sizeof tTelemetry, "iot/%s/%s/telemetry", SITE, DEVICE_ID);
  snprintf(tStatus,    sizeof tStatus,    "iot/%s/%s/status",    SITE, DEVICE_ID);
  snprintf(tCmdBase,   sizeof tCmdBase,   "iot/%s/%s/cmd/",      SITE, DEVICE_ID);
  snprintf(tCmdSub,    sizeof tCmdSub,    "iot/%s/%s/cmd/#",     SITE, DEVICE_ID);

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);                             // ให้ Wi-Fi ต่อใหม่เองเมื่อเราเตอร์รีบูต
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.printf("ต่อ Wi-Fi %s", WIFI_SSID);
  for (int i = 0; i < 40 && WiFi.status() != WL_CONNECTED; i++) { delay(500); Serial.print("."); }
  Serial.printf("\nWi-Fi %s  ไอพี %s\n", WiFi.status() == WL_CONNECTED ? "ต่อแล้ว" : "ยังไม่ติด จะลองต่อเอง",
                WiFi.localIP().toString().c_str());

  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(onMessage);
  mqtt.setKeepAlive(15);
  mqtt.setBufferSize(512);
  lastNet = millis();
}

void loop() {
  ensureMqtt();
  mqtt.loop();
  // นับเวลาขาดการติดต่อจากครั้งสุดท้ายที่ยังต่อ broker อยู่ ไม่ใช่จากข้อความล่าสุด
  // เพราะโหมด net Node-RED ส่งคำสั่งเฉพาะตอนต้องเปลี่ยน อาจเงียบนานเกิน 30 วินาทีทั้งที่ยังต่ออยู่
  if (mqtt.connected()) lastNet = millis();

  if (millis() - lastPhys >= 1000) {                       // ฟิสิกส์ของบ่อทุกหนึ่งวินาที
    lastPhys = millis();
#if USE_POT
    level = analogRead(PIN_LEVEL) * 100.0 / 4095.0;
#else
    level += 0.6 + random(0, 40) / 100.0 - (pump ? 2.2 : 0);   // น้ำเข้า 0.6-1.0  ปั๊มสูบออก 2.2 ต่อวินาที
    level = constrain(level, 0, 100);
#endif
    if (level >= 90) alarmOn = true; else if (level < 85) alarmOn = false;
    if (level >= 90 || level < 5) setPump(pump, "fence");   // รั้วตรวจซ้ำแม้ไม่มีใครสั่ง
    if (localMode()) {                                       // ขาด broker เกิน 30 วินาที บอร์ดคุมเอง
      if (level >= setpoint + 3) setPump(true, "local");
      else if (level <= setpoint - 3) setPump(false, "local");
    }
  }

  if (mqtt.connected() && millis() - lastPub >= interval) { lastPub = millis(); publishTelemetry(); }
}

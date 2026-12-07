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
//   (บทที่ 9) กดปุ่ม "ขอคำแนะนำจาก AI" หน้าต่างอนุกรมพิมพ์ "AI (xxx ms): ..."
//   เปิดสวิตช์ "ให้ AI ตัดสินใจ" บอร์ดถามทุก 30 วินาที และพิมพ์ "AI ตัดสิน ON  ทำจริง ON"

#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

#if __has_include("secrets.h")
#include "secrets.h"
#else
#error "ยังไม่มี src/secrets.h  คัดลอกจาก src/secrets.example.h แล้วแก้ค่า"
#endif

// secrets.h รุ่นก่อนยังไม่มีสองค่านี้ ใส่ค่าตั้งต้นไว้ให้คอมไพล์ผ่าน (AI จะต่อไม่ติดจนกว่าจะแก้ไอพี)
#ifndef AI_URL
#define AI_URL   "http://192.168.1.50:11434/api/chat"   // Ollama บนโน้ตบุ๊กหรือ Pi  ดูบทที่ 9
#endif
#ifndef AI_MODEL
#define AI_MODEL "qwen3:1.7b"
#endif

#ifndef USE_POT
#define USE_POT 0        // 0 = จำลองระดับน้ำ   1 = อ่านโพเทนชิโอมิเตอร์ที่ขา 34
#endif

const int PIN_PUMP  = 2;     // หลอด LED บนบอร์ด DevKit ส่วนใหญ่อยู่ขา 2  ใช้แทนปั๊มเพื่อให้เห็นผลคำสั่งด้วยตา
const int PIN_LEVEL = 34;    // ขา 34 เป็น ADC1 ใช้พร้อม Wi-Fi ได้ (ADC2 ใช้ไม่ได้ขณะเปิด Wi-Fi  Lab 1.4)

WiFiClient net;
PubSubClient mqtt(net);
WiFiClient       aiPlain;    // แยกจากของ MQTT เพราะถาม AI ใน task เบื้องหลังพร้อมกับที่ MQTT ยังทำงาน
WiFiClientSecure aiTls;      // ใช้เมื่อ AI_URL ขึ้นต้นด้วย https://

char tTelemetry[64], tStatus[64], tCmdBase[64], tCmdSub[64], tAI[64];

float level = 40;            // ร้อยละ
int   setpoint = 60;
bool  pump = false, alarmOn = false;
String mode = "net", by = "boot";
unsigned long interval = 5000, lastPub = 0, lastPhys = 0, lastNet = 0, lastSwitch = 0, lastTry = 0;

// ---------- AI ----------
// ถาม AI ใน task แยก เพราะ http.POST() หยุดรอได้หลายวินาที ถ้าถามในลูปหลัก MQTT จะขาดและรั้วจะหยุดตรวจ
const unsigned long AI_PERIOD = 30000;   // โหมด ai ถามทุก 30 วินาที ไม่ถล่มเครื่องที่รันโมเดล
const unsigned long AI_STALE  = 90000;   // ไม่ได้คำตัดสินที่ใช้ได้นานเท่านี้ บอร์ดกลับไปคุมด้วยแถบไร้การตอบสนอง
enum { AI_IDLE, AI_BUSY, AI_DONE };
volatile int aiState = AI_IDLE;
bool   aiOk = false, askForDecision = false, askPump = false;
float  askLevel = 0;                     // จำค่าตอนถาม ส่งคู่กับคำตอบ ไม่ใช่ค่าตอนได้คำตอบ
String aiReply, aiDecision, aiText = "-";
unsigned long lastAsk = 0, lastAiDecision = 0;

// รั้วความปลอดภัยชุดเดียวกับบอร์ดจริง ทุกผู้สั่ง (Node-RED  Grafana  AI  โหมด LOCAL) ต้องผ่านฟังก์ชันนี้
// เหตุที่รั้วอยู่ในบอร์ด ไม่ใช่ใน Node-RED  เพราะถ้าเน็ตหลุดหรือ flow ผิด บอร์ดยังกันความเสียหายได้เอง
bool setPump(bool on, const char* who) {
  if (!on && level >= 90) { on = true; who = "fence-high"; }   // น้ำถึง 90 ต้องระบายเสมอ
  if (on && level < 5)    { on = false; who = "fence-dry"; }   // ต่ำกว่า 5 ห้ามเปิด ปั๊มจะเดินตัวเปล่า
  // ปั๊มจริงห้ามสลับถี่กว่า 10 วินาที ไม่ว่าใครสั่ง (แบบเดียวกับ MIN_SWITCH_MS ใน 12_final_tank.cpp)
  // ยกเว้นรั้วสองตัวบน ซึ่งต้องทำงานทันทีเสมอ  ถ้าไม่มีข้อนี้ แถบไร้การตอบสนองจะสลับทุกไม่กี่วินาทีจนมอเตอร์ร้อน
  bool fence = strncmp(who, "fence", 5) == 0;
  if (on != pump && !fence && millis() - lastSwitch < 10000) return pump;
  if (on != pump) {
    pump = on; by = who; lastSwitch = millis();
    digitalWrite(PIN_PUMP, pump ? HIGH : LOW);
    Serial.printf("ปั๊ม %s โดย %s\n", pump ? "ON" : "OFF", who);
  }
  return pump;
}

bool localMode() { return !mqtt.connected() && millis() - lastNet > 30000; }

// แถบไร้การตอบสนอง +-3 รอบค่าตั้ง ใช้ทั้งโหมด LOCAL และตอนที่ AI ใช้การไม่ได้
void hysteresis(const char* who) {
  if (level >= setpoint + 3) setPump(true, who);
  else if (level <= setpoint - 3) setPump(false, who);
}

// ส่งคำตอบของ AI ขึ้น topic ai ให้ Node-RED แสดง  รูปแบบเดียวกับ 12_final_tank.cpp
void publishAI(const char* decision, const char* applied) {
  if (!mqtt.connected()) return;
  StaticJsonDocument<448> d;
  d["id"] = DEVICE_ID;
  d["level"] = roundf(askLevel * 10) / 10.0;
  d["setpoint"] = setpoint;
  d["out"] = askPump ? 1 : 0;
  d["advice"] = aiText;
  if (decision) { d["decision"] = decision; d["applied"] = applied; }
  char buf[448];
  size_t n = serializeJson(d, buf);
  mqtt.publish(tAI, (const uint8_t*)buf, n);
}

// สร้างคำถามแบบเดียวกับบอร์ดชุดทดลอง ให้โค้ดบอกข้อเท็จจริง ABOVE/BELOW เอง และเขียนกฎลงในคำถาม
// ทดสอบแล้วโมเดลเล็กตัดสินถูกบ่อยขึ้นชัดเจน (บทที่ 9 หัวข้อ 9.6)
bool askAI() {
  aiDecision = "";
  char facts[200];
  snprintf(facts, sizeof facts,
           "Sump pit level %.0f%%, target %d%% (level is %.0f%% %s target), drain pump is %s, high alarm %s. ",
           askLevel, setpoint, fabs(askLevel - setpoint), askLevel >= setpoint ? "ABOVE" : "BELOW",
           askPump ? "ON" : "OFF", alarmOn ? "ACTIVE" : "off");
  String prompt = facts;
  StaticJsonDocument<1024> req;
  req["model"] = AI_MODEL;
  req["stream"] = false;
  req["think"] = false;                          // ไม่เอากระบวนการคิดของ qwen3 คำตอบจะสั้นพอให้ ESP32 รับไหว
  req["options"]["num_predict"] = 80;
  req["options"]["temperature"] = 0;             // ข้อมูลเดิมได้คำตอบเดิม
  if (askForDecision) {
    req["format"] = "json";                      // บังคับ JSON บอร์ดอ่านช่อง pump ได้แน่นอน
    prompt += "Rule: the drain pump removes water. If level is ABOVE target the pump should be ON, "
              "if BELOW target it should be OFF. Reply JSON {\"pump\":\"ON\" or \"OFF\",\"reason\":\"max 8 words\"}";
  } else {
    prompt += "In ONE short English sentence under 15 words, advise the operator.";
  }
  JsonArray msgs = req.createNestedArray("messages");
  JsonObject sys = msgs.createNestedObject();
  sys["role"] = "system";
  sys["content"] = askForDecision ? "You control a sump pit drain pump. Reply with JSON only."
                                  : "You are a concise water utility assistant. Reply in English only.";
  JsonObject usr = msgs.createNestedObject();
  usr["role"] = "user";
  usr["content"] = prompt;
  String body; serializeJson(req, body);

  HTTPClient http;
  // http:// ใช้ client ธรรมดา (Ollama ในวง LAN)  https:// ใช้ TLS  ถ้าใช้ TLS กับ http:// จะจับมือไม่สำเร็จทุกครั้ง
  bool tls = strncmp(AI_URL, "https://", 8) == 0;
  if (tls) aiTls.setInsecure();                  // ทดลองเท่านั้น งานจริงต้อง setCACert
  if (!(tls ? http.begin(aiTls, AI_URL) : http.begin(aiPlain, AI_URL))) { aiReply = "http begin failed"; return false; }
  http.setTimeout(40000);
  http.addHeader("Content-Type", "application/json");
  int code = http.POST(body);
  if (code != 200) {
    aiReply = code > 0 ? "http " + String(code) : "conn fail " + String(code);   // conn fail = ไอพีหรือพอร์ตผิด หรือ Ollama ฟังแค่ในเครื่อง
    http.end();
    return false;
  }
  StaticJsonDocument<1536> res;
  DeserializationError e = deserializeJson(res, http.getStream());
  http.end();
  if (e) { aiReply = String("json err ") + e.c_str(); return false; }
  String content = res["message"]["content"] | "";
  content.trim();
  if (!content.length()) { aiReply = "empty answer"; return false; }
  if (!askForDecision) { aiReply = content; return true; }
  // คำตอบของ AI เป็นข้อมูลที่ต้องตรวจก่อนใช้เสมอ ไม่ใช่คำสั่งที่ทำตามได้ทันที
  StaticJsonDocument<256> d;
  if (deserializeJson(d, content)) { aiReply = "bad json: " + content; return false; }
  String p = d["pump"] | ""; p.toUpperCase();
  if (p != "ON" && p != "OFF") { aiReply = "bad decision: " + content; return false; }
  aiDecision = p;
  aiReply = String("AI ") + p + ": " + (const char*)(d["reason"] | "");
  return true;
}

void aiTask(void*) {
  aiOk = askAI();
  aiState = AI_DONE;                             // บรรทัดสุดท้ายเสมอ ลูปหลักอ่านผลได้หลังจากนี้
  vTaskDelete(NULL);
}

void startAsk(bool forDecision, const char* from) {
  if (aiState != AI_IDLE || millis() - lastAsk < 5000) return;    // ห้ามถามรัว เครื่องที่รันโมเดลมีเครื่องเดียว
  if (WiFi.status() != WL_CONNECTED) return;
  lastAsk = millis();
  askLevel = level; askPump = pump; askForDecision = forDecision;
  aiState = AI_BUSY;
  Serial.printf("ถาม AI (%s) %s\n", from, forDecision ? "ให้ตัดสินใจ" : "ขอคำแนะนำ");
  // กองซ้อน 12 กิโลไบต์ เพราะ JSON และ TLS ใช้หน่วยความจำมาก
  if (xTaskCreatePinnedToCore(aiTask, "ai", 12288, NULL, 1, NULL, 0) != pdPASS) { aiText = "no memory"; aiState = AI_IDLE; }
}

// รับผลจาก AI แล้วผ่านรั้วก่อนทำตาม  ถ้าคำตัดสินกับสิ่งที่ทำจริงต่างกัน แปลว่ารั้วปฏิเสธ AI
void handleAiResult() {
  aiText = aiReply;
  Serial.printf("AI (%lu ms): %s\n", millis() - lastAsk, aiText.c_str());
  aiState = AI_IDLE;
  if (!aiOk) return;
  if (!askForDecision || mode != "ai") { publishAI(nullptr, nullptr); return; }
  lastAiDecision = millis();
  bool want = aiDecision == "ON";
  bool got = setPump(want, "ai");
  const char* applied = got == want ? (want ? "ON" : "OFF")
                      : (level >= 90 ? "BLOCKED-high" : (level < 5 ? "BLOCKED-dry" : "WAIT-10s"));
  Serial.printf("AI ตัดสิน %s  ทำจริง %s\n", aiDecision.c_str(), applied);
  publishAI(aiDecision.c_str(), applied);
}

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
    bool before = pump;
    if (msg == "1" || msg == "on" || msg == "true")       setPump(true, "net");
    else if (msg == "0" || msg == "off" || msg == "false") setPump(false, "net");
    // รายงานทันทีเฉพาะเมื่อปั๊มเปลี่ยนจริง ถ้ารายงานทั้งที่ปฏิเสธคำสั่ง (สลับถี่เกิน 10 วินาที)
    // Node-RED จะเห็นค่าเดิมแล้วส่งคำสั่งซ้ำทันที กลายเป็นวงวนหลายสิบครั้งต่อวินาที (พบจากการทดสอบจริง)
    if (pump != before) publishTelemetry();
    else Serial.println("ไม่เปลี่ยนปั๊ม (สลับถี่เกิน 10 วินาที หรือรั้วกันไว้)");
  } else if (cmd == "interval") {
    long v = msg.toInt(); if (v >= 1 && v <= 3600) interval = v * 1000UL;
  } else if (cmd == "mode") {
    if ((msg == "ai" || msg == "net") && msg != mode) {
      mode = msg;
      lastAiDecision = millis();         // ให้เวลา AI ตอบครั้งแรกก่อนจะถือว่าใช้การไม่ได้
      lastAsk = 0;                       // เข้าโหมด ai แล้วถามทันที ไม่ต้องรอ 30 วินาที
      publishTelemetry();
    }
  } else if (cmd == "ask") {
    startAsk(mode == "ai", "dashboard");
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
  snprintf(tAI,        sizeof tAI,        "iot/%s/%s/ai",        SITE, DEVICE_ID);

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);                             // ให้ Wi-Fi ต่อใหม่เองเมื่อเราเตอร์รีบูต
  // ถ้า WIFI_SSID ว่าง ใช้ชื่อและรหัสที่บอร์ดจำไว้จากครั้งก่อน (ESP32 เก็บไว้ในหน่วยความจำ NVS
  // และการอัปโหลดโปรแกรมใหม่ไม่ลบ) จึงไม่ต้องพิมพ์รหัส Wi-Fi ซ้ำทุกครั้งที่แก้โค้ด
  if (strlen(WIFI_SSID)) WiFi.begin(WIFI_SSID, WIFI_PASS); else WiFi.begin();
  Serial.printf("ต่อ Wi-Fi %s", strlen(WIFI_SSID) ? WIFI_SSID : "(ค่าที่บอร์ดจำไว้)");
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
    if (localMode()) hysteresis("local");                    // ขาด broker เกิน 30 วินาที บอร์ดคุมเอง
    else if (mode == "ai" && millis() - lastAiDecision > AI_STALE) hysteresis("ai-fallback");   // AI ล่ม ระบบต้องเดินต่อ
  }

  if (mode == "ai" && !localMode() && millis() - lastAsk >= AI_PERIOD) startAsk(true, "timer");
  if (aiState == AI_DONE) handleAiResult();

  if (mqtt.connected() && millis() - lastPub >= interval) { lastPub = millis(); publishTelemetry(); }
}

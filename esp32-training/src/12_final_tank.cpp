// โจทย์ตั้งของหลักสูตร - ระบบควบคุมระดับน้ำในบ่อพักพร้อมปั๊มระบาย (ฉบับสมบูรณ์)
//
// ไฟล์นี้คือผลรวมของทุกปฏิบัติการในสามวัน ใช้เป็น
//   1) ไฟล์กู้สถานการณ์ของหัวข้อ 4 สำหรับผู้ที่รวมโค้ดเองไม่ทัน
//   2) ฐานของงานต่อยอดกลุ่ม คัดลอกเป็น src/project.cpp แล้วใช้ environment project
//
// ที่มาของแต่ละส่วน
//   อ่าน P1 P2 เฉลี่ยแปดครั้ง ............ Lab 1.4
//   จอ LCD ที่หน้างาน .................... Lab 1.5
//   สวิตช์สั่งปั๊มด้วยมือ ................. Lab 1.2
//   ต่อ WiFi ใหม่เองเมื่อหลุด .............. Lab 1.7 และ 2.6
//   ส่ง JSON  สถานะ online offline ....... Lab 2.4 และ 2.5
//   รับคำสั่งปั๊มจาก Node-RED ............ Lab 2.5 และ 3.2
//   แถบไร้การตอบสนอง ................... Lab 3.3 (ใน Node-RED) และสำรองในบอร์ดเมื่อเน็ตหลุด
//   ถาม AI ............................. Lab 3.5
//   AI ตัดสินใจสั่งปั๊มภายใต้รั้ว .......... หัวข้อ 4 (ใหม่ในไฟล์นี้)
//
// สามโหมดของปั๊ม ดูได้ที่บรรทัดบนของจอ
//   NET    Node-RED เป็นผู้คุมด้วยแถบไร้การตอบสนอง (Lab 3.3)   ค่าเริ่มต้น
//   AI     AI ตัดสินใจทุก 30 วินาที บอร์ดตรวจทุกคำสั่งด้วยรั้วความปลอดภัยก่อนทำตาม
//          เปิดปิดจากสวิตช์ "ให้ AI ตัดสินใจ" บนแผงควบคุม (หัวข้อ cmd/mode ค่า ai หรือ net)
//   LOCAL  ขาดการติดต่อ broker เกิน 30 วินาที บอร์ดคุมเองด้วยแถบเดียวกับ Lab 3.3
//
// การเตรียมแผง  เหมือน Lab 2.5
//   - จัมเปอร์ JGPIO36 JGPIO39 ต่อชิดฝั่ง P   จัมเปอร์ J-LCD OLED ต่อ (ไฟเลี้ยงจอ LCD)   Jswitch ชิดด้านล่าง
//   - บัสเซอร์ ตั้ง JVo เป็น 12V แล้วต่อสายจากเทอร์มินอล Do19 ที่ CON2 ไปขั้ว Buzzer ที่ CON3
//
// สิ่งที่ต้องแก้มีสี่บรรทัด คือ MQTT_USER  MQTT_PASS  DEVICE_ID  AI_KEY
//
// PlatformIO: environment ชื่อ final
//   คอมไพล์และอัปโหลด   pio run -e final -t upload

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ---------- ตั้งค่า ----------
const char* WIFI_SSID = "YOUR_WIFI_SSID";       // ชื่อ Wi-Fi 2.4 GHz ของตัวเอง
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";   // รหัส Wi-Fi ของตัวเอง

const char* MQTT_HOST = "192.168.1.50";       // ไอพีของ Raspberry Pi ที่รัน Mosquitto (คู่มือ docs/ บทที่ 2)
const int   MQTT_PORT = 1883;
const char* MQTT_USER = "esp32-07";            // ตรงกับ DEVICE_ID เสมอ
const char* MQTT_PASS = "รหัสของ esp32-07 จากไฟล์ .env บน Raspberry Pi";
const char* SITE      = "lab1";
const char* DEVICE_ID = "esp32-07";            // ใช้เลขที่นั่งของตัวเอง

// หลังจบการอบรม กุญแจของ ai.lawan.dev ถูกยกเลิกทั้งหมดแล้ว ให้ใช้ Ollama บน Raspberry Pi หรือโน้ตบุ๊กของตัวเองแทน
//   AI_URL = "http://<ไอพีเครื่องที่รัน Ollama>:11434/api/chat"  AI_KEY ใส่อะไรก็ได้ (Ollama ไม่ตรวจกุญแจ)
//   AI_MODEL = ชื่อโมเดลที่สั่ง ollama pull ไว้  ดูขั้นตอนใน docs/ ของ repo หลักสูตร
const char* AI_URL   = "http://192.168.1.50:11434/api/chat";   // Ollama บน Raspberry Pi หรือโน้ตบุ๊ก
const char* AI_KEY   = "ใส่อะไรก็ได้ Ollama ไม่ตรวจ ถ้าใช้ LLM Gate ให้ใส่กุญแจจริง";
// ใช้โมเดลขนาดกลาง เพราะทดสอบแล้ว qwen3:1.7b ของ Lab 3.5 ตัดสินใจเปิดปิดปั๊มถูกเพียง 13 ใน 20 กรณี
// ส่วน ces-small ถูก 20 ใน 20 กรณี ตอบในราว 1 วินาที (ทดสอบ 2569-12-01 บน ai.lawan.dev ซึ่งปิดแล้วหลังอบรม)
// บน Ollama ของตัวเอง qwen3:1.7b ถูก 17 ใน 20 กรณีด้วยคำถามชุดนี้ ส่วน qwen3:4b ถูก 16 ช้ากว่าราว 50 เท่า (ทดสอบ 2569-12-06)
// AI จึงผิดได้เสมอ รั้วความปลอดภัยในบอร์ดคือสิ่งที่กันปั๊มทำงานผิด ไม่ใช่ตัวโมเดล
const char* AI_MODEL = "qwen3:1.7b";

// ---------- ขาตามผังของชุดทดลอง ----------
const int PIN_LEVEL  = 36;    // P1 ระดับน้ำในบ่อ (ร้อยละ)
const int PIN_SETPT  = 39;    // P2 ระดับที่ต้องการ (ร้อยละ)
const int PIN_PUMP   = 23;    // Do23 ปั๊มระบาย  ติดเมื่อน้ำสูงเกินค่าตั้ง
const int PIN_ALARM  = 19;    // Do19 บัสเซอร์เตือนน้ำสูงวิกฤต
const int PIN_SW_MAN = 15;    // SW1 สลับปั๊มด้วยมือที่หน้างาน
const int PIN_SW_AI  = 2;     // SW2 ขอคำแนะนำหรือคำตัดสินจาก AI หนึ่งครั้ง
                              // GPIO2 เป็นขากำหนดโหมดตอนบูต อย่ากด SW2 ค้างไว้ตอนกดรีเซ็ต

// ---------- ค่าของโจทย์ ----------
const float BAND       = 3.0;    // แถบไร้การตอบสนองของปั๊ม ใช้ค่าเดียวกับ Lab 3.3
const float ALARM_ON   = 90.0;   // น้ำสูงถึงร้อยละ 90 เตือนทันที
const float ALARM_OFF  = 85.0;   // ต้องลดลงถึง 85 จึงเลิกเตือน มิฉะนั้นบัสเซอร์จะดังสลับเงียบตอนค่าแกว่งรอบ 90
const float DRY_LEVEL  = 5.0;    // ต่ำกว่านี้ห้ามเดินปั๊ม ปั๊มที่สูบตัวเปล่าจะร้อนจนเสีย
const unsigned long LOCAL_AFTER   = 30000;   // ขาดการติดต่อ broker นานเท่านี้ บอร์ดคุมปั๊มเอง
const unsigned long AI_PERIOD     = 30000;   // โหมด AI ถามทุก 30 วินาที ทั้งห้อง 19 เครื่องจึงไม่ล้นคิว
const unsigned long AI_STALE      = 90000;   // ไม่ได้คำตัดสินที่ใช้ได้นานเท่านี้ กลับไปใช้แถบไร้การตอบสนอง
const unsigned long MIN_SWITCH_MS = 10000;   // ปั๊มจริงห้ามสลับถี่ ไม่ว่าใครสั่ง (ยกเว้นรั้วความปลอดภัย)

// ---------- topic ----------
char tTelemetry[64], tStatus[64], tCmdOut[64], tCmdInterval[64], tCmdAsk[64], tCmdMode[64], tAI[64];

// ---------- object ----------
WiFiClient        plain;
WiFiClientSecure  tls;
WiFiClient        aiPlain;   // ใช้เมื่อ AI_URL ขึ้นต้นด้วย http:// เช่น Ollama บนโน้ตบุ๊กของตัวเอง แยกจากของ MQTT เพราะถาม AI ใน task เบื้องหลังพร้อมกัน
PubSubClient      mqtt(plain);
LiquidCrystal_I2C lcd(0x27, 20, 4);

// ---------- สถานะ ----------
float level = 0, setpoint = 0, volt = 0;
bool  pumpOn = false, alarmOn = false, localMode = false, aiMode = false;
float lastSentLevel = -100;
unsigned long publishInterval = 10000, lastPublish = 0, lastReconnect = 0, lastScreen = 0;
unsigned long lastMqttOk = 0, lastSwitch = 0, lastAiDecision = 0;
String aiText = "SW2 = ask AI";
String lastBy = "-";                 // ใครเป็นผู้สั่งปั๊มครั้งล่าสุด แสดงบนแผงควบคุม

// งานถาม AI อยู่ใน task แยก เพราะ http.POST() หยุดรอได้นานถึง 25 วินาที และคิวอาจนานกว่านั้น (ดู Lab 3.5)
enum { AI_IDLE, AI_BUSY, AI_DONE };
volatile int aiState = AI_IDLE;
String aiReply, aiDecision;          // aiDecision = "ON" "OFF" หรือว่าง ถ้าตอบผิดรูปแบบ
bool   aiOk = false, askForDecision = false;
float  askLevel = 0, askSet = 0;     // จำค่าตอนถามไว้ ส่งคู่กับคำตอบ ไม่ใช่ค่าตอนได้คำตอบ
bool   askPump = false;
unsigned long lastAsk = 0;
void aiTask(void*);                  // ประกาศไว้ก่อน เพราะตัวจริงอยู่ท้ายไฟล์

// ปิด Do ทั้งแปดช่องก่อนเริ่มงาน ขาที่ลอยทำให้หลอดบนแผงติดเองได้ (ดู Lab 1.1)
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
  snprintf(tTelemetry,   sizeof(tTelemetry),   "iot/%s/%s/telemetry",    SITE, DEVICE_ID);
  snprintf(tStatus,      sizeof(tStatus),      "iot/%s/%s/status",       SITE, DEVICE_ID);
  snprintf(tCmdOut,      sizeof(tCmdOut),      "iot/%s/%s/cmd/out",      SITE, DEVICE_ID);
  snprintf(tCmdInterval, sizeof(tCmdInterval), "iot/%s/%s/cmd/interval", SITE, DEVICE_ID);
  snprintf(tCmdAsk,      sizeof(tCmdAsk),      "iot/%s/%s/cmd/ask",      SITE, DEVICE_ID);
  snprintf(tCmdMode,     sizeof(tCmdMode),     "iot/%s/%s/cmd/mode",     SITE, DEVICE_ID);
  snprintf(tAI,          sizeof(tAI),          "iot/%s/%s/ai",           SITE, DEVICE_ID);
}

// ทุกคำสั่งปั๊มผ่านฟังก์ชันนี้ทางเดียว จึงคุมเรื่องสลับถี่ได้ที่จุดเดียว
// force = true ใช้กับรั้วความปลอดภัยและการกดด้วยมือ ซึ่งต้องเกิดทันที
bool setPump(bool on, const char* why, bool force = false) {
  if (on == pumpOn) return true;
  if (!force && millis() - lastSwitch < MIN_SWITCH_MS) return false;
  pumpOn = on;
  lastSwitch = millis();
  lastBy = why;
  digitalWrite(PIN_PUMP, on ? HIGH : LOW);
  Serial.printf("ปั๊ม -> %s (%s)\n", on ? "ON" : "OFF", why);
  lastPublish = 0;                 // รายงานสถานะใหม่ทันที Node-RED จะได้เห็นค่าจริง
  return true;
}

void readInputs() {
  long l = 0, s = 0;
  for (int i = 0; i < 8; i++) { l += analogRead(PIN_LEVEL); s += analogRead(PIN_SETPT); delayMicroseconds(150); }
  l /= 8; s /= 8;
  volt     = l * 3.3f / 4095.0f;
  level    = l * 100.0f / 4095.0f;
  setpoint = s * 100.0f / 4095.0f;
}

// ---------- รั้วความปลอดภัย ทำงานทุกรอบ ไม่ว่าอยู่โหมดใด ----------
void safetyFence() {
  // ไซเรนน้ำสูง ใช้แถบไร้การตอบสนอง 90 กับ 85
  bool next = alarmOn;
  if (!alarmOn && level >= ALARM_ON)  next = true;
  if (alarmOn  && level <= ALARM_OFF) next = false;
  if (next != alarmOn) {
    alarmOn = next;
    digitalWrite(PIN_ALARM, alarmOn ? HIGH : LOW);
    Serial.printf("เตือนน้ำสูง -> %s\n", alarmOn ? "ON" : "OFF");
    lastPublish = 0;
  }
  // น้ำสูงวิกฤตต้องสูบออกทันที ไม่รอใครอนุญาต
  if (alarmOn && !pumpOn) setPump(true, "fence-high", true);
  // น้ำแทบหมดบ่อ ห้ามเดินปั๊มตัวเปล่า แม้ AI หรือคนจะสั่งเปิด
  if (level <= DRY_LEVEL && pumpOn) setPump(false, "fence-dry", true);
}

// แถบไร้การตอบสนองแบบเดียวกับ Lab 3.3 ใช้ทั้งโหมด LOCAL และตอนที่ AI ใช้การไม่ได้
void hysteresis(const char* who) {
  if (!pumpOn && level >= setpoint + BAND) setPump(true,  who);
  if (pumpOn  && level <= setpoint - BAND) setPump(false, who);
}

void control() {
  bool lost = !mqtt.connected() && millis() - lastMqttOk > LOCAL_AFTER;
  if (lost != localMode) {
    localMode = lost;
    Serial.printf("โหมด -> %s\n", localMode ? "LOCAL (บอร์ดคุมเอง)" : (aiMode ? "AI" : "NET"));
  }
  if (localMode) { hysteresis("local"); return; }
  if (aiMode && millis() - lastAiDecision > AI_STALE) hysteresis("ai-fallback");
  // โหมด NET  Node-RED เป็นผู้คุม บอร์ดแค่ทำตามคำสั่ง cmd/out
}

void startAsk(bool forDecision, const char* from) {
  if (aiState != AI_IDLE || millis() - lastAsk < 5000) return;   // GPU มีเครื่องเดียว ห้ามถามรัว
  if (WiFi.status() != WL_CONNECTED) return;
  lastAsk = millis();
  askLevel = level; askSet = setpoint; askPump = pumpOn;
  askForDecision = forDecision;
  aiText = forDecision ? "AI deciding..." : "thinking...";
  aiState = AI_BUSY;
  Serial.printf("ถาม AI (%s) %s\n", from, forDecision ? "ให้ตัดสินใจ" : "ขอคำแนะนำ");
  // กองซ้อน 12 กิโลไบต์ เพราะการเข้ารหัส TLS ใช้หน่วยความจำมาก
  if (xTaskCreatePinnedToCore(aiTask, "ai", 12288, NULL, 1, NULL, 0) != pdPASS) {
    aiText = "no memory";
    aiState = AI_IDLE;
  }
}

// ---------- รับข้อความ ----------
void onMessage(char* topic, byte* payload, unsigned int len) {
  String msg;
  msg.reserve(len);
  for (unsigned int i = 0; i < len; i++) msg += (char)payload[i];
  msg.toLowerCase();
  Serial.printf("รับ [%s] %s\n", topic, msg.c_str());

  if (strcmp(topic, tCmdOut) == 0) {
    // โหมด AI ไม่รับคำสั่งปั๊มจาก Node-RED มิฉะนั้นสองผู้คุมจะแย่งกันสั่ง
    if (aiMode) { Serial.println("โหมด AI อยู่ ไม่รับ cmd/out"); return; }
    if (msg == "1" || msg == "on" || msg == "true")        setPump(true,  "net");
    else if (msg == "0" || msg == "off" || msg == "false") setPump(false, "net");
    // ไม่สั่ง lastPublish = 0 ตรงนี้ setPump() รายงานทันทีเองเมื่อปั๊มเปลี่ยนจริง
    // ถ้ารายงานทันทีทั้งที่ปฏิเสธคำสั่ง (สลับถี่เกิน 10 วินาที) Node-RED จะเห็นค่าเดิมแล้วส่งคำสั่งซ้ำ วนกันไม่จบ
  } else if (strcmp(topic, tCmdInterval) == 0) {
    long v = msg.toInt();
    if (v >= 1 && v <= 3600) publishInterval = (unsigned long)v * 1000UL;
  } else if (strcmp(topic, tCmdAsk) == 0) {
    startAsk(aiMode, "dashboard");
  } else if (strcmp(topic, tCmdMode) == 0) {
    bool want = (msg == "ai" || msg == "1" || msg == "on");
    if (want != aiMode) {
      aiMode = want;
      lastAiDecision = millis();          // ให้เวลา AI ตอบครั้งแรกก่อนจะถือว่าใช้การไม่ได้
      lastAsk = 0;
      Serial.printf("โหมด -> %s\n", aiMode ? "AI" : "NET");
      lastPublish = 0;
    }
  }
}

bool mqttConnect() {
  Serial.print("MQTT connecting ... ");
  if (!mqtt.connect(DEVICE_ID, MQTT_USER, MQTT_PASS, tStatus, 1, true, "offline")) {
    Serial.printf("ล้มเหลว rc=%d\n", mqtt.state());
    return false;
  }
  Serial.println("สำเร็จ");
  mqtt.publish(tStatus, "online", true);
  mqtt.subscribe(tCmdOut, 1);
  mqtt.subscribe(tCmdInterval, 1);
  mqtt.subscribe(tCmdAsk, 0);
  mqtt.subscribe(tCmdMode, 1);
  return true;
}

const char* modeName() { return localMode ? "local" : (aiMode ? "ai" : "net"); }

void publishTelemetry() {
  StaticJsonDocument<288> doc;
  doc["id"]       = DEVICE_ID;
  doc["level"]    = round(level * 10) / 10.0;
  doc["setpoint"] = round(setpoint * 10) / 10.0;
  doc["volt"]     = round(volt * 1000) / 1000.0;
  doc["out"]      = pumpOn ? 1 : 0;        // ชื่อเดิมจาก Lab 2.5 ให้ flow ของ Lab 3.3 ใช้ต่อได้ทันที
  doc["alarm"]    = alarmOn ? 1 : 0;
  doc["mode"]     = modeName();
  doc["by"]       = lastBy;                // ผู้สั่งปั๊มครั้งล่าสุด net ai fence-high fence-dry SW1 local
  doc["rssi"]     = WiFi.RSSI();
  doc["uptime"]   = millis() / 1000;
  char buf[288];
  size_t n = serializeJson(doc, buf);
  // uint8_t* เพื่อเลือกแบบที่ไม่ retain (ดู Lab 2.5)
  mqtt.publish(tTelemetry, (const uint8_t*)buf, n);
  lastSentLevel = level;
}

void publishAI(const char* decision, const char* applied) {
  if (!mqtt.connected()) return;
  StaticJsonDocument<448> doc;
  doc["id"]       = DEVICE_ID;
  doc["level"]    = round(askLevel * 10) / 10.0;
  doc["setpoint"] = round(askSet * 10) / 10.0;
  doc["out"]      = askPump ? 1 : 0;
  doc["advice"]   = aiText;
  if (decision) { doc["decision"] = decision; doc["applied"] = applied; }
  char buf[448];
  size_t n = serializeJson(doc, buf);
  mqtt.publish(tAI, (const uint8_t*)buf, n);
}

// ---------- AI (โครงเดียวกับ Lab 3.5) ----------
bool askAI(int &waitSec) {
  waitSec = 0;
  aiDecision = "";
  if (WiFi.status() != WL_CONNECTED) { aiReply = "no wifi"; return false; }

  // ให้โค้ดคำนวณผลเทียบเองแล้วบอก AI ตรงๆ (แบบฝึกข้อ 4 ของ Lab 3.5)
  // และบอกกฎของปั๊มระบายไว้ในคำถาม ทดสอบแล้วโมเดลตัดสินใจถูกบ่อยขึ้นชัดเจนเมื่อมีกฎ
  char facts[200];
  snprintf(facts, sizeof(facts),
           "Sump pit level %.0f%%, target %.0f%% (level is %.0f%% %s target), drain pump is %s, high alarm %s. ",
           askLevel, askSet, fabs(askLevel - askSet), askLevel >= askSet ? "ABOVE" : "BELOW",
           askPump ? "ON" : "OFF", alarmOn ? "ACTIVE" : "off");
  String prompt = facts;
  StaticJsonDocument<1024> req;
  req["model"]  = AI_MODEL;
  req["stream"] = false;
  req["think"]  = false;
  req["options"]["num_predict"] = 80;
  req["options"]["temperature"] = 0;          // คำตัดสินเดียวกันทุกครั้งเมื่อข้อมูลเหมือนกัน
  if (askForDecision) {
    // บังคับให้ตอบเป็น JSON บอร์ดจะอ่านช่อง pump ได้แน่นอน ไม่ต้องเดาจากประโยค
    req["format"] = "json";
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
  String body;
  serializeJson(req, body);

  tls.setInsecure();               // ห้องอบรมเท่านั้น งานจริงต้อง setCACert
  tls.setHandshakeTimeout(15);
  HTTPClient http;
  // https:// ใช้ tls (เครื่องแม่ข่ายบนอินเทอร์เน็ต)  http:// ใช้ client ธรรมดา (Ollama ในวง LAN ของตัวเอง)
  // ถ้าใช้ tls กับ http:// บอร์ดจะพยายามจับมือ TLS กับพอร์ตที่ไม่ได้เข้ารหัสแล้วล้มทุกครั้ง
  bool useTls = strncmp(AI_URL, "https://", 8) == 0;
  bool begun  = useTls ? http.begin(tls, AI_URL) : http.begin(aiPlain, AI_URL);
  if (!begun) { aiReply = "http begin failed"; return false; }
  http.setTimeout(40000);          // ทั้งห้องถามพร้อมกัน คิวอาจนานถึงราว 30 วินาที
  http.addHeader("Content-Type", "application/json");
  http.addHeader("Authorization", String("Bearer ") + AI_KEY);
  const char* wanted[] = {"Retry-After"};
  http.collectHeaders(wanted, 1);
  int code = http.POST(body);

  if (code == 200) {
    StaticJsonDocument<1536> res;
    DeserializationError e = deserializeJson(res, http.getStream());
    http.end();
    if (e) { aiReply = String("json err ") + e.c_str(); waitSec = 3; return false; }
    String content = res["message"]["content"] | "";
    content.trim();
    if (content.length() == 0) { aiReply = "empty answer"; return false; }
    if (!askForDecision) { aiReply = content; return true; }
    // คำตอบของ AI เป็นข้อมูลที่ต้องตรวจก่อนใช้เสมอ ไม่ใช่คำสั่งที่ทำตามได้ทันที
    StaticJsonDocument<256> d;
    if (deserializeJson(d, content)) { aiReply = "bad json: " + content; return false; }
    String p = d["pump"] | "";
    p.toUpperCase();
    if (p != "ON" && p != "OFF") { aiReply = "bad decision: " + content; return false; }
    aiDecision = p;
    aiReply = String("AI ") + p + ": " + (const char*)(d["reason"] | "");
    return true;
  }
  if (code == 401) aiReply = "401 bad api key";
  else if (code == 429) {
    String wait = http.header("Retry-After");
    aiReply = "429 busy";
    waitSec = wait.toInt() > 0 ? wait.toInt() : 10;
  } else if (code > 0) {
    aiReply = "http " + String(code);
    if (code >= 500) waitSec = 5;
  } else {
    aiReply = "conn fail " + String(code);
    waitSec = 5;
  }
  http.end();
  return false;
}

void aiTask(void*) {
  aiOk = false;
  for (int i = 1; i <= 4; i++) {
    int waitSec;
    aiOk = askAI(waitSec);
    if (aiOk || waitSec == 0 || i == 4) break;
    vTaskDelay(pdMS_TO_TICKS(waitSec * 1000UL + esp_random() % 5000));
  }
  aiState = AI_DONE;               // บรรทัดสุดท้ายเสมอ ลูปหลักจะอ่าน aiReply ได้หลังจากนี้
  vTaskDelete(NULL);
}

// รับผลจาก AI แล้วผ่านรั้วก่อนทำตาม
void handleAiResult() {
  aiText = aiReply;
  bool ok = aiOk;
  Serial.printf("AI (%lu ms): %s\n", millis() - lastAsk, aiText.c_str());
  aiState = AI_IDLE;
  if (!ok) return;
  if (!askForDecision || !aiMode) { publishAI(nullptr, nullptr); return; }

  lastAiDecision = millis();
  bool want = (aiDecision == "ON");
  const char* applied;
  if (want && level <= DRY_LEVEL)        applied = "BLOCKED-dry";     // รั้วห้ามเดินปั๊มตัวเปล่า
  else if (!want && alarmOn)             applied = "BLOCKED-high";    // รั้วห้ามปิดปั๊มตอนน้ำสูงวิกฤต
  else if (want == pumpOn)               applied = want ? "ON" : "OFF";
  else if (setPump(want, "ai"))          applied = want ? "ON" : "OFF";
  else                                   applied = "WAIT-10s";        // สลับถี่เกินไป รอรอบหน้า
  Serial.printf("AI ตัดสิน %s  ทำจริง %s\n", aiDecision.c_str(), applied);
  publishAI(aiDecision.c_str(), applied);
}

// ---------- จอหน้าตู้ ----------
// ตัดคำตอบ AI เป็นบรรทัดละไม่เกิน 20 ตัวอักษรตรงช่องว่าง แล้วแสดงทีละสองบรรทัด เลื่อนหน้าทุก 2.5 วินาที
// จอ 20x4 จึงอ่านคำตอบยาวได้ครบ โดยไม่มีคำขาดกลาง
void showAiText() {
  String lines[8];
  int n = 0;
  String rest = aiText;
  while (rest.length() && n < 8) {
    if (rest.length() <= 20) { lines[n++] = rest; break; }
    int cut = rest.lastIndexOf(' ', 20);
    if (cut <= 0) cut = 20;              // คำยาวเกินบรรทัด ตัดตรงๆ
    lines[n++] = rest.substring(0, cut);
    rest = rest.substring(cut);
    rest.trim();
  }
  int pages = (n + 1) / 2;
  int pg = pages > 1 ? (millis() / 2500) % pages : 0;
  lcdLine(2, "%s", n > pg * 2     ? lines[pg * 2].c_str()     : "");
  lcdLine(3, "%s", n > pg * 2 + 1 ? lines[pg * 2 + 1].c_str() : "");
}

void updateScreen() {
  const char* m = localMode ? "LOCAL" : (!mqtt.connected() ? "---" : (aiMode ? "AI" : "NET"));
  lcdLine(0, "%-9s %-5s %s", DEVICE_ID, m, alarmOn ? "HIGH!" : "");
  lcdLine(1, "LV%3.0f%% SP%3.0f%% PUMP %s", level, setpoint, pumpOn ? "ON" : "OFF");
  showAiText();
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\nโจทย์ตั้ง - บ่อพักน้ำพร้อมปั๊มระบาย");

  allOutputsOff();
  pinMode(PIN_PUMP, OUTPUT);
  pinMode(PIN_ALARM, OUTPUT);
  pinMode(PIN_SW_MAN, INPUT);       // สวิตช์บนแผงเป็น active HIGH ห้ามใช้ INPUT_PULLUP
  pinMode(PIN_SW_AI, INPUT);
  digitalWrite(PIN_PUMP, LOW);
  digitalWrite(PIN_ALARM, LOW);

  analogReadResolution(12);
  analogSetPinAttenuation(PIN_LEVEL, ADC_11db);
  analogSetPinAttenuation(PIN_SETPT, ADC_11db);

  Wire.begin(21, 22);
  Wire.beginTransmission(0x27);
  if (Wire.endTransmission() != 0) Serial.println("ไม่พบจอ LCD ที่ 0x27 ตรวจจัมเปอร์ J-LCD OLED");
  lcd.init();
  lcd.backlight();

  buildTopics();
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);  // ไม่รอผลที่นี่ ให้ loop ดูแล จอและสัญญาณเตือนจะได้ทำงานทันที
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(onMessage);
  mqtt.setKeepAlive(30);
  mqtt.setSocketTimeout(3);
  mqtt.setBufferSize(512);
  lastMqttOk = millis();
}

void loop() {
  readInputs();
  safetyFence();                    // งานความปลอดภัยมาก่อนงานเครือข่ายทุกอย่าง
  control();

  if (WiFi.status() != WL_CONNECTED) {
    static unsigned long lastWifiTry = 0;
    if (millis() - lastWifiTry >= 15000) {
      lastWifiTry = millis();
      Serial.println("WiFi หลุด กำลังต่อใหม่");
      WiFi.disconnect();
      WiFi.begin(WIFI_SSID, WIFI_PASS);
    }
  } else if (!mqtt.connected()) {
    if (millis() - lastReconnect > 5000) {
      lastReconnect = millis();
      if (mqttConnect()) lastMqttOk = millis();
    }
  } else {
    lastMqttOk = millis();
    mqtt.loop();
    // ส่งตามรอบ หรือส่งทันทีเมื่อระดับเปลี่ยนเกินสองจุด แต่ไม่ถี่กว่าวินาทีละครั้ง
    bool moved = fabs(level - lastSentLevel) >= 2.0 && millis() - lastPublish >= 1000;
    if (moved || millis() - lastPublish >= publishInterval) {
      lastPublish = millis();
      publishTelemetry();
    }
    // โหมด AI ถามเองเป็นรอบ บวกเวลาสุ่มไม่เกินห้าวินาที ทั้งห้องจะได้ไม่ถามพร้อมกัน
    static unsigned long nextAi = 0;
    if (aiMode && !localMode && millis() >= nextAi) {
      nextAi = millis() + AI_PERIOD + esp_random() % 5000;
      startAsk(true, "period");
    }
  }

  static unsigned long lastManual = 0;
  if (digitalRead(PIN_SW_MAN) == HIGH && millis() - lastManual > 300) {
    lastManual = millis();
    setPump(!pumpOn, "SW1", true);  // คนที่หน้าตู้สั่งได้เสมอ แต่รั้วความปลอดภัยยังทำงานในรอบถัดไป
  }
  if (digitalRead(PIN_SW_AI) == HIGH) startAsk(aiMode, "SW2");

  if (aiState == AI_DONE) handleAiResult();

  if (millis() - lastScreen >= 500) {   // จอ LCD วาดครบสี่บรรทัดใช้เวลาหลายสิบมิลลิวินาที
    lastScreen = millis();
    updateScreen();
  }
}

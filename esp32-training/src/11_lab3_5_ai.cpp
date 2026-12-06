// Lab 3.5 - ให้ ESP32 ถาม AI agent ผ่าน API แบบ Ollama (/api/chat) (35 นาที)
//
// ระบบปลายทางคือ LLM Gate ซึ่งเป็นประตูหน้าของ Ollama ที่รันบนเครื่อง CES-Rmutl
// ทำหน้าที่จัดการกุญแจ API และคิวการใช้งาน GPU ให้ผู้ใช้หลายคนพร้อมกัน
//
// การเตรียมแผง  เหมือน Lab 2.5 ทุกอย่าง (JGPIO ชิดฝั่ง P · J-LCD OLED ต่อ เพื่อจ่ายไฟให้จอ LCD)
//
// PlatformIO: environment ชื่อ lab3_5
//   คอมไพล์และอัปโหลด   pio run -e lab3_5 -t upload
//   เปิดหน้าต่างอนุกรม   pio device monitor
//
// ไฟล์นี้เป็น .cpp ไม่ใช่ .ino จึงต้อง include Arduino.h เอง
// และต้องนิยามฟังก์ชันก่อนบรรทัดที่เรียกใช้เสมอ

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ---------- ตั้งค่าเครือข่าย ----------
const char* WIFI_SSID = "YOUR_WIFI_SSID";       // ชื่อ Wi-Fi 2.4 GHz ของตัวเอง
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";   // รหัส Wi-Fi ของตัวเอง

const char* MQTT_HOST = "192.168.1.50";       // ไอพีของ Raspberry Pi ที่รัน Mosquitto (คู่มือ docs/ บทที่ 2)
const char* MQTT_USER = "esp32-07";           // ตรงกับ DEVICE_ID
const char* MQTT_PASS = "รหัสของ esp32-07 จากไฟล์ .env บน Raspberry Pi";

const char* SITE      = "lab1";
const char* DEVICE_ID = "esp32-07";        // ใช้เลขที่นั่งของตัวเอง

// ---------- ตั้งค่า AI agent ----------
// ระหว่างอบรมใช้ https://ai.lawan.dev พร้อมกุญแจรายคน (LLM Gate หน้า Ollama รูปแบบคำขอเหมือนกันทุกอย่าง)
// หลังจบการอบรม กุญแจของ ai.lawan.dev ถูกยกเลิกทั้งหมดแล้ว ให้ใช้ Ollama บน Raspberry Pi หรือโน้ตบุ๊กของตัวเองแทน
//   AI_URL = "http://<ไอพีเครื่องที่รัน Ollama>:11434/api/chat"  AI_KEY ใส่อะไรก็ได้ (Ollama ไม่ตรวจกุญแจ)
//   AI_MODEL = ชื่อโมเดลที่สั่ง ollama pull ไว้  ดูขั้นตอนใน docs/ ของ repo หลักสูตร
const char* AI_HOST  = "192.168.1.50";
const char* AI_URL   = "http://192.168.1.50:11434/api/chat";   // Ollama บน Raspberry Pi หรือโน้ตบุ๊ก
const char* AI_KEY   = "ใส่อะไรก็ได้ Ollama ไม่ตรวจ ถ้าใช้ LLM Gate ให้ใส่กุญแจจริง";
const char* AI_MODEL = "qwen3:1.7b";       // โมเดลเล็กสุด ตอบเร็วสุด เหมาะกับห้องอบรม 20 เครื่อง

// ---------- ขาตามผังของชุดทดลอง ----------
const int PIN_LEVEL = 36;    // P1 ค่ากระบวนการ
const int PIN_SETPT = 39;    // P2 ค่าตั้ง
const int PIN_OUT   = 23;    // Do23 เอาต์พุตที่ควบคุมจริง
const int PIN_ASK   = 15;    // SW1 กดเพื่อถาม AI หนึ่งครั้ง

const float BAND = 3.0;      // แถบไร้การตอบสนอง หน่วยร้อยละ

WiFiClientSecure  tls;
WiFiClient        plain;
WiFiClient        aiPlain;   // ใช้เมื่อ AI_URL ขึ้นต้นด้วย http:// เช่น Ollama บนโน้ตบุ๊กของตัวเอง แยกจากของ MQTT เพราะถาม AI ใน task เบื้องหลังพร้อมกัน
PubSubClient      mqtt(plain);
LiquidCrystal_I2C lcd(0x27, 20, 4);

char topicAI[64], topicTelemetry[64];
float level = 0, setpoint = 0;
bool  outState = false;
String aiText = "press SW1 to ask";   // ลูปหลักเป็นผู้เขียนตัวเดียว ใช้แสดงบนจอ
unsigned long lastScreen = 0, lastAsk = 0, lastMqttTry = 0;

// งานถาม AI แยกไปอยู่ใน task ต่างหาก เพราะ http.POST() หยุดรอได้นานถึง 25 วินาที
// ถ้าเรียกใน loop() ตรงๆ การควบคุมจะหยุดตามไปด้วย และ broker จะตัดการเชื่อมต่อ
// กติกากันสองงานชนกัน: task เขียน aiReply ได้เฉพาะตอน AI_BUSY  ลูปหลักอ่านได้เฉพาะตอน AI_DONE
enum { AI_IDLE, AI_BUSY, AI_DONE };
volatile int aiState = AI_IDLE;
String aiReply;
bool   aiOk = false;
const int AI_TRIES = 4;               // ถามได้สูงสุดกี่ครั้งต่อการกดหนึ่งครั้ง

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

void readInputs() {
  long l = 0, s = 0;
  for (int i = 0; i < 8; i++) { l += analogRead(PIN_LEVEL); s += analogRead(PIN_SETPT); delayMicroseconds(150); }
  level    = (l / 8) * 100.0f / 4095.0f;
  setpoint = (s / 8) * 100.0f / 4095.0f;
}

// การตัดสินใจควบคุมจริง ทำในบอร์ดเสมอ ไม่เกี่ยวกับ AI
void decideLocal() {
  bool next = outState;
  if (!outState && level >= setpoint + BAND) next = true;
  if (outState  && level <= setpoint - BAND) next = false;
  if (next != outState) {
    outState = next;
    digitalWrite(PIN_OUT, outState ? HIGH : LOW);
  }
}

void showScreen(const char* status) {
  lcdLine(0, "%-10s %s", DEVICE_ID, status);
  lcdLine(1, "LV%3.0f%% SP%3.0f%% OUT %s", level, setpoint, outState ? "ON" : "OFF");
  // คำตอบ AI ยาวกว่าสองบรรทัดของจอ จึงตัดเป็นบรรทัดละ 20 ตัวอักษรตรงช่องว่าง
  // แล้วแสดงทีละสองบรรทัด เลื่อนหน้าเองทุก 2.5 วินาที อ่านได้ครบโดยไม่มีคำขาดกลาง
  String lines[8];
  int n = 0;
  String rest = aiText;
  while (rest.length() && n < 8) {
    if (rest.length() <= 20) { lines[n++] = rest; break; }
    int cut = rest.lastIndexOf(' ', 20);
    if (cut <= 0) cut = 20;
    lines[n++] = rest.substring(0, cut);
    rest = rest.substring(cut);
    rest.trim();
  }
  int pages = (n + 1) / 2;
  int pg = pages > 1 ? (millis() / 2500) % pages : 0;
  lcdLine(2, "%s", n > pg * 2     ? lines[pg * 2].c_str()     : "");
  lcdLine(3, "%s", n > pg * 2 + 1 ? lines[pg * 2 + 1].c_str() : "");
}

// ถาม AI หนึ่งครั้ง คืนค่า true เมื่อได้คำตอบ
// waitSec  บอกว่าควรรอกี่วินาทีก่อนถามใหม่  0 = ถามใหม่ก็ไม่ช่วย เช่น กุญแจผิด
bool askAI(int &waitSec) {
  waitSec = 0;
  if (WiFi.status() != WL_CONNECTED) { aiReply = "no wifi"; return false; }

  // ประกอบคำถาม บังคับให้ตอบสั้นและเป็นอังกฤษ เพราะจอ LCD ไม่มีอักษรไทย
  char prompt[200];
  snprintf(prompt, sizeof(prompt),
           "Tank level %.0f%%, target %.0f%%, pump is %s. "
           "In ONE short English sentence under 15 words, comment on the situation.",
           level, setpoint, outState ? "ON" : "OFF");

  StaticJsonDocument<512> req;
  req["model"]  = AI_MODEL;
  req["stream"] = false;
  req["think"]  = false;                       // ปิดการแสดงกระบวนการคิดของโมเดลตระกูล qwen3
  req["options"]["num_predict"] = 60;          // จำกัดความยาวคำตอบ กัน ESP32 หน่วยความจำไม่พอ
  JsonArray msgs = req.createNestedArray("messages");
  JsonObject sys = msgs.createNestedObject();
  sys["role"] = "system";
  sys["content"] = "You are a concise industrial assistant. Reply in English only.";
  JsonObject usr = msgs.createNestedObject();
  usr["role"] = "user";
  usr["content"] = prompt;

  String body;
  serializeJson(req, body);

  // ในห้องอบรมข้ามการตรวจใบรับรอง เพื่อไม่ต้องฝัง root CA ลงบอร์ด
  // งานจริงต้องใช้ tls.setCACert(root_ca) เสมอ มิฉะนั้นถูกดักกลางทางได้
  tls.setInsecure();
  tls.setHandshakeTimeout(15);                 // ค่าเดิมของไลบรารีคือ 120 วินาที นานเกินไปเมื่อเน็ตหลุด

  HTTPClient http;
  // https:// ใช้ tls (เครื่องแม่ข่ายบนอินเทอร์เน็ต)  http:// ใช้ client ธรรมดา (Ollama ในวง LAN ของตัวเอง)
  // ถ้าใช้ tls กับ http:// บอร์ดจะพยายามจับมือ TLS กับพอร์ตที่ไม่ได้เข้ารหัสแล้วล้มทุกครั้ง
  bool useTls = strncmp(AI_URL, "https://", 8) == 0;
  bool begun  = useTls ? http.begin(tls, AI_URL) : http.begin(aiPlain, AI_URL);
  if (!begun) { aiReply = "http begin failed"; return false; }
  http.setTimeout(25000);                      // โมเดลอาจใช้เวลาหลายวินาที บวกเวลารอคิว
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
    // ใส่ค่าเริ่มต้นไว้ เพราะถ้าคำตอบไม่มีช่องนี้จะได้ตัวชี้ว่าง
    const char* content = res["message"]["content"] | "";
    aiReply = content;
    aiReply.trim();
    if (aiReply.length() == 0) { aiReply = "empty answer"; return false; }
    Serial.printf("AI: %s\n", aiReply.c_str());
    return true;
  }

  if (code == 401) {
    aiReply = "401 bad api key";
  } else if (code == 429) {
    // ประตูหน้าคิดคิวอยู่ ให้รอตามที่เซิร์ฟเวอร์บอก แล้วค่อยถามใหม่
    String wait = http.header("Retry-After");
    aiReply = "429 busy, wait " + (wait.length() ? wait : String("?")) + "s";
    waitSec = wait.toInt() > 0 ? wait.toInt() : 10;
  } else if (code > 0) {
    aiReply = "http " + String(code);
    if (code >= 500) waitSec = 5;              // ฝั่งเซิร์ฟเวอร์สะดุดชั่วคราว ถามใหม่ได้
  } else {
    aiReply = "conn fail " + String(code);     // เน็ตหลุดช่วงสั้น ถามใหม่ได้
    waitSec = 5;
  }
  Serial.printf("AI error: %s\n", aiReply.c_str());
  http.end();
  return false;
}

// งานเบื้องหลัง ถาม AI แล้วถามซ้ำเองเมื่อคิวเต็มหรือเน็ตหลุดช่วงสั้น
void aiTask(void*) {
  aiOk = false;
  for (int i = 1; i <= AI_TRIES; i++) {
    int waitSec;
    aiOk = askAI(waitSec);
    if (aiOk || waitSec == 0 || i == AI_TRIES) break;
    // บวกเวลาสุ่ม 0-5 วินาที ไม่ให้ทั้งห้องที่ได้ 429 พร้อมกันกลับมาถามพร้อมกันอีก
    uint32_t ms = waitSec * 1000UL + esp_random() % 5000;
    Serial.printf("ครั้งที่ %d ไม่สำเร็จ ถามใหม่ใน %u ms\n", i, (unsigned)ms);
    vTaskDelay(pdMS_TO_TICKS(ms));
  }
  aiState = AI_DONE;                           // ต้องเป็นบรรทัดสุดท้ายก่อนจบงาน
  vTaskDelete(NULL);
}

void mqttPublishAI() {
  if (!mqtt.connected()) return;
  StaticJsonDocument<384> doc;
  doc["id"]       = DEVICE_ID;
  doc["level"]    = round(level * 10) / 10.0;
  doc["setpoint"] = round(setpoint * 10) / 10.0;
  doc["out"]      = outState ? 1 : 0;
  doc["advice"]   = aiText;
  char buf[384];
  size_t n = serializeJson(doc, buf);
  // ระบุชนิด uint8_t* ให้ชัด มิฉะนั้นตัวแปลภาษาเลือกแบบที่อาร์กิวเมนต์ที่สามคือ retain
  mqtt.publish(topicAI, (const uint8_t*)buf, n);
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\nLab 3.5 - ESP32 ถาม AI agent");

  allOutputsOff();
  pinMode(PIN_OUT, OUTPUT);
  pinMode(PIN_ASK, INPUT);        // สวิตช์บนแผงเป็น active HIGH
  digitalWrite(PIN_OUT, LOW);
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_LEVEL, ADC_11db);
  analogSetPinAttenuation(PIN_SETPT, ADC_11db);

  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();

  snprintf(topicAI,        sizeof(topicAI),        "iot/%s/%s/ai",        SITE, DEVICE_ID);
  snprintf(topicTelemetry, sizeof(topicTelemetry), "iot/%s/%s/telemetry", SITE, DEVICE_ID);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("WiFi ");
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) { Serial.print("."); delay(400); }
  Serial.println(WiFi.localIP());

  mqtt.setServer(MQTT_HOST, 1883);
  mqtt.setBufferSize(512);
  mqtt.setKeepAlive(30);
  mqtt.setSocketTimeout(3);       // broker ไม่ตอบใน 3 วินาทีให้เลิกรอ
  mqtt.connect(DEVICE_ID, MQTT_USER, MQTT_PASS);
}

void loop() {
  readInputs();
  decideLocal();              // การควบคุมเดินก่อนเสมอ ไม่รอ AI

  // ต่อ broker ใหม่อย่างมากทุก 5 วินาที ช่วงที่กำลังต่อ ลูปอาจหยุดได้ไม่กี่วินาที
  if (!mqtt.connected() && WiFi.status() == WL_CONNECTED && millis() - lastMqttTry > 5000) {
    lastMqttTry = millis();
    mqtt.connect(DEVICE_ID, MQTT_USER, MQTT_PASS);
  }
  mqtt.loop();

  // กด SW1 เพื่อถาม AI หนึ่งครั้ง จำกัดไม่ให้ถี่กว่าทุก 5 วินาที
  // เพราะ GPU มีเครื่องเดียวและทั้งห้องใช้ร่วมกัน
  if (digitalRead(PIN_ASK) == HIGH && aiState == AI_IDLE && millis() - lastAsk > 5000) {
    lastAsk = millis();
    aiText  = "thinking...";
    aiState = AI_BUSY;
    // กองซ้อน 12 กิโลไบต์ เพราะการเข้ารหัส TLS ใช้หน่วยความจำมาก
    if (xTaskCreatePinnedToCore(aiTask, "ai", 12288, NULL, 1, NULL, 0) != pdPASS) {
      aiText  = "no memory";
      aiState = AI_IDLE;
    }
  }

  // งานเบื้องหลังเสร็จแล้ว รับคำตอบมาแสดงและส่งขึ้น broker
  if (aiState == AI_DONE) {
    aiText = aiReply;
    bool ok = aiOk;
    Serial.printf("ใช้เวลา %lu ms\n", millis() - lastAsk);
    aiState = AI_IDLE;
    if (ok) mqttPublishAI();
  }

  if (millis() - lastScreen >= 500) {     // จอ LCD วาดครบสี่บรรทัดใช้เวลาหลายสิบมิลลิวินาที
    lastScreen = millis();
    showScreen(WiFi.status() == WL_CONNECTED ? "NET" : "---");
  }
}

// สิ่งที่ต้องสังเกตและบันทึกลงใบงาน
// 1) กด SW1 แล้วจับเวลาว่ากี่มิลลิวินาทีจึงได้คำตอบ ลองตอนที่เพื่อนกดพร้อมกันทั้งห้องด้วย
// 2) แก้ AI_KEY ให้ผิดหนึ่งตัวอักษร แล้วดูว่าได้รหัส 401 จริงหรือไม่
// 3) ตั้ง P1 ให้สูงกว่า P2 มากๆ แล้วอ่านคำตอบของ AI ว่าตรงกับความจริงหรือไม่
// 4) ให้บอร์ดคำนวณผลเทียบเองแล้วบอก AI ไปเลย แก้ประโยคแรกของ prompt เป็น
//      "Tank level %.0f%%, target %.0f%% (level is %.0f%% %s target), pump is %s. "
//    และเพิ่มค่าต่อจาก setpoint สองตัว คือ
//      fabs(level - setpoint), level >= setpoint ? "ABOVE" : "BELOW"
//    แล้วถามซ้ำ เทียบกับข้อ 3 จะเห็นว่าคำนวณด้วยโค้ดแล้วให้ AI เรียบเรียง เชื่อถือได้กว่า
// 5) ระหว่างรอคำตอบ หมุน P1 ข้ามค่าตั้ง แล้วดูว่า Do23 ยังเปลี่ยนทันทีหรือไม่
//
// บทเรียนสำคัญที่สุดของปฏิบัติการนี้
//   โมเดลขนาดเล็กตอบผิดได้บ่อย ในการทดสอบก่อนทำหลักสูตรนี้ โมเดลเคยตอบว่า
//   "ระดับต่ำกว่าเป้าหมาย" ทั้งที่ค่าจริงสูงกว่าเป้าหมาย
//   วัดแล้ว qwen3:1.7b ตัดสินเปิดปิดปั๊มถูกเพียง 10 ใน 20 กรณี จึงยังให้สั่งงานเองไม่ได้
//   ปฏิบัติการนี้จึงให้ decideLocal() ซึ่งเป็นตรรกะที่พิสูจน์ได้เป็นผู้ตัดสินใจ และ AI เป็นผู้อธิบาย
//   หัวข้อ 4 (12_final_tank.cpp) จะให้ AI ตัดสินใจสั่งปั๊มจริง ด้วยโมเดลที่วัดแล้วว่าแม่น
//   คำตอบแบบ JSON ที่โค้ดตรวจได้ และรั้วความปลอดภัยที่ AI ข้ามไม่ได้

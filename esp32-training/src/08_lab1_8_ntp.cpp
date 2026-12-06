// Lab 1.8 - ตั้งนาฬิกาจากเครือข่ายด้วย NTP (30 นาที)
// ต่อยอดจาก Lab 1.7 ต้องเชื่อมต่อ WiFi ได้ก่อน
//
// ทำไมต้องมี  ESP32 ไม่มีนาฬิกาสำรองแบตเตอรี่ ถอดไฟแล้วเวลาหาย
//             ข้อมูลที่ส่งขึ้น MQTT พรุ่งนี้จะประทับเวลาที่ฝั่ง Node-RED เป็นหลัก
//             แต่ถ้าอุปกรณ์ต้องเก็บบันทึกเองตอนเครือข่ายหลุด ต้องรู้เวลาจริง
//
// PlatformIO: environment ชื่อ lab1_8
//   คอมไพล์และอัปโหลด   pio run -e lab1_8 -t upload
//   เปิดหน้าต่างอนุกรม   pio device monitor
//
// ไฟล์นี้เป็น .cpp ไม่ใช่ .ino จึงต้อง include Arduino.h เอง
// และต้องนิยามฟังก์ชันก่อนบรรทัดที่เรียกใช้เสมอ

#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

const char* WIFI_SSID = "YOUR_WIFI_SSID";       // ชื่อ Wi-Fi 2.4 GHz ของตัวเอง
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";   // รหัส Wi-Fi ของตัวเอง

const char* NTP1 = "pool.ntp.org";
const char* NTP2 = "time.navy.mi.th";      // เครื่องแม่ข่ายเวลามาตรฐานของไทย
const long  GMT_OFFSET_SEC = 7 * 3600;     // ไทยอยู่ UTC+7
const int   DST_OFFSET_SEC = 0;

LiquidCrystal_I2C lcd(0x27, 20, 4);
unsigned long lastPrint = 0;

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

void setup() {
  Serial.begin(115200);
  allOutputsOff();
  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();
  lcdLine(0, "Lab 1.8  NTP clock");

  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("WiFi ");
  while (WiFi.status() != WL_CONNECTED) { Serial.print("."); delay(400); }
  Serial.println(WiFi.localIP());

  configTime(GMT_OFFSET_SEC, DST_OFFSET_SEC, NTP1, NTP2);

  struct tm t;
  if (getLocalTime(&t, 10000)) {           // รอนานที่สุด 10 วินาที แล้วไปต่อ ไม่ค้างรอ
    Serial.println("ตั้งเวลาสำเร็จ");
  } else {
    Serial.println("ตั้งเวลาไม่สำเร็จ ตรวจว่าเครือข่ายออกอินเทอร์เน็ตได้จริงหรือไม่");
  }
}

void loop() {
  if (millis() - lastPrint < 1000) return;
  lastPrint = millis();

  struct tm t;
  if (!getLocalTime(&t)) return;

  char date[16], clk[16];
  strftime(date, sizeof(date), "%d/%m/%Y", &t);
  strftime(clk,  sizeof(clk),  "%H:%M:%S", &t);
  Serial.printf("%s %s\n", date, clk);

  lcdLine(1, "DATE  %s", date);
  lcdLine(2, "TIME  %s", clk);
  lcdLine(3, "up %lu s", millis() / 1000);
}

// ข้อสังเกตสำหรับวิทยากร
//   ถ้าจุดเชื่อมต่อของห้องอบรมไม่ได้ต่อออกอินเทอร์เน็ต lab นี้จะล้มเหลวทั้งห้อง
//   หลักสูตรนี้ต้องใช้อินเทอร์เน็ตอยู่แล้ว (broker อยู่บนเซิร์ฟเวอร์ภายนอก)
//   ถ้าห้องไม่มีอินเทอร์เน็ต ให้ต่อจุดกระจายสัญญาณเข้า hotspot มือถือแทน
//
// แบบฝึก
// 1) กดปุ่ม RESET บนบอร์ด แล้วจับเวลาว่ากี่วินาทีจึงได้เวลาที่ถูกต้องกลับมา
// 2) ถ้าตัด configTime ออก เวลาที่ได้จะเริ่มนับจากปีอะไร เพราะเหตุใด

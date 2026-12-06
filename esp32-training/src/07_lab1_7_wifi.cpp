// Lab 1.7 - เชื่อมต่อ WiFi และต่อใหม่อัตโนมัติเมื่อหลุด (45 นาที)
//
// การเตรียมแผง  ต่อจัมเปอร์ J-LCD OLED ไว้ เพื่อแสดงสถานะบนจอ LCD
// ทดสอบโดยให้วิทยากรปิดจุดเชื่อมต่อจริงประมาณ 30 วินาที แล้วเปิดกลับ
// บอร์ดต้องกลับมาเองโดยไม่ต้องกดปุ่ม RESET
//
// PlatformIO: environment ชื่อ lab1_7
//   คอมไพล์และอัปโหลด   pio run -e lab1_7 -t upload
//   เปิดหน้าต่างอนุกรม   pio device monitor
//
// ไฟล์นี้เป็น .cpp ไม่ใช่ .ino จึงต้อง include Arduino.h เอง
// และต้องนิยามฟังก์ชันก่อนบรรทัดที่เรียกใช้เสมอ

#include <Arduino.h>
#include <WiFi.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

const char* WIFI_SSID = "YOUR_WIFI_SSID";       // ชื่อ Wi-Fi 2.4 GHz ของตัวเอง
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";   // รหัส Wi-Fi ของตัวเอง

LiquidCrystal_I2C lcd(0x27, 20, 4);
const int DO23 = 23;      // LED บนแผง ใช้แสดงว่าออนไลน์อยู่

unsigned long lastCheck  = 0;
unsigned long lastReport = 0;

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

void showStatus(const char* state, const char* detail) {
  lcdLine(0, "WiFi STATUS");
  lcdLine(1, "%s", state);
  lcdLine(2, "%s", detail);
}

void wifiConnect() {
  Serial.printf("กำลังเชื่อม %s ", WIFI_SSID);
  showStatus("CONNECT", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
    Serial.print(".");
    delay(400);
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    digitalWrite(DO23, HIGH);
    Serial.printf("สำเร็จ  IP = %s  MAC = %s  RSSI = %d dBm\n",
                  WiFi.localIP().toString().c_str(),
                  WiFi.macAddress().c_str(),
                  WiFi.RSSI());
    showStatus("ONLINE", WiFi.localIP().toString().c_str());
  } else {
    digitalWrite(DO23, LOW);
    Serial.println("ไม่สำเร็จ จะลองใหม่ในอีก 5 วินาที");
    showStatus("OFFLINE", "retry in 5 s");
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  allOutputsOff();

  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();

  Serial.println("\nLab 1.7 - WiFi");
  wifiConnect();
}

void loop() {
  // ส่วนที่ทำให้บอร์ดทนทาน ตรวจสถานะเป็นระยะโดยไม่บล็อกโปรแกรม
  if (millis() - lastCheck >= 5000) {
    lastCheck = millis();
    if (WiFi.status() != WL_CONNECTED) {
      digitalWrite(DO23, LOW);
      Serial.println("WiFi หลุด กำลังต่อใหม่");
      WiFi.disconnect();       // ต้องล้างสถานะเดิมก่อน ไม่งั้นวงจรอาจค้างกึ่งกลาง
      wifiConnect();
    }
  }

  if (millis() - lastReport >= 3000 && WiFi.status() == WL_CONNECTED) {
    lastReport = millis();
    Serial.printf("online  RSSI = %d dBm  uptime = %lu s\n",
                  WiFi.RSSI(), millis() / 1000);
    lcdLine(3, "RSSI %d  up %lus", WiFi.RSSI(), millis() / 1000);
  }
}

// คำถามท้าย lab
// 1) RSSI -50 กับ -85 dBm ต่างกันอย่างไรในทางปฏิบัติ
// 2) ทำไมต้อง WiFi.disconnect() ก่อนเรียก begin() ใหม่
// 3) หลังวิทยากรปิดจุดเชื่อมต่อ บอร์ดใช้เวลากี่วินาทีจึงรู้ตัวว่าหลุด
//    และใช้เวลาอีกกี่วินาทีจึงกลับมาออนไลน์หลังเปิดกลับ
// 4) ถ้าเปลี่ยนช่วงตรวจจาก 5000 เป็น 500 ms จะดีขึ้นจริงหรือไม่ เพราะเหตุใด

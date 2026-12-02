// Lab 1.5 - แสดงผลที่หน้างานด้วยจอ LCD 20x4 (40 นาที)
//
// การเตรียมแผง
//   - จัมเปอร์ J-LCD OLED On-Off ต่อชิดซ้ายมือ เพื่อจ่ายไฟ 5V ให้จอ
//   - จอใช้บัส I2C  SDA = GPIO21  SCL = GPIO22  ที่อยู่ 0x27 (บางล็อตเป็น 0x3F)
//
// ไลบรารีที่ต้องมี
//   LiquidCrystal I2C  (ตรึงรุ่นไว้ใน platformio.ini แล้ว)
//
// ทำไมต้องมี lab นี้
//   ระบบ IoT ที่ดีต้องอ่านค่าได้ที่หน้างานด้วย ไม่ใช่ดูได้เฉพาะบนแดชบอร์ด
//   เพราะเวลาเครือข่ายล่ม คนที่ยืนอยู่หน้าตู้ต้องยังรู้ว่าเกิดอะไรขึ้น
//   จอนี้คือ "จอหน้าตู้" ของโจทย์ตั้ง ใช้ต่อไปจนจบหลักสูตร
//
// PlatformIO: environment ชื่อ lab1_5
//   คอมไพล์และอัปโหลด   pio run -e lab1_5 -t upload
//   เปิดหน้าต่างอนุกรม   pio device monitor
//
// ไฟล์นี้เป็น .cpp ไม่ใช่ .ino จึงต้อง include Arduino.h เอง
// และต้องนิยามฟังก์ชันก่อนบรรทัดที่เรียกใช้เสมอ

#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

const uint8_t LCD_ADDR = 0x27;            // ถ้าผลสแกนเจอ 0x3F ให้แก้ตรงนี้
LiquidCrystal_I2C lcd(LCD_ADDR, 20, 4);   // 20 ตัวอักษร 4 บรรทัด

const int P1 = 36, P2 = 39;
unsigned long lastUpdate = 0;

// ปิด Do ทั้งแปดช่องของแผงก่อนเริ่มงาน
// ขาที่ไม่ได้กำหนดจะลอย หลอดบนแผงจึงติดเองได้ ส่วน Do0 กับ Do5 มีตัวต้านทานดึงขึ้นตอนบูต จะติดค้าง
void allOutputsOff() {
  const int DO[] = {23, 19, 18, 5, 17, 16, 4, 0};
  for (int pin : DO) { pinMode(pin, OUTPUT); digitalWrite(pin, LOW); }
}

// เขียนหนึ่งบรรทัดเต็มยี่สิบช่อง แล้วเติมช่องว่างทับตัวอักษรเก่าที่เหลืออยู่
// ไม่ใช้ lcd.clear() เพราะช้าและทำให้จอกะพริบทุกครั้งที่วาดใหม่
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

void scanI2C() {
  Serial.println("สแกนบัส I2C ...");
  for (byte addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.printf("  พบอุปกรณ์ที่ 0x%02X\n", addr);
    }
  }
}

void setup() {
  Serial.begin(115200);
  allOutputsOff();
  Wire.begin(21, 22);
  scanI2C();                                  // ทำก่อนเสมอ จะได้รู้ที่อยู่จริงของจอ

  // lcd.init() ไม่บอกว่ามีจออยู่จริงหรือไม่ จึงต้องถามบนบัสเองว่ามีอุปกรณ์ตอบที่อยู่นี้หรือไม่
  Wire.beginTransmission(LCD_ADDR);
  if (Wire.endTransmission() != 0) {
    Serial.printf("ไม่พบจอ LCD ที่ 0x%02X ตรวจจัมเปอร์ J-LCD OLED หรือแก้ LCD_ADDR ตามผลสแกน\n", LCD_ADDR);
  }
  lcd.init();
  lcd.backlight();
  lcdLine(0, "Lab 1.5  LCD 20x4");

  analogReadResolution(12);
  analogSetPinAttenuation(P1, ADC_11db);
  analogSetPinAttenuation(P2, ADC_11db);
}

void loop() {
  if (millis() - lastUpdate < 300) return;    // จอ I2C ช้า อย่าวาดถี่กว่านี้
  lastUpdate = millis();

  float v1 = analogRead(P1) * 3.3f / 4095.0f;
  float v2 = analogRead(P2) * 3.3f / 4095.0f;
  int level = (int)(v1 / 3.3f * 100.0f);      // แปลงเป็นร้อยละ ใช้เป็นระดับน้ำ
  int setp  = (int)(v2 / 3.3f * 100.0f);      // แปลงเป็นร้อยละ ใช้เป็นค่าตั้ง

  lcdLine(1, "LEVEL %3d%%  SET %3d%%", level, setp);
  lcdLine(2, "P1 %4.2fV  P2 %4.2fV", v1, v2);
  lcdLine(3, "STATE %s", level >= setp ? "HIGH" : "LOW");
}

// แบบฝึกท้าย lab
// 1) ผลการสแกน I2C พบอุปกรณ์กี่ตัว ที่อยู่เท่าไรบ้าง จดลงใบงาน
// 2) ถอดจัมเปอร์ J-LCD OLED ออกแล้วรันใหม่ ผลการสแกนเปลี่ยนไปอย่างไร
// 3) ลดเวลาอัปเดตจาก 300 ms เหลือ 10 ms แล้วสังเกตว่าโปรแกรมช้าลงอย่างไร
//    อธิบายว่าทำไมจอ I2C จึงเป็นภาระของโปรแกรม
// 4) เปลี่ยน lcdLine() ให้เรียก lcd.clear() ก่อนวาดทุกครั้ง แล้วดูว่าจอเป็นอย่างไร
//    อธิบายว่าทำไมการเขียนทับด้วยช่องว่างจึงดีกว่า

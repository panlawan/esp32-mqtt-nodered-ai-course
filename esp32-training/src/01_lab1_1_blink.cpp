// Lab 1.1 - Blink และ Serial Monitor บนชุดทดลอง IOXESP32+ (25 นาที)
// เป้าหมาย: ยืนยันว่าอัปโหลดลงบอร์ดได้ และ Serial Monitor ทำงาน
//
// การตั้งค่า Arduino IDE
//   Board        : ESP32 Dev Module  (IOXESP32+ ใช้ ESP32-WROOM-32E)
//   Upload Speed : 921600 (ถ้าหลุดให้ลด 115200)
//   Port         : พอร์ตที่ขึ้นใหม่ตอนเสียบสาย USB-C  ชิปแปลงคือ CP2102N
//
// การเตรียมแผง
//   1. เสียบอะแดปเตอร์ 12V แล้วเปิดสวิตช์ ON-OFF
//   2. ไม่ต้องต่อสายจัมเปอร์ใดๆ LED ของ Do23 อยู่บนแผงแล้ว
//
// PlatformIO: environment ชื่อ lab1_1
//   คอมไพล์และอัปโหลด   pio run -e lab1_1 -t upload
//   เปิดหน้าต่างอนุกรม   pio device monitor
//
// ไฟล์นี้เป็น .cpp ไม่ใช่ .ino จึงต้อง include Arduino.h เอง
// และต้องนิยามฟังก์ชันก่อนบรรทัดที่เรียกใช้เสมอ

#include <Arduino.h>
const int DO23 = 23;   // เอาต์พุตดิจิทัลตัวแรกบนแผง มี LED แสดงสถานะในตัว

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
  Serial.println();
  Serial.println("Lab 1.1 started");
  Serial.printf("chip model : %s\n", ESP.getChipModel());
  Serial.printf("cores      : %d\n", ESP.getChipCores());
  Serial.printf("flash size : %u MB\n", ESP.getFlashChipSize() / (1024 * 1024));
  Serial.printf("free heap  : %u bytes\n", ESP.getFreeHeap());

  pinMode(DO23, OUTPUT);
}

void loop() {
  digitalWrite(DO23, HIGH);
  Serial.println("Do23 = HIGH");
  delay(500);
  digitalWrite(DO23, LOW);
  Serial.println("Do23 = LOW");
  delay(500);
}

// คำถามท้าย lab
// 1) LED ที่กะพริบอยู่ตรงไหนบนแผง และเทอร์มินอล Do23 ที่ CON2 วัดแรงดันได้เท่าไร
//    ลองเลื่อนจัมเปอร์ JVo ไปที่ 5V แล้ววัดใหม่ ค่าเปลี่ยนไปอย่างไร
// 2) flash size ที่อ่านได้ตรงกับสเปก 4 MB หรือไม่
// 3) เปลี่ยน delay เป็น 50 ms แล้วสังเกตว่าตายังแยกการกะพริบออกหรือไม่

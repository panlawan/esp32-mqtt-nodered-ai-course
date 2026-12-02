// Lab 1.6 - สำรวจเครือข่ายรอบตัวก่อนเชื่อมต่อ (25 นาที)
// ไม่ต้องต่ออะไรเพิ่ม ใช้แผงตามที่เป็นอยู่
//
// จุดประสงค์ ให้เห็นว่า ESP32 มองเห็นเฉพาะย่าน 2.4 GHz
//            และให้แต่ละคนจดค่าความแรงสัญญาณที่โต๊ะตัวเองไว้
//            เป็นข้อมูลอ้างอิงเวลาเกิดปัญหาข้อมูลขาดหายในวันถัดไป
//
// PlatformIO: environment ชื่อ lab1_6
//   คอมไพล์และอัปโหลด   pio run -e lab1_6 -t upload
//   เปิดหน้าต่างอนุกรม   pio device monitor
//
// ไฟล์นี้เป็น .cpp ไม่ใช่ .ino จึงต้อง include Arduino.h เอง
// และต้องนิยามฟังก์ชันก่อนบรรทัดที่เรียกใช้เสมอ

#include <Arduino.h>
#include <WiFi.h>

// ปิด Do ทั้งแปดช่องของแผงก่อนเริ่มงาน
// ขาที่ไม่ได้กำหนดจะลอย หลอดบนแผงจึงติดเองได้ ส่วน Do0 กับ Do5 มีตัวต้านทานดึงขึ้นตอนบูต จะติดค้าง
void allOutputsOff() {
  const int DO[] = {23, 19, 18, 5, 17, 16, 4, 0};
  for (int pin : DO) { pinMode(pin, OUTPUT); digitalWrite(pin, LOW); }
}

void setup() {
  Serial.begin(115200);
  allOutputsOff();
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(100);
  Serial.println("\nLab 1.6 - WiFi scan");
}

void loop() {
  Serial.println("กำลังสแกน ...");
  int n = WiFi.scanNetworks();

  if (n == 0) {
    Serial.println("ไม่พบเครือข่าย");
  } else {
    Serial.printf("พบ %d เครือข่าย\n", n);
    Serial.println("  #  RSSI  CH  ENC   SSID");
    for (int i = 0; i < n; i++) {
      Serial.printf("%3d %5d %3d  %-4s  %s\n",
                    i + 1,
                    WiFi.RSSI(i),
                    WiFi.channel(i),
                    WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? "open" : "lock",
                    WiFi.SSID(i).c_str());
    }
  }
  WiFi.scanDelete();
  delay(8000);
}

// ตอบในใบงาน
// 1) SSID ของห้องอบรมอยู่ช่องสัญญาณที่เท่าไร
// 2) RSSI ที่โต๊ะของท่านเท่าไร แล้วถ้าเดินไปมุมห้องเปลี่ยนเป็นเท่าไร
// 3) ทำไมจึงไม่เห็นเครือข่าย 5 GHz ที่โน้ตบุ๊กเห็น
// 4) มีเครือข่ายที่ใช้ช่องสัญญาณเดียวกับห้องอบรมกี่เครือข่าย จะกระทบอะไรหรือไม่

// Lab 1.2 - สวิตช์ SW1-SW6 และการกำจัดสัญญาณเด้ง (45 นาที)
//
// การเตรียมแผง
//   - จัมเปอร์ Jswitch x6 ต่อชิดด้านล่าง เพื่อให้ SW1-SW6 ต่อเข้า GPIO
//     (ถ้าต่อชิดด้านบน GPIO จะไปออกที่ CON5 แทน แล้วกดสวิตช์จะไม่มีผล)
//
// จุดที่ต่างจากตำรา Arduino ทั่วไป
//   ตำราส่วนใหญ่ต่อปุ่มลง GND แล้วใช้ INPUT_PULLUP ทำให้ "กด = LOW"
//   แต่แผงชุดทดลองนี้มีวงจรของตัวเอง สวิตช์เป็นแบบ active HIGH คือ "กด = HIGH"
//   และ SW3 กับ SW4 อยู่ที่ GPIO34/35 ซึ่งไม่มีวงจรดึงภายในเลย
//   จึงต้องใช้ INPUT ธรรมดาทั้งหมด ห้ามใช้ INPUT_PULLUP
//
// PlatformIO: environment ชื่อ lab1_2
//   คอมไพล์และอัปโหลด   pio run -e lab1_2 -t upload
//   เปิดหน้าต่างอนุกรม   pio device monitor
//
// ไฟล์นี้เป็น .cpp ไม่ใช่ .ino จึงต้อง include Arduino.h เอง
// และต้องนิยามฟังก์ชันก่อนบรรทัดที่เรียกใช้เสมอ

#include <Arduino.h>
const int SW_PIN[6]  = {15, 2, 34, 35, 32, 33};   // SW1..SW6
const int DO_PIN[6]  = {23, 19, 18, 5, 17, 16};   // Do23..Do16 ใช้แสดงผลคู่กัน
const unsigned long DEBOUNCE_MS = 50;

int  lastReading[6] = {LOW, LOW, LOW, LOW, LOW, LOW};
int  stableState[6] = {LOW, LOW, LOW, LOW, LOW, LOW};
unsigned long lastChange[6] = {0};
bool outState[6]    = {false};
long pressCount[6]  = {0};

// ปิด Do ทั้งแปดช่องของแผงก่อนเริ่มงาน
// ขาที่ไม่ได้กำหนดจะลอย หลอดบนแผงจึงติดเองได้ ส่วน Do0 กับ Do5 มีตัวต้านทานดึงขึ้นตอนบูต จะติดค้าง
void allOutputsOff() {
  const int DO[] = {23, 19, 18, 5, 17, 16, 4, 0};
  for (int pin : DO) { pinMode(pin, OUTPUT); digitalWrite(pin, LOW); }
}

void setup() {
  Serial.begin(115200);
  allOutputsOff();
  for (int i = 0; i < 6; i++) {
    pinMode(SW_PIN[i], INPUT);        // ห้ามใช้ INPUT_PULLUP กับแผงนี้
    pinMode(DO_PIN[i], OUTPUT);
    digitalWrite(DO_PIN[i], LOW);
  }
  Serial.println("Lab 1.2 - กด SW1 ถึง SW6 เพื่อสลับ Do ที่คู่กัน");
}

void loop() {
  for (int i = 0; i < 6; i++) {
    int reading = digitalRead(SW_PIN[i]);

    // ขั้นที่ 1 ค่าดิบเปลี่ยนเมื่อไร เริ่มจับเวลาใหม่
    if (reading != lastReading[i]) {
      lastChange[i] = millis();
      lastReading[i] = reading;
    }

    // ขั้นที่ 2 ค่านิ่งครบเวลาแล้วจึงถือว่าเปลี่ยนจริง
    if (millis() - lastChange[i] > DEBOUNCE_MS && reading != stableState[i]) {
      stableState[i] = reading;

      if (stableState[i] == HIGH) {   // ขอบขาขึ้น = จังหวะที่กดลงไป
        outState[i] = !outState[i];
        pressCount[i]++;
        digitalWrite(DO_PIN[i], outState[i] ? HIGH : LOW);
        Serial.printf("SW%d กดครั้งที่ %ld -> Do%d = %s\n",
                      i + 1, pressCount[i], DO_PIN[i],
                      outState[i] ? "ON" : "OFF");
      }
    }
  }
}

// แบบฝึกท้าย lab
// 1) ตั้ง DEBOUNCE_MS เป็น 0 แล้วกด SW1 เร็วๆ สิบครั้ง นับได้กี่ครั้ง แล้วตั้งกลับ 50 ทดลองซ้ำ
// 2) เปลี่ยน pinMode ของ SW1 เป็น INPUT_PULLUP แล้วสังเกตว่าเกิดอะไรขึ้น อธิบายเหตุผล
// 3) ลองทำแบบเดียวกันกับ SW3 (GPIO34) ผลต่างจาก SW1 อย่างไร เพราะเหตุใด
// 4) เลื่อนจัมเปอร์ Jswitch ไปชิดด้านบน แล้วดูว่าสวิตช์ยังทำงานหรือไม่

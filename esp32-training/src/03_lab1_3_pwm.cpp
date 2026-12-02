// Lab 1.3 - PWM และการวัดด้วยออสซิลโลสโคป (40 นาที)
//
// การเตรียมแผง
//   - จัมเปอร์ JVo ตั้งไว้ที่ 3.3V ก่อน (ปลอดภัยกับสายวัดที่สุด)
//   - ต่อสายวัด BNC-4mm จากออสซิลโลสโคป เข้าเทอร์มินอล Do23 กับ GND ที่ CON2
//   - กด SW1 เพื่อเพิ่มความสว่าง กด SW2 เพื่อลด
//
// lab นี้คือจุดที่ผู้เรียนได้ "เห็น" สัญญาณที่ตัวเองสร้างเป็นครั้งแรก
// ตัวเลข duty ในโปรแกรมกับรูปคลื่นบนจอสโคปต้องตรงกัน
//
// PlatformIO: environment ชื่อ lab1_3
//   คอมไพล์และอัปโหลด   pio run -e lab1_3 -t upload
//   เปิดหน้าต่างอนุกรม   pio device monitor
//
// ไฟล์นี้เป็น .cpp ไม่ใช่ .ino จึงต้อง include Arduino.h เอง
// และต้องนิยามฟังก์ชันก่อนบรรทัดที่เรียกใช้เสมอ

#include <Arduino.h>
const int DO23    = 23;
const int SW_UP   = 15;   // SW1
const int SW_DOWN = 2;    // SW2

const int PWM_CH   = 0;      // ESP32 มีช่อง LEDC 16 ช่อง
const int PWM_FREQ = 1000;   // 1 kHz เพื่อให้อ่านคาบบนสโคปได้ง่าย คือ 1 ms พอดี
const int PWM_RES  = 8;      // 8 บิต -> duty 0 ถึง 255

int duty = 128;
const int STEP = 25;

// อ่านสวิตช์แบบมีขอบ ใช้ได้กับสวิตช์ active HIGH ของแผงนี้
bool pressed(int pin, unsigned long &last) {
  if (digitalRead(pin) == HIGH && millis() - last > 250) {
    last = millis();
    return true;
  }
  return false;
}

// ปิด Do ทั้งแปดช่องของแผงก่อนเริ่มงาน
// ขาที่ไม่ได้กำหนดจะลอย หลอดบนแผงจึงติดเองได้ ส่วน Do0 กับ Do5 มีตัวต้านทานดึงขึ้นตอนบูต จะติดค้าง
void allOutputsOff() {
  const int DO[] = {23, 19, 18, 5, 17, 16, 4, 0};
  for (int pin : DO) { pinMode(pin, OUTPUT); digitalWrite(pin, LOW); }
}

void setup() {
  Serial.begin(115200);
  allOutputsOff();
  pinMode(SW_UP, INPUT);
  pinMode(SW_DOWN, INPUT);

  ledcSetup(PWM_CH, PWM_FREQ, PWM_RES);
  ledcAttachPin(DO23, PWM_CH);
  ledcWrite(PWM_CH, duty);

  Serial.println("Lab 1.3 - PWM  SW1 เพิ่ม  SW2 ลด");
  Serial.printf("freq = %d Hz  คาบ = %.2f ms\n", PWM_FREQ, 1000.0 / PWM_FREQ);
}

void loop() {
  static unsigned long lastUp = 0, lastDown = 0;

  if (pressed(SW_UP, lastUp))     duty = min(255, duty + STEP);
  if (pressed(SW_DOWN, lastDown)) duty = max(0,   duty - STEP);

  static int shown = -1;
  if (duty != shown) {
    shown = duty;
    ledcWrite(PWM_CH, duty);
    // ค่าที่คำนวณไว้ให้เทียบกับที่วัดได้บนสโคป
    Serial.printf("duty = %3d (%5.1f %%)  ความกว้างพัลส์ที่ควรวัดได้ = %.3f ms\n",
                  duty, duty * 100.0 / 255.0,
                  (1000.0 / PWM_FREQ) * duty / 255.0);
  }
}

// การวัดที่ต้องทำและบันทึกลงใบงาน
// 1) ตั้ง duty ที่ประมาณ 50 % แล้ววัดคาบและความกว้างพัลส์บนสโคป
//    เทียบกับตัวเลขที่โปรแกรมพิมพ์ออกมา ต่างกันกี่เปอร์เซ็นต์
// 2) เปลี่ยน PWM_FREQ เป็น 50 Hz แล้วดูทั้งบนสโคปและด้วยตาเปล่า
//    ที่ความถี่เท่าไรจึงเริ่มมองเห็นการกะพริบ
// 3) เปลี่ยน PWM_RES เป็น 10 บิต แล้วแก้ค่าสูงสุดจาก 255 เป็นเท่าไร
// 4) เลื่อนจัมเปอร์ JVo ไปที่ 5V แล้ววัดใหม่ แอมพลิจูดเปลี่ยนไปเท่าไร
//
// ต่อยอด (ถ้าเวลาเหลือ) - เทียบ PWM กับ DAC จริง
//   ต่อสายวัดไปที่ GPIO25 ที่ขั้ว CON4 แล้วเพิ่มโค้ดสองบรรทัดนี้ใน loop
//     dacWrite(25, duty);
//   จะเห็นว่า DAC ให้แรงดันนิ่งจริง ส่วน PWM เป็นพัลส์สลับ ต้องผ่านตัวกรองก่อนจึงจะนิ่ง

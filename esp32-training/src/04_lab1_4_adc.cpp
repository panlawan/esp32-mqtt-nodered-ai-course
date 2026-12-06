// Lab 1.4 - ADC จากโพเทนชิโอมิเตอร์ และกับดัก ADC2 (50 นาที)
//
// การเตรียมแผง
//   - จัมเปอร์ JGPIO36 JGPIO39 JGPIO12 JGPIO13 ต่อชิดฝั่ง P (ไม่ใช่ฝั่ง EXT)
//     เพื่อให้ P1-P4 ต่อเข้า GPIO ตามผัง
//   - จัมเปอร์ Jmeter x4 ต่อไว้ เพื่อจ่ายไฟ 5V ให้มิเตอร์ทั้งสี่ตัว
//
// lab นี้มีสองเป้าหมาย
//   ก) เทียบค่าที่โปรแกรมอ่านได้ กับมิเตอร์ความถูกต้อง 0.1% ที่ติดมากับแผง
//   ข) ให้ผู้เรียน "เจอเอง" ว่า P3 กับ P4 ตายเมื่อเปิด WiFi ซึ่งเป็นกับดักที่หาสาเหตุยากที่สุด
//
// PlatformIO: environment ชื่อ lab1_4
//   คอมไพล์และอัปโหลด   pio run -e lab1_4 -t upload
//   เปิดหน้าต่างอนุกรม   pio device monitor
//
// ไฟล์นี้เป็น .cpp ไม่ใช่ .ino จึงต้อง include Arduino.h เอง
// และต้องนิยามฟังก์ชันก่อนบรรทัดที่เรียกใช้เสมอ

#include <Arduino.h>
#include <WiFi.h>

const char* WIFI_SSID = "YOUR_WIFI_SSID";       // ชื่อ Wi-Fi 2.4 GHz ของตัวเอง
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";   // รหัส Wi-Fi ของตัวเอง

// P1 P2 อยู่กลุ่ม ADC1 ใช้ร่วมกับ WiFi ได้
// P3 P4 อยู่กลุ่ม ADC2 ซึ่งวงจรเดียวกับภาครับส่ง WiFi จึงใช้พร้อมกันไม่ได้
const int POT_PIN[4]  = {36, 39, 12, 13};
const char* POT_NAME[4] = {"P1(36,ADC1)", "P2(39,ADC1)", "P3(12,ADC2)", "P4(13,ADC2)"};

const int N_SAMPLE = 16;
bool wifiOn = false;
unsigned long lastRead = 0;

int readAveraged(int pin, int n) {
  long sum = 0;
  for (int i = 0; i < n; i++) {
    sum += analogRead(pin);
    delayMicroseconds(200);      // รอให้วงจรเก็บประจุภายในคงตัวก่อนอ่านครั้งถัดไป
  }
  return (int)(sum / n);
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
  delay(300);
  analogReadResolution(12);                  // 0 ถึง 4095
  for (int i = 0; i < 4; i++) {
    analogSetPinAttenuation(POT_PIN[i], ADC_11db);   // รับได้ถึงประมาณ 3.3 V
  }

  Serial.println("\nLab 1.4 - ADC");
  Serial.println("ช่วงแรก WiFi ยังปิดอยู่ หมุน P1 ถึง P4 แล้วเทียบกับมิเตอร์บนแผง");
  Serial.println("กด SW1 เมื่อพร้อมเปิด WiFi แล้วสังเกตว่าค่าใดเปลี่ยนไป");
  pinMode(15, INPUT);   // SW1
}

void loop() {
  // กด SW1 เพื่อเปิด WiFi ระหว่างที่ยังอ่านค่าอยู่
  if (!wifiOn && digitalRead(15) == HIGH) {
    wifiOn = true;
    Serial.println("\n>>> กำลังเปิด WiFi <<<\n");
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);
  }

  if (millis() - lastRead >= 500) {
    lastRead = millis();

    Serial.printf("WiFi %-4s | ", wifiOn ? "ON" : "OFF");
    for (int i = 0; i < 4; i++) {
      int raw    = readAveraged(POT_PIN[i], N_SAMPLE);
      float volt = raw * 3.3f / 4095.0f;
      Serial.printf("%s %4d %.2fV  ", POT_NAME[i], raw, volt);
    }
    Serial.println();
  }
}

// สิ่งที่ต้องบันทึกลงใบงาน
// 1) ก่อนเปิด WiFi หมุน P1 ไปที่ประมาณ 1.65 V ตามมิเตอร์ แล้วโปรแกรมอ่านได้เท่าไร
//    ต่างจากมิเตอร์กี่เปอร์เซ็นต์
// 2) หมุน P1 ไปสุดทั้งสองข้าง อ่านได้ 0 พอดีและ 4095 พอดีหรือไม่ เพราะเหตุใด
// 3) หลังกด SW1 เปิด WiFi แล้ว ค่าของ P3 และ P4 กลายเป็นเท่าไร ส่วน P1 P2 เป็นอย่างไร
// 4) จากผลข้อ 3 ถ้าโครงงานของท่านต้องใช้ WiFi ด้วย จะเลือกใช้โพเทนชิโอมิเตอร์ตัวใดได้บ้าง
//
// บทเรียนสำคัญ
//   ADC2 ไม่แจ้งข้อผิดพลาดใดๆ เมื่อใช้ไม่ได้ มันคืนค่าเดิมค้างหรือคืนศูนย์เงียบๆ
//   นี่คือสาเหตุที่กฎ "เปิด WiFi แล้วใช้ได้เฉพาะ GPIO 32 ถึง 39" ต้องจำให้ขึ้นใจ
//   สเปกของบอร์ดเองก็เขียนไว้ว่า ADC 16 ช่อง ใช้งานได้ 8 ช่อง หากใช้ WiFi

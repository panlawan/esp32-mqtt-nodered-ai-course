// แม่แบบค่าลับของ 14_bare_esp32.cpp
// คัดลอกไฟล์นี้เป็น src/secrets.h แล้วแก้ค่า  secrets.h ถูกกันไว้ใน .gitignore จึงไม่หลุดขึ้น git
// ค่า MQTT ดูได้จาก  bash setup.sh show  บน Raspberry Pi
#pragma once
#define WIFI_SSID  "ชื่อ Wi-Fi 2.4 GHz"      // ESP32 ใช้ 5 GHz ไม่ได้
#define WIFI_PASS  "รหัส Wi-Fi"
#define MQTT_HOST  "192.168.1.50"           // ไอพีของ Raspberry Pi
#define MQTT_PORT  1883
#define MQTT_USER  "esp32-07"               // ต้องตรงกับ DEVICE_ID เพราะ ACL อนุญาตเฉพาะ topic ของชื่อตัวเอง
#define MQTT_PASS  "รหัสของ esp32-07"
#define SITE       "lab1"
#define DEVICE_ID  "esp32-07"

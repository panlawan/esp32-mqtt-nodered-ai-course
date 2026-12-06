# การสร้างนวัตกรรมวัดและควบคุมด้วยปัญญาประดิษฐ์ (69-NC-EN-13)

AI-Driven Measurement and Control Innovation
หลักสูตรอบรมระยะสั้น 3 วัน 18 ชั่วโมง มหาวิทยาลัยเทคโนโลยีราชมงคลล้านนา
ESP32 + MQTT + Node-RED + AI

**การอบรมจบแล้ว (ธันวาคม 2569)** เครื่องแม่ข่ายของห้องอบรม (broker.lawan.dev, ai.lawan.dev) และรหัสประจำที่นั่งทั้งหมดถูกยกเลิกแล้ว
ถ้าต้องการสร้างระบบเดียวกันใช้เองตั้งแต่ศูนย์บน Raspberry Pi ให้เริ่มที่ **[คู่มือใน `docs/`](docs/README.md)**
(มีฉบับ PDF ใน `docs/` ด้วย) ครอบคลุม Raspberry Pi, Docker, MQTT, Node-RED, InfluxDB, Grafana, Cloudflare Tunnel, ESP32 และ AI ด้วย Ollama

ทุกปฏิบัติการคือชิ้นส่วนของโจทย์ตั้งเดียวกัน คือ **บ่อพักน้ำพร้อมปั๊มระบาย**
วัดระดับน้ำ เปิดปิดปั๊มด้วยแถบไร้การตอบสนอง ส่งข้อมูลผ่าน MQTT แสดงและสั่งงานบน Node-RED
และให้ AI ตัดสินใจสั่งปั๊มภายใต้รั้วความปลอดภัยของบอร์ด

## โครงสร้าง

| โฟลเดอร์ | เนื้อหา |
|---|---|
| `esp32-training/` | โปรเจกต์ PlatformIO โค้ดใน `src/` เรียงตามใบงาน 01 ถึง 12 เลือก lab ด้วย env ใน `platformio.ini` |
| `nodered/` | `flow_dashboard.json` สำหรับ Lab 3.1-3.3 และ `flow_final.json` ฉบับสมบูรณ์ของโจทย์ตั้ง |
| `handbook/` | คู่มืออบรม PDF และต้นฉบับ XeLaTeX (สร้างใหม่ด้วย `build.sh`) |
| `slides/` | สไลด์สามวันใน `pptx/` และสคริปต์สร้างสไลด์ (python-pptx) |
| `handouts/` | โจทย์ตั้ง ผังจัมเปอร์ กำหนดการ เอกสารเตรียมความพร้อม |
| `docs/` | **คู่มือสร้างระบบเองบน Raspberry Pi ตั้งแต่ติดตั้งจนใช้งานได้จริง** (Markdown และ PDF) |
| `labs/pi-stack/` | ชุดเครื่องแม่ข่ายบน Docker: Mosquitto Node-RED InfluxDB Grafana Cloudflare Tunnel Ollama และบอร์ดจำลอง ติดตั้งด้วย `bash setup.sh` |
| `labs/` | ผังขา ใบงานเสริม MQTT และ Node-RED ชุด broker สำรองในห้อง (Docker) |

## เริ่มต้น

1. ตั้งเครื่องแม่ข่ายบน Raspberry Pi ตาม `docs/` บทที่ 2-4 (`cd labs/pi-stack && bash setup.sh`)
2. ติดตั้ง VS Code และส่วนขยาย PlatformIO แล้วเปิดโฟลเดอร์ `esp32-training/` เลือก env ของ lab ที่ต้องการ
3. lab ที่ใช้เครือข่าย ให้แก้ชื่อ Wi-Fi ไอพีของ Raspberry Pi และรหัส MQTT จาก `bash setup.sh show`
4. อัปโหลดที่ความเร็ว 115200 (ตั้งไว้ใน `platformio.ini` แล้ว)

## ความปลอดภัย

ปั๊มในโจทย์ใช้หลอดบนแผงชุดทดลองแทน ห้ามนำรีเลย์ไปต่อกับไฟบ้าน 220 โวลต์ระหว่างการอบรม

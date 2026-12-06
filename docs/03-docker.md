# บทที่ 3 ติดตั้ง Docker และ Docker Compose

## 3.1 ทำไมใช้ Docker

ถ้าติดตั้ง Mosquitto Node-RED InfluxDB Grafana ลงเครื่องตรงๆ ทีละตัว จะเจอปัญหารุ่น Node.js ไม่ตรง ไฟล์ตั้งค่ากระจาย และถอนการติดตั้งยาก
Docker บรรจุแต่ละบริการพร้อมทุกอย่างที่มันต้องใช้ไว้ในคอนเทนเนอร์ของตัวเอง
ไฟล์ `docker-compose.yml` ไฟล์เดียวบอกว่าระบบมีอะไรบ้าง ตั้งค่าอย่างไร ต่อกันอย่างไร ย้ายไป Pi ตัวใหม่ก็คัดลอกโฟลเดอร์ไปแล้วสั่งคำสั่งเดียว

| คำ | ความหมาย |
|---|---|
| image | แม่แบบของโปรแกรม เช่น `eclipse-mosquitto:2.0.23` ดาวน์โหลดครั้งเดียว |
| container | ตัวที่กำลังรันจริงจาก image หนึ่งตัว |
| volume | ที่เก็บข้อมูลถาวรนอกคอนเทนเนอร์ ลบคอนเทนเนอร์แล้วข้อมูลไม่หาย |
| compose | เครื่องมือรันหลายคอนเทนเนอร์พร้อมกันจากไฟล์ `docker-compose.yml` |

## 3.2 ติดตั้ง

SSH เข้า Pi แล้วสั่ง

```bash
curl -fsSL https://get.docker.com -o get-docker.sh
sudo sh get-docker.sh
sudo usermod -aG docker $USER     # ให้ผู้ใช้ pi สั่ง docker ได้โดยไม่ต้อง sudo
exit                              # ออกแล้ว SSH เข้าใหม่ สิทธิ์กลุ่มจึงมีผล
```

สคริปต์ `get-docker.sh` เป็นสคริปต์ทางการของ Docker ติดตั้ง Docker Engine และปลั๊กอิน Compose ให้ครบ
ถ้าต้องการอ่านก่อนรัน ให้เปิดไฟล์ด้วย `less get-docker.sh`

## 3.3 ตรวจสอบ

```bash
docker run --rm hello-world
docker compose version
```

ผ่านเมื่อเห็นข้อความ `Hello from Docker!` และรุ่นของ Docker Compose (v2 ขึ้นไป)
Docker เปิดเองทุกครั้งที่บูต และคอนเทนเนอร์ที่ตั้ง `restart: unless-stopped` จะกลับมาเองหลังไฟดับ

## 3.4 คำสั่งที่ใช้บ่อย

| คำสั่ง | ใช้ทำอะไร |
|---|---|
| `docker compose up -d` | เปิดทุกบริการเบื้องหลัง |
| `docker compose ps` | ดูว่าแต่ละบริการรันอยู่ไหม |
| `docker compose logs -f nodered` | ดู log ของบริการหนึ่งต่อเนื่อง กด Ctrl+C เพื่อออก |
| `docker compose restart grafana` | รีสตาร์ตบริการเดียว |
| `docker compose down` | ปิดและลบคอนเทนเนอร์ (ข้อมูลใน volume ยังอยู่) |
| `docker compose pull && docker compose up -d` | อัปเดตเป็นรุ่นที่ระบุในไฟล์ |
| `docker stats` | ดูการใช้ CPU และแรมของแต่ละบริการ |

**ห้ามใช้ `docker compose down -v`** เว้นแต่ตั้งใจล้างทุกอย่าง เพราะ `-v` ลบ volume ซึ่งมีฐานข้อมูลและแดชบอร์ดอยู่

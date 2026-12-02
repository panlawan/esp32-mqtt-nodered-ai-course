# Lab 2.2 - ใช้งานเครื่องแม่ข่าย Mosquitto ของการอบรม พร้อมระบบยืนยันตัวตน (90 นาที)

> broker ติดตั้งไว้บนเซิร์ฟเวอร์ของการอบรมแล้ว ผู้เรียนไม่ต้องติดตั้งเอง
> lab นี้เน้นให้เห็นว่า broker ทำงานอย่างไร ยืนยันตัวตนอย่างไร และจำกัดสิทธิ์ราย topic อย่างไร
> ค่าการเชื่อมต่อทั้งหมดดู [[TRAINING-SERVER]]

สิ่งที่ต้องมี: โน้ตบุ๊กที่ลง `mosquitto-clients` และ MQTT Explorer ไว้แล้ว (ตามเอกสารเตรียมตัว) · บัตรประจำที่นั่ง (ชื่อผู้ใช้ `esp32-NN` และรหัสผ่าน)

## 1. วิทยากรสาธิตไฟล์กำหนดค่าบนเซิร์ฟเวอร์ (15 นาที ฉายบนจอ)
ไฟล์ที่ใช้จริงของ broker การอบรม

```
listener 1883 0.0.0.0
allow_anonymous false
password_file /mosquitto/config/passwd
acl_file      /mosquitto/config/acl

log_dest stdout
log_type all
```

ประเด็นที่ต้องเข้าใจ
- `listener 1883 0.0.0.0` ถ้าไม่ระบุที่อยู่ Mosquitto รุ่น 2 จะรับเฉพาะจากเครื่องตัวเอง บอร์ดจากภายนอกจะต่อไม่ได้
- `allow_anonymous false` ใครไม่มีชื่อผู้ใช้ถูกปฏิเสธทันที
- `acl_file` กำหนดว่าแต่ละผู้ใช้เขียนหรืออ่าน topic ไหนได้

ตัวอย่างแฟ้ม acl ที่ใช้
```
user esp32-07
topic readwrite iot/lab1/esp32-07/#
topic read      iot/lab1/+/telemetry
topic read      iot/lab1/+/status
```

วิทยากรเปิดบันทึกของ broker ค้างไว้บนจอตลอด lab (`docker logs -f` ของ container broker) ผู้เรียนจะเห็นการเชื่อมต่อของตัวเองขึ้นมาจริง

## 2. ทดสอบแบบไม่ใส่รหัส ต้องถูกปฏิเสธ
เปิดหน้าต่างคำสั่งบนโน้ตบุ๊ก
```bash
mosquitto_sub -h broker.lawan.dev -t "test/hello" -v
# ต้องขึ้น Connection error: Not authorized
```

## 3. ทดสอบแบบใส่รหัส ต้องผ่าน
เปิด 2 หน้าต่าง

หน้าต่าง A (ผู้รับ)
```bash
mosquitto_sub -h broker.lawan.dev -u esp32-07 -P <รหัส> -t "iot/lab1/esp32-07/#" -v
```

หน้าต่าง B (ผู้ส่ง)
```bash
mosquitto_pub -h broker.lawan.dev -u esp32-07 -P <รหัส> -t "iot/lab1/esp32-07/test" -m "hello mqtt"
```

ถ้าหน้าต่าง A ขึ้นข้อความ แปลว่าต่อ broker และยืนยันตัวตนผ่านแล้ว

## 4. ทดสอบสิทธิ์ราย topic
ลองเขียนลง topic ของเพื่อน
```bash
mosquitto_pub -h broker.lawan.dev -u esp32-07 -P <รหัส> -t "iot/lab1/esp32-08/cmd/out" -m "1" -d
```
คำสั่งจะไม่ขึ้นข้อผิดพลาด แต่เพื่อนที่ subscribe อยู่จะไม่ได้รับ และวิทยากรจะเห็นบรรทัด denied ในบันทึก
นี่คือเหตุผลที่ต้องมี acl ถ้าไม่มี ใครก็สั่งอุปกรณ์ของคนอื่นได้

## 5. ดูข้อมูลด้วย MQTT Explorer
- Host `broker.lawan.dev` Port `1883` ใส่ชื่อผู้ใช้และรหัสผ่าน
- กด Advanced แล้วตั้ง topic เป็น `iot/lab1/#`
- จะเห็นต้นไม้ topic ของทั้งห้อง (อ่านได้เฉพาะ telemetry และ status ของเพื่อน)

Lab 2.3 (retain, QoS, LWT) ทำต่อจากหน้าต่างเหล่านี้ได้เลย ใช้ topic ใต้ `iot/lab1/esp32-NN/` ของตัวเองเท่านั้น

## เช็กลิสต์ผ่าน Lab 2.2
- [ ] subscribe โดยไม่ใส่รหัสผ่าน แล้วถูกปฏิเสธ
- [ ] subscribe โดยใส่รหัสผ่าน แล้วรับข้อความจาก mosquitto_pub ได้
- [ ] เขียนลง topic ของเพื่อนแล้วเพื่อนไม่ได้รับ
- [ ] MQTT Explorer เห็นต้นไม้ `iot/lab1/`

## ปัญหาที่เจอบ่อย
| อาการ | สาเหตุ | วิธีแก้ |
|---|---|---|
| ค้างนานแล้วขึ้น timeout | เครือข่ายห้องบล็อกพอร์ต 1883 ขาออก | ต่อ hotspot ที่วิทยากรเตรียม |
| Not authorized | ผิดชื่อผู้ใช้หรือรหัส ตัวพิมพ์เล็กใหญ่ต่างกัน | ตรวจบัตรที่นั่งอีกครั้ง |
| ต่อได้แต่ไม่เห็นข้อความ | topic สะกดไม่ตรง หรืออยู่นอกสิทธิ์ของตัวเอง | subscribe `iot/lab1/esp32-NN/#` ของตัวเองก่อน |
| mosquitto_sub ไม่รู้จักคำสั่ง | ยังไม่ได้ติดตั้ง หรือ PATH ไม่ครอบ | Windows ใช้ `"C:\Program Files\mosquitto\mosquitto_sub.exe"` |

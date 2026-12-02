"""สไลด์กรณีศึกษา  ระบบ IIoT ติดตาม OEE และหาจุดคอขวดของสายการผลิตอัตโนมัติ

ที่มา (ตัวเลขทุกตัวคัดจากสองแหล่งนี้ ห้ามเติมค่าที่ไม่ได้รายงาน)
  1. บทความ EENET 2026  ณัฐวัฒน์ พัลวัล และคณะ
     2-Areas/09-Research-Admin/03_Proceedings/01_EENET/EENET2026/PLC/2026-03-19_EENET_AutomatedOEEMonitoringandRe01EditFame.pdf
  2. โปสเตอร์โครงงาน AI Agent กับ n8n  ฟารุก จินต์จุฑา และ วงศธร กิตติยังกุล
     2-Areas/08-Teaching/2568-2/00-ProjectAdviser/05-n8nMachine/2026-03-14_IntegrationofanAIAgent...EditFarook.pptx
รูป oee_arch oee_stoptime oee_telegram ตัดจากบทความที่ 300 dpi  รูป oee_line oee_ai_agent มาจากโปสเตอร์

ใช้เปิดภาพก่อนภาคปฏิบัติ ให้เห็นว่า Node-RED + ฐานข้อมูล + AI ที่เรียนในหลักสูตร ใช้กับสายการผลิตจริงได้
"""
import sys, pathlib; sys.path.insert(0, str(pathlib.Path(__file__).parent))
from deck import *

KICK = "กรณีศึกษาจากงานวิจัยจริง"
prs = new_deck()
title_slide(prs, "หลักสูตรฝึกอบรม 69-NC-EN-13  กรณีศึกษา",
    "ระบบ IIoT ติดตามประสิทธิภาพสายการผลิตอัตโนมัติแบบเรียลไทม์",
    "An Integrated IIoT System for Real-Time Monitoring and Performance Analysis of Automated Production Lines\n"
    "EENET 2026 ครั้งที่ 18  และโครงงานการบูรณาการเอเจนต์ปัญญาประดิษฐ์เข้ากับระบบอัตโนมัติ",
    "ณัฐวัฒน์ พัลวัล และคณะ  สาขาวิชาวิศวกรรมหุ่นยนต์และระบบอัตโนมัติ คณะวิศวกรรมศาสตร์ มหาวิทยาลัยเทคโนโลยีราชมงคลล้านนา")

content_slide(prs, "โจทย์ของโรงงาน", [
    "PLC ยังเป็นตัวควบคุมหลักในสายการผลิต เพราะเสถียรและเชื่อถือได้",
    "แต่หลายโรงงาน โดยเฉพาะ SMEs ใช้ PLC แค่ควบคุมพื้นฐาน",
    ("ไม่มีระบบวิเคราะห์ประสิทธิภาพ เพราะระบบ SCADA เฉพาะทางราคาสูง", 1),
    "เป้าหมายของงานนี้",
    ("ดึงข้อมูลจาก PLC ด้วย Node-RED  คำนวณ OEE อัตโนมัติ", 1),
    ("หาจุดคอขวดจากเวลาหยุดเครื่องสะสม  แจ้งผลผ่าน Telegram แบบเรียลไทม์", 1),
], kicker=KICK)

image_slide(prs, "สายการผลิตทดสอบสองสถานี", "oee_line.png", kicker=KICK, side_text=[
    "S1 Separating Station  ตรวจและแยกชิ้นงานดีออกจากชิ้นงานเสีย",
    "S2 Sorting Station  คัดแยกชิ้นงานตามสี แดง ดำ เงิน",
    "คุมด้วย PLC Siemens S7-1200  เขียน Ladder ใน TIA Portal V18",
    "ตัวแปรที่เก็บ  Run Time  Stop Time  Total  Good  No Good",
    "ทดสอบ 5 รอบ รอบละ 100 ชิ้นต่อสถานี แยกถูกต้องเฉลี่ย 99%",
])

image_slide(prs, "สถาปัตยกรรม  Node-RED เป็นแกนกลาง", "oee_arch.png", kicker=KICK, side_text=[
    "S7 node อ่านตัวแปรจาก PLC ทุก 1 วินาที",
    "function node แปลงข้อมูลและคำนวณ OEE",
    "MySQL node เก็บข้อมูลแบบอนุกรมเวลา",
    "Telegram node ส่งรายงานอัตโนมัติ และตอบคำถามผู้ใช้",
    "ทดสอบต่อเนื่อง 1 ชั่วโมง ไม่พบข้อมูลขาดหาย",
])

table_slide(prs, "โครงเดียวกับสิ่งที่เราเรียนสามวัน", ["หน้าที่", "สายการผลิตในงานวิจัย", "บ่อพักน้ำในห้องอบรม"], [
    ["ตัวควบคุมหน้างาน", "PLC Siemens S7-1200", "ESP32 บนแผงชุดทดลอง"],
    ["ส่งข้อมูลขึ้นระบบ", "S7 Protocol ทุก 1 วินาที", "MQTT ผ่าน broker.lawan.dev"],
    ["ประมวลผล", "Node-RED function node คำนวณ OEE", "Node-RED function node คุมแถบไร้การตอบสนอง"],
    ["เก็บข้อมูลย้อนหลัง", "MySQL", "Lab 3.4 CSV หรือ InfluxDB"],
    ["แจ้งเตือนและถามตอบ", "Telegram Bot", "Dashboard บนมือถือ  จอ LCD หน้าตู้"],
    ["ผู้ช่วยปัญญาประดิษฐ์", "AI Agent บน n8n ตอบคำถามจากฐานข้อมูล", "AI ที่ ai.lawan.dev ตัดสินใจภายใต้รั้ว"],
], kicker=KICK, colw=[2.6, 4.6, 4.6])

code_slide(prs, "OEE = Availability x Performance x Quality", """
// example function node, same idea as the paper's equations (1)-(4)
const planned = 3600;              // planned production time 60 min (s)
const ideal   = 19;                // ideal cycle time per piece (s)

const A = p.runTime / planned;                 // availability
const P = (ideal * p.total) / p.runTime;       // performance
const Q = p.good / p.total;                    // quality
msg.payload = { A, P, Q, OEE: A * P * Q };
return msg;
""", caption="ตัวอย่างนี้เขียนเพื่อสอนในรูปแบบ function node ของเรา ไม่ใช่โค้ดจากงานวิจัย  ค่า 60 นาที และ 19 วินาทีต่อชิ้น เป็นค่าที่งานวิจัยกำหนด",
    kicker=KICK)

table_slide(prs, "ผลทดลองจริงสองรอบ รอบละ 1 ชั่วโมง", ["", "รอบที่ 1", "รอบที่ 2"], [
    ["ชิ้นงาน ณ จุดบันทึกสุดท้าย", "164 ชิ้น  ดี 132  เสีย 32", "174 ชิ้น  ดี 105  เสีย 69"],
    ["Performance", "85-87%", "87-93%"],
    ["Quality", "ประมาณ 80%", "ประมาณ 60%"],
    ["OEE สะสม", "12.7% ขึ้นถึง 69.7%", "9.0% ขึ้นถึง 55.4%"],
    ["อ่านผลอย่างไร", "OEE สูงขึ้นตาม Availability ที่สะสม", "ต่ำกว่ารอบแรก เพราะชิ้นงานเสียมากขึ้น"],
], kicker=KICK, colw=[3.2, 4.3, 4.3])

image_slide(prs, "หาจุดคอขวดจากเวลาหยุดเครื่องสะสม", "oee_stoptime.png", kicker=KICK, caption="ตารางใน MySQL  สองคอลัมน์ที่ขีดกรอบคือ StopTime S1 และ StopTime S2 (วินาที)", side_text=[
    "Node-RED ดึง Stop Time สะสมของแต่ละสถานีจาก MySQL มาเทียบกัน",
    "S1 หยุดสะสมมากกว่า S2 อย่างชัดเจน",
    "ระบบจึงระบุ S1 เป็นคอขวด ตามทฤษฎีข้อจำกัด (TOC)",
    "สถานีที่หยุดมากที่สุดคือตัวจำกัดอัตราการผลิตของทั้งสาย",
])

image_slide(prs, "รายงานถึงมือถือผ่าน Telegram", "oee_telegram.png", kicker=KICK, side_text=[
    "ส่งค่า OEE สถานะเครื่อง และผลวิเคราะห์คอขวดโดยอัตโนมัติ",
    "ข้อมูลตรงกับในฐานข้อมูล",
    "แจ้งเตือนภายในรอบถัดไปหลังเกิดเหตุการณ์",
    "ตลอด 1 ชั่วโมงไม่พบความล่าช้า และ Node-RED ไม่ใช้ CPU หรือหน่วยความจำเกินขีดจำกัด",
])

image_slide(prs, "ต่อยอดด้วย AI Agent บน n8n", "oee_ai_agent.png", kicker=KICK, side_text=[
    "โหมดอัตโนมัติ  ดึงข้อมูลมาคำนวณ OEE และส่งรายงานตามเวลา",
    "โหมดโต้ตอบ  ผู้ใช้ถามผ่าน Telegram",
    "AI วิเคราะห์เจตนา สร้างคำสั่ง SQL ดึงข้อมูล แล้วตอบกลับ",
    "ไม่ต้องเปิดฐานข้อมูลเอง แค่พิมพ์ถามเป็นภาษาคน",
])

table_slide(prs, "AI คาดการณ์การผลิตล่วงหน้า 1 ชั่วโมง", ["รายการ", "AI คาดการณ์", "วัดจริง", "ผิดพลาด"], [
    ["ชิ้นงานทั้งหมด", "320 ชิ้น", "318 ชิ้น", "0.63%"],
    ["ชิ้นงานดี", "254 ชิ้น", "255 ชิ้น", "0.39%"],
    ["ชิ้นงานเสีย", "66 ชิ้น", "63 ชิ้น", "4.76%"],
    ["MTBF เฉลี่ย 5 ครั้ง", "3 นาที", "", ""],
    ["MTTR เฉลี่ย 5 ครั้ง", "2.88 นาที", "", ""],
], kicker=KICK, colw=[3.4, 3.0, 3.0, 2.4])

takeaway_slide(prs, "สิ่งที่นำไปใช้กับโจทย์ของเรา", [
    "เครื่องเดิม ไม่ว่า PLC หรือ ESP32 ต่อขึ้น Node-RED แล้ววิเคราะห์ต่อได้ ไม่ต้องซื้อ SCADA",
    "ตัวเลขที่ผู้บริหารต้องการ เช่น OEE คำนวณได้ใน function node เดียว",
    "เก็บข้อมูลย้อนหลังก่อน แล้วจึงหาคอขวดและให้ AI ตอบคำถามได้",
    "AI ที่สร้างคำสั่งเองต้องมีขอบเขต แบบเดียวกับรั้วที่ปั๊มของเรา",
    "ลองคิด  บ่อพักน้ำของท่านควรรายงานตัวเลขอะไรให้หัวหน้า",
])

finalize(prs)
out = pathlib.Path(__file__).parent / "UseCase_OEE-ProductionLine.pptx"
prs.save(out); print(f"{out}  {len(prs.slides._sldIdLst)} แผ่น")

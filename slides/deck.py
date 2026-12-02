"""ตัวช่วยสร้างสไลด์ .pptx ภาษาไทยของหลักสูตร ESP32 MQTT Node-RED

ใช้ python-pptx ตรงๆ ไม่ต้องเปิดเบราว์เซอร์ ไม่ต้องมี PowerPoint
กฎของ vault: ห้ามใช้ icon หรือ emoji ทุกชนิด ใช้ข้อความล้วน
"""
from pptx import Presentation
from pptx.util import Inches, Pt
from pptx.dml.color import RGBColor
from pptx.enum.text import PP_ALIGN, MSO_ANCHOR

# ---- โทนสี ให้เข้ากับหน้าหลักสูตรที่เผยแพร่ไว้ ----
TEAL   = RGBColor(0x0A, 0x6C, 0x7D)   # สีเน้นหลัก
TEAL_D = RGBColor(0x06, 0x4A, 0x56)
INK    = RGBColor(0x0F, 0x15, 0x18)
MUTED  = RGBColor(0x4A, 0x58, 0x5F)
LINE   = RGBColor(0xD3, 0xDB, 0xDE)
BG_SOFT= RGBColor(0xDE, 0xEF, 0xF2)
WARN   = RGBColor(0x8E, 0x54, 0x10)
WARN_BG= RGBColor(0xF7, 0xEE, 0xE0)
WHITE  = RGBColor(0xFF, 0xFF, 0xFF)

TH = "TH Sarabun New"      # ปรับตามที่อาจารย์แก้ในเด็ควันที่ 1 (Re01)
MONO = "Menlo"

# ---- ขนาดตัวอักษร ----
# ค่าเหล่านี้ถอดมาจาก Day1_ESP32-Network.pptx ที่อาจารย์ปรับเอง
# หมายเหตุ kicker, note และ title_foot ในไฟล์ของอาจารย์ไม่มีการกำหนดขนาด
# จึงไปใช้ค่าปริยาย 18pt ที่นี่กำหนดเป็น 18 ให้ชัดเจน เพราะถ้าปล่อยว่างไว้
# อักษรไทยกับตัวเลขในบรรทัดเดียวกันจะไปหยิบค่าปริยายคนละตัว แล้วขนาดไม่เท่ากัน
SZ = {
    "title_eyebrow": 20, "title_title": 54, "title_sub": 28, "title_foot": 18,
    "sec_eyebrow": 24,   "sec_title": 48,
    "kicker": 18,        "head": 36,
    "bullet0": 28,       "bullet1": 20,     "note": 18,
    "code": 16,          "caption": 20,
    "th_head": 20,       "th_cell": 18,
    "take_title": 40,    "take_line": 28,
}

W, H = Inches(13.333), Inches(7.5)      # 16:9


def new_deck():
    prs = Presentation()
    prs.slide_width, prs.slide_height = W, H
    return prs


def _blank(prs):
    return prs.slides.add_slide(prs.slide_layouts[6])


def _tf(box, size, color, bold=False, font=TH, align=PP_ALIGN.LEFT, space_after=6):
    tf = box.text_frame
    tf.word_wrap = True
    p = tf.paragraphs[0]
    p.alignment = align
    p.space_after = Pt(space_after)
    r = p.add_run()
    if size is not None:
        r.font.size = Pt(size)
    r.font.bold, r.font.name = bold, font
    r.font.color.rgb = color
    return tf, r


def _add_para(tf, text, size, color, bold=False, font=TH, bullet_indent=0, space_after=6):
    p = tf.add_paragraph()
    p.level = bullet_indent
    p.space_after = Pt(space_after)
    r = p.add_run()
    r.text = text
    r.font.size, r.font.bold, r.font.name = Pt(size), bold, font
    r.font.color.rgb = color
    return p


def title_slide(prs, eyebrow, title, subtitle, footer):
    s = _blank(prs)
    bar = s.shapes.add_shape(1, 0, 0, W, Inches(0.28))
    bar.fill.solid(); bar.fill.fore_color.rgb = TEAL; bar.line.fill.background()

    b = s.shapes.add_textbox(Inches(0.9), Inches(1.5), Inches(11.5), Inches(0.5))
    _tf(b, SZ["title_eyebrow"], TEAL, True)[1].text = eyebrow

    b = s.shapes.add_textbox(Inches(0.9), Inches(2.1), Inches(11.5), Inches(1.6))
    _tf(b, SZ["title_title"], INK, True)[1].text = title

    b = s.shapes.add_textbox(Inches(0.9), Inches(3.8), Inches(11.0), Inches(1.2))
    _tf(b, SZ["title_sub"], MUTED)[1].text = subtitle

    b = s.shapes.add_textbox(Inches(0.9), Inches(6.4), Inches(11.5), Inches(0.6))
    _tf(b, SZ["title_foot"], MUTED)[1].text = footer
    return s


def section_slide(prs, num, title, minutes):
    s = _blank(prs)
    bg = s.shapes.add_shape(1, 0, 0, W, H)
    bg.fill.solid(); bg.fill.fore_color.rgb = TEAL; bg.line.fill.background()

    b = s.shapes.add_textbox(Inches(1.0), Inches(2.5), Inches(11.3), Inches(1.0))
    _tf(b, SZ["sec_eyebrow"], WHITE)[1].text = f"ช่วงที่ {num}   ใช้เวลา {minutes} นาที"

    b = s.shapes.add_textbox(Inches(1.0), Inches(3.1), Inches(11.3), Inches(1.6))
    _tf(b, SZ["sec_title"], WHITE, True)[1].text = title
    return s


def content_slide(prs, title, bullets, note=None, kicker=None):
    """bullets = list ของ str หรือ (str, level)"""
    s = _blank(prs)
    bar = s.shapes.add_shape(1, 0, 0, Inches(0.16), H)
    bar.fill.solid(); bar.fill.fore_color.rgb = TEAL; bar.line.fill.background()

    y = Inches(0.55)
    if kicker:
        b = s.shapes.add_textbox(Inches(0.7), y, Inches(11.9), Inches(0.4))
        _tf(b, SZ["kicker"], TEAL, True)[1].text = kicker
        y = Inches(0.95)

    b = s.shapes.add_textbox(Inches(0.7), y, Inches(11.9), Inches(0.9))
    _tf(b, SZ["head"], INK, True)[1].text = title

    b = s.shapes.add_textbox(Inches(0.75), Inches(1.85), Inches(11.8), Inches(4.6))
    tf = b.text_frame; tf.word_wrap = True
    first = True
    for item in bullets:
        text, lv = (item, 0) if isinstance(item, str) else item
        if first:
            p = tf.paragraphs[0]; first = False
        else:
            p = tf.add_paragraph()
        p.level = lv
        p.space_after = Pt(10 if lv == 0 else 4)
        r = p.add_run()
        r.text = ("-  " if lv == 0 else "   ·  ") + text
        r.font.size = Pt(SZ["bullet0"] if lv == 0 else SZ["bullet1"])
        r.font.name = TH
        r.font.color.rgb = INK if lv == 0 else MUTED
    if note:
        nb = s.shapes.add_shape(1, Inches(0.75), Inches(6.35), Inches(11.8), Inches(0.72))
        nb.fill.solid(); nb.fill.fore_color.rgb = WARN_BG
        nb.line.color.rgb = WARN; nb.line.width = Pt(1)
        tf2 = nb.text_frame; tf2.word_wrap = True
        tf2.margin_left = Inches(0.18); tf2.vertical_anchor = MSO_ANCHOR.MIDDLE
        p = tf2.paragraphs[0]
        r = p.add_run(); r.text = note
        r.font.name, r.font.bold = TH, True
        if SZ["note"] is not None:
            r.font.size = Pt(SZ["note"])
        r.font.color.rgb = WARN
    return s


def code_slide(prs, title, code, caption=None, kicker=None):
    s = _blank(prs)
    bar = s.shapes.add_shape(1, 0, 0, Inches(0.16), H)
    bar.fill.solid(); bar.fill.fore_color.rgb = TEAL; bar.line.fill.background()

    y = Inches(0.55)
    if kicker:
        b = s.shapes.add_textbox(Inches(0.7), y, Inches(11.9), Inches(0.4))
        _tf(b, SZ["kicker"], TEAL, True)[1].text = kicker
        y = Inches(0.95)
    b = s.shapes.add_textbox(Inches(0.7), y, Inches(11.9), Inches(0.9))
    _tf(b, SZ["head"], INK, True)[1].text = title

    lines = code.strip("\n").split("\n")
    box_h = Inches(0.34) * len(lines) + Inches(0.4)
    cb = s.shapes.add_shape(1, Inches(0.75), Inches(1.9), Inches(11.8), box_h)
    cb.fill.solid(); cb.fill.fore_color.rgb = RGBColor(0xF6, 0xF8, 0xF9)
    cb.line.color.rgb = LINE; cb.line.width = Pt(1)
    tf = cb.text_frame; tf.word_wrap = False
    tf.margin_left = Inches(0.25); tf.margin_top = Inches(0.18)
    for i, ln in enumerate(lines):
        p = tf.paragraphs[0] if i == 0 else tf.add_paragraph()
        p.space_after = Pt(2)
        p.alignment = PP_ALIGN.LEFT      # shape จัดกึ่งกลางเป็นค่าตั้งต้น โค้ดต้องชิดซ้ายจึงจะเห็นการย่อหน้า
        r = p.add_run(); r.text = ln if ln.strip() else " "
        r.font.size, r.font.name = Pt(SZ["code"]), MONO
        r.font.color.rgb = INK
    if caption:
        b = s.shapes.add_textbox(Inches(0.75), Inches(1.9) + box_h + Inches(0.18),
                                 Inches(11.8), Inches(1.0))
        _tf(b, SZ["caption"], MUTED)[1].text = caption
    return s


def table_slide(prs, title, header, rows, kicker=None, colw=None):
    s = _blank(prs)
    bar = s.shapes.add_shape(1, 0, 0, Inches(0.16), H)
    bar.fill.solid(); bar.fill.fore_color.rgb = TEAL; bar.line.fill.background()

    y = Inches(0.55)
    if kicker:
        b = s.shapes.add_textbox(Inches(0.7), y, Inches(11.9), Inches(0.4))
        _tf(b, SZ["kicker"], TEAL, True)[1].text = kicker
        y = Inches(0.95)
    b = s.shapes.add_textbox(Inches(0.7), y, Inches(11.9), Inches(0.9))
    _tf(b, SZ["head"], INK, True)[1].text = title

    nrow, ncol = len(rows) + 1, len(header)
    gt = s.shapes.add_table(nrow, ncol, Inches(0.75), Inches(1.9),
                            Inches(11.8), Inches(0.45) * nrow).table
    if colw:
        total = sum(colw)
        for i, wv in enumerate(colw):
            gt.columns[i].width = int(Inches(11.8) * wv / total)
    for c, htxt in enumerate(header):
        cell = gt.cell(0, c)
        cell.fill.solid(); cell.fill.fore_color.rgb = TEAL
        p = cell.text_frame.paragraphs[0]
        r = p.add_run(); r.text = htxt
        r.font.size, r.font.bold, r.font.name = Pt(SZ["th_head"]), True, TH
        r.font.color.rgb = WHITE
    for i, row in enumerate(rows, start=1):
        for c, txt in enumerate(row):
            cell = gt.cell(i, c)
            cell.fill.solid()
            cell.fill.fore_color.rgb = WHITE if i % 2 else BG_SOFT
            p = cell.text_frame.paragraphs[0]
            r = p.add_run(); r.text = txt
            r.font.size, r.font.name = Pt(SZ["th_cell"]), TH
            r.font.color.rgb = INK
    return s


def takeaway_slide(prs, title, lines):
    s = _blank(prs)
    bg = s.shapes.add_shape(1, 0, 0, W, H)
    bg.fill.solid(); bg.fill.fore_color.rgb = RGBColor(0xF6, 0xF8, 0xF9)
    bg.line.fill.background()
    bar = s.shapes.add_shape(1, 0, 0, W, Inches(0.28))
    bar.fill.solid(); bar.fill.fore_color.rgb = TEAL_D; bar.line.fill.background()

    b = s.shapes.add_textbox(Inches(0.9), Inches(1.2), Inches(11.5), Inches(1.0))
    _tf(b, SZ["take_title"], TEAL_D, True)[1].text = title

    b = s.shapes.add_textbox(Inches(0.95), Inches(2.4), Inches(11.4), Inches(4.2))
    tf = b.text_frame; tf.word_wrap = True
    for i, ln in enumerate(lines):
        p = tf.paragraphs[0] if i == 0 else tf.add_paragraph()
        p.space_after = Pt(16)
        r = p.add_run(); r.text = f"{i+1}.  {ln}"
        r.font.size, r.font.name = Pt(SZ["take_line"]), TH
        r.font.color.rgb = INK
    return s

def finalize(prs):
    """เติม a:cs และ szCs ให้ทุก run ก่อนบันทึก

    python-pptx เขียนเฉพาะ a:latin ซึ่งคุมแต่อักษรละติน
    อักษรไทยนับเป็น complex script ต้องมี a:cs กำกับด้วย
    ถ้าไม่มี โปรแกรมนำเสนอจะเลือกฟอนต์และขนาดของธีมมาใช้กับอักษรไทยแทน
    ทำให้ตัวเลขกับตัวหนังสือไทยในบรรทัดเดียวกันขนาดไม่เท่ากัน
    """
    from pptx.oxml.ns import qn

    def fix_run(r):
        rPr = r._r.get_or_add_rPr()
        sz = rPr.get("sz")
        if sz and rPr.get("szCs") is None:
            rPr.set("szCs", sz)
        latin = rPr.find(qn("a:latin"))
        if latin is None:
            return
        face = latin.get("typeface")
        cs = rPr.find(qn("a:cs"))
        if cs is None:
            cs = rPr.makeelement(qn("a:cs"), {})
            latin.addnext(cs)
        cs.set("typeface", face)

    def walk(tf):
        for p in tf.paragraphs:
            for r in p.runs:
                fix_run(r)

    for slide in prs.slides:
        for sh in slide.shapes:
            if sh.has_text_frame:
                walk(sh.text_frame)
            if getattr(sh, "has_table", False) and sh.has_table:
                for row in sh.table.rows:
                    for cell in row.cells:
                        walk(cell.text_frame)
    return prs


# ---------------- แผนภาพ ----------------
# ใช้รูปทรงของ PowerPoint ล้วน ไม่ฝังภาพ จึงแก้ข้อความในโปรแกรมนำเสนอได้ทันที
def _arrow_head(conn):
    from pptx.oxml.ns import qn
    ln = conn.line._get_or_add_ln()
    tail = ln.makeelement(qn("a:tailEnd"), {"type": "triangle", "w": "med", "len": "med"})
    ln.append(tail)


def diagram_slide(prs, title, boxes, arrows=(), caption=None, kicker=None):
    """boxes = {key: (x, y, w, h, text, style)} หน่วยนิ้ว
    style: "main" กล่องเน้น  "soft" กล่องพื้นอ่อน  "warn" กล่องเตือน  "plain" ข้อความเปล่า
    arrows = [(key_from, key_to, label, style)] style: "solid" | "dash" | "block"
    ลูกศรออกจากขอบขวาไปขอบซ้าย ถ้ากล่องอยู่ซ้ายขวากัน หรือขอบล่างไปขอบบนถ้าซ้อนแนวตั้ง
    """
    from pptx.enum.shapes import MSO_CONNECTOR
    from pptx.enum.dml import MSO_LINE
    s = _blank(prs)
    bar = s.shapes.add_shape(1, 0, 0, Inches(0.16), H)
    bar.fill.solid(); bar.fill.fore_color.rgb = TEAL; bar.line.fill.background()
    y = Inches(0.55)
    if kicker:
        b = s.shapes.add_textbox(Inches(0.7), y, Inches(11.9), Inches(0.4))
        _tf(b, SZ["kicker"], TEAL, True)[1].text = kicker
        y = Inches(0.95)
    b = s.shapes.add_textbox(Inches(0.7), y, Inches(11.9), Inches(0.9))
    _tf(b, SZ["head"], INK, True)[1].text = title

    geo = {}
    for k, (x, yy, w, h, text, style) in boxes.items():
        geo[k] = (x, yy, w, h)
        shp = s.shapes.add_shape(1, Inches(x), Inches(yy), Inches(w), Inches(h))
        fill, line, color, bold = {
            "main": (TEAL, TEAL_D, WHITE, True),
            "soft": (BG_SOFT, TEAL, INK, False),
            "warn": (WARN_BG, WARN, WARN, True),
            "plain": (None, None, MUTED, False),
        }[style]
        if fill is None:
            shp.fill.background(); shp.line.fill.background()
        else:
            shp.fill.solid(); shp.fill.fore_color.rgb = fill
            shp.line.color.rgb = line; shp.line.width = Pt(1.25)
        tf = shp.text_frame; tf.word_wrap = True
        tf.vertical_anchor = MSO_ANCHOR.MIDDLE
        tf.margin_left = tf.margin_right = Inches(0.08)
        for i, ln in enumerate(text.split("\n")):
            p = tf.paragraphs[0] if i == 0 else tf.add_paragraph()
            p.alignment = PP_ALIGN.CENTER
            r = p.add_run(); r.text = ln
            r.font.name = TH
            r.font.size = Pt(SZ["th_head"] if i == 0 else SZ["th_cell"] - 2)
            r.font.bold = bold if i == 0 else False
            r.font.color.rgb = color

    for a in arrows:
        k1, k2, label = a[0], a[1], a[2]
        style = a[3] if len(a) > 3 else "solid"
        x1, y1, w1, h1 = geo[k1]; x2, y2, w2, h2 = geo[k2]
        if x1 + w1 <= x2:           # ซ้ายไปขวา
            p1, p2 = (x1 + w1, y1 + h1 / 2), (x2, y2 + h2 / 2)
        elif x2 + w2 <= x1:         # ขวาไปซ้าย
            p1, p2 = (x1, y1 + h1 / 2), (x2 + w2, y2 + h2 / 2)
        elif y1 + h1 <= y2:         # บนลงล่าง
            p1, p2 = (x1 + w1 / 2, y1 + h1), (x2 + w2 / 2, y2)
        else:                       # ล่างขึ้นบน
            p1, p2 = (x1 + w1 / 2, y1), (x2 + w2 / 2, y2 + h2)
        c = s.shapes.add_connector(MSO_CONNECTOR.STRAIGHT, Inches(p1[0]), Inches(p1[1]),
                                   Inches(p2[0]), Inches(p2[1]))
        c.line.width = Pt(2)
        c.line.color.rgb = WARN if style == "block" else TEAL_D
        if style in ("dash", "block"):
            c.line.dash_style = MSO_LINE.DASH
        _arrow_head(c)
        if label:
            mx, my = (p1[0] + p2[0]) / 2, (p1[1] + p2[1]) / 2
            vertical = abs(p1[0] - p2[0]) < 0.05
            if vertical:   # เส้นตั้ง วางป้ายไว้ด้านขวาของเส้น ไม่ทับเส้น
                lb = s.shapes.add_textbox(Inches(mx + 0.12), Inches(my - 0.18), Inches(2.8), Inches(0.36))
                al = PP_ALIGN.LEFT
            else:
                lb = s.shapes.add_textbox(Inches(mx - 1.4), Inches(my - 0.42), Inches(2.8), Inches(0.36))
                al = PP_ALIGN.CENTER
            t, r = _tf(lb, SZ["th_cell"] - 2, WARN if style == "block" else MUTED,
                       align=al, space_after=0)
            r.text = label
    if caption:
        b = s.shapes.add_textbox(Inches(0.75), Inches(6.35), Inches(11.8), Inches(0.9))
        _tf(b, SZ["caption"], MUTED)[1].text = caption
    return s


# ---------------- รูปภาพ ----------------
IMG_DIR = __import__("pathlib").Path(__file__).parent / "images"


def image_slide(prs, title, image, caption=None, kicker=None, side_text=None):
    """รูปเต็มพื้นที่ใต้หัวเรื่อง ย่อให้พอดีโดยคงสัดส่วน
    side_text = list ของข้อความสั้น จะวางรูปชิดซ้ายแล้วใส่ข้อความด้านขวา
    """
    from PIL import Image
    s = _blank(prs)
    bar = s.shapes.add_shape(1, 0, 0, Inches(0.16), H)
    bar.fill.solid(); bar.fill.fore_color.rgb = TEAL; bar.line.fill.background()
    y = Inches(0.55)
    if kicker:
        b = s.shapes.add_textbox(Inches(0.7), y, Inches(11.9), Inches(0.4))
        _tf(b, SZ["kicker"], TEAL, True)[1].text = kicker
        y = Inches(0.95)
    b = s.shapes.add_textbox(Inches(0.7), y, Inches(11.9), Inches(0.9))
    _tf(b, SZ["head"], INK, True)[1].text = title

    path = IMG_DIR / image
    w, h = Image.open(path).size
    box_w = 7.6 if side_text else 11.8
    box_h = 4.25 if caption else 4.9
    scale = min(box_w / w, box_h / h)
    pw, ph = w * scale, h * scale
    left = 0.75 if side_text else 0.75 + (box_w - pw) / 2
    pic = s.shapes.add_picture(str(path), Inches(left), Inches(1.85), Inches(pw), Inches(ph))
    pic.line.color.rgb = LINE; pic.line.width = Pt(0.75)

    if side_text:
        tb = s.shapes.add_textbox(Inches(8.7), Inches(1.95), Inches(4.2), Inches(4.4))
        tf = tb.text_frame; tf.word_wrap = True
        for i, ln in enumerate(side_text):
            p = tf.paragraphs[0] if i == 0 else tf.add_paragraph()
            p.space_after = Pt(10)
            r = p.add_run(); r.text = "-  " + ln
            r.font.size, r.font.name = Pt(SZ["bullet1"] + 2), TH
            r.font.color.rgb = INK
    if caption:
        cb = s.shapes.add_textbox(Inches(0.75), Inches(1.95 + box_h + 0.05), Inches(11.8), Inches(0.8))
        _tf(cb, SZ["caption"], MUTED)[1].text = caption
    return s


def lab_slide(prs, code, title, minutes, prep, steps, done, env=None, src=None, anchor=None, note=None):
    """ใบงานหนึ่งใบต่อหนึ่งแผ่น ตรงกับหัวปฏิบัติการในคู่มือ
    ซ้าย = ขั้นตอน  ขวา = ผ่านเมื่อ และสิ่งที่ได้ต่อโจทย์ตั้ง"""
    s = _blank(prs)
    bar = s.shapes.add_shape(1, 0, 0, Inches(0.16), H)
    bar.fill.solid(); bar.fill.fore_color.rgb = WARN; bar.line.fill.background()

    k = f"ใบงาน {code}   ปฏิบัติการ {minutes}"
    if env:
        k += f"   env {env}"
    b = s.shapes.add_textbox(Inches(0.7), Inches(0.45), Inches(11.9), Inches(0.4))
    _tf(b, SZ["kicker"], WARN, True)[1].text = k
    b = s.shapes.add_textbox(Inches(0.7), Inches(0.8), Inches(11.9), Inches(0.8))
    _tf(b, SZ["head"], INK, True)[1].text = title

    line = "เตรียม  " + prep + (f"     แฟ้ม  src/{src}" if src else "")
    b = s.shapes.add_textbox(Inches(0.75), Inches(1.55), Inches(11.8), Inches(0.45))
    _tf(b, SZ["note"], MUTED)[1].text = line

    # ซ้าย ขั้นตอน
    b = s.shapes.add_textbox(Inches(0.75), Inches(2.1), Inches(7.3), Inches(4.2))
    tf = b.text_frame; tf.word_wrap = True
    for i, st in enumerate(steps):
        p = tf.paragraphs[0] if i == 0 else tf.add_paragraph()
        p.space_after = Pt(8)
        r = p.add_run(); r.text = f"{i+1}.  {st}"
        r.font.size, r.font.name = Pt(22), TH
        r.font.color.rgb = INK

    # ขวา ผ่านเมื่อ
    bx = s.shapes.add_shape(1, Inches(8.3), Inches(2.1), Inches(4.3), Inches(4.2))
    bx.fill.solid(); bx.fill.fore_color.rgb = BG_SOFT; bx.line.fill.background()
    tf = bx.text_frame; tf.word_wrap = True
    tf.margin_left = tf.margin_right = Inches(0.18); tf.margin_top = Inches(0.12)
    tf.vertical_anchor = MSO_ANCHOR.TOP
    p = tf.paragraphs[0]; p.alignment = PP_ALIGN.LEFT; p.space_after = Pt(6)
    r = p.add_run(); r.text = "ผ่านเมื่อ"
    r.font.size, r.font.bold, r.font.name = Pt(22), True, TH
    r.font.color.rgb = TEAL_D
    for d in done:
        p = tf.add_paragraph(); p.alignment = PP_ALIGN.LEFT; p.space_after = Pt(6)
        r = p.add_run(); r.text = "-  " + d
        r.font.size, r.font.name = Pt(20), TH
        r.font.color.rgb = INK
    if anchor:
        p = tf.add_paragraph(); p.alignment = PP_ALIGN.LEFT; p.space_before = Pt(10)
        r = p.add_run(); r.text = "โจทย์ตั้ง  " + anchor
        r.font.size, r.font.bold, r.font.name = Pt(18), True, TH
        r.font.color.rgb = TEAL

    if note:
        nb = s.shapes.add_shape(1, Inches(0.75), Inches(6.45), Inches(11.85), Inches(0.62))
        nb.fill.solid(); nb.fill.fore_color.rgb = WARN_BG
        nb.line.color.rgb = WARN; nb.line.width = Pt(1)
        tf2 = nb.text_frame; tf2.word_wrap = True
        tf2.margin_left = Inches(0.18); tf2.vertical_anchor = MSO_ANCHOR.MIDDLE
        r = tf2.paragraphs[0].add_run(); r.text = note
        r.font.name, r.font.bold, r.font.size = TH, True, Pt(SZ["note"])
        r.font.color.rgb = WARN
    return s

#!/usr/bin/env bash
# รวมทุกบทเป็น PDF ไฟล์เดียว  ใช้ pandoc แปลงเป็น HTML แล้วให้ Chrome พิมพ์เป็น PDF
# เหตุที่ไม่ใช้ LaTeX  ตารางกว้างและโค้ดยาวจำนวนมากในคู่มือนี้ ตัดหน้าด้วยเบราว์เซอร์ได้เรียบร้อยกว่า
# ใช้:  bash manual/build_pdf.sh   (ต้องมี pandoc และ Google Chrome)
set -euo pipefail
cd "$(dirname "$0")"
OUT="คู่มือระบบ IoT Raspberry Pi ESP32 MQTT Node-RED.pdf"
TMP="$(mktemp -d)"
CHROME="${CHROME:-/Applications/Google Chrome.app/Contents/MacOS/Google Chrome}"

cat > "$TMP/style.css" <<'EOF'
@page { size: A4; margin: 18mm 16mm 18mm 16mm; }
body { font-family: "Sarabun", "TH Sarabun New", "Noto Sans Thai", sans-serif; font-size: 11pt; line-height: 1.55; color: #111; }
h1 { font-size: 20pt; border-bottom: 2px solid #333; padding-bottom: 4px; page-break-before: always; }
h1:first-of-type { page-break-before: avoid; }
h2 { font-size: 15pt; margin-top: 1.4em; }
h3 { font-size: 12.5pt; }
table { border-collapse: collapse; width: 100%; margin: .6em 0; font-size: 10pt; page-break-inside: auto; }
th, td { border: 1px solid #999; padding: 3px 6px; vertical-align: top; }
th { background: #eee; }
tr { page-break-inside: avoid; }
code { font-family: Menlo, monospace; font-size: 9pt; background: #f3f3f3; padding: 0 2px; }
pre { background: #f6f6f6; border: 1px solid #ddd; padding: 6px 8px; white-space: pre-wrap; word-break: break-all; page-break-inside: avoid; }
pre code { background: none; padding: 0; }
img { max-width: 100%; max-height: 120mm; display: block; margin: .6em auto; border: 1px solid #ccc; }
figcaption { text-align: center; font-size: 9.5pt; color: #444; }
.cover { text-align: center; padding-top: 70mm; page-break-after: always; }
.cover h1 { border: none; font-size: 26pt; page-break-before: avoid; }
EOF

cat > "$TMP/cover.md" <<'EOF'
<div class="cover">
<h1>คู่มือสร้างระบบ IoT วัดและควบคุมด้วย AI<br>ตั้งแต่ศูนย์จนใช้งานได้จริง</h1>
<p>Raspberry Pi + Docker + MQTT + Node-RED + InfluxDB + Grafana<br>Cloudflare Tunnel + ESP32 + Ollama</p>
<p>ต่อยอดจากหลักสูตร 69-NC-EN-13 การสร้างนวัตกรรมวัดและควบคุมด้วยปัญญาประดิษฐ์<br>มหาวิทยาลัยเทคโนโลยีราชมงคลล้านนา</p>
<p>ฉบับ ธันวาคม 2569</p>
</div>
EOF

# README เป็นบทนำ ตัดบรรทัดหัวเรื่องซ้ำกับปกออก
sed '1d' README.md | sed '1s/^/# บทนำและสารบัญ\n/' > "$TMP/00.md"
pandoc "$TMP/cover.md" "$TMP/00.md" [0-9][0-9]-*.md -f gfm -t html5 -s \
  --metadata title="คู่มือระบบ IoT" --css "$TMP/style.css" --resource-path=. \
  -V lang=th -o "$TMP/manual.html"
# ให้รูปหาไฟล์เจอจากโฟลเดอร์ชั่วคราว และซ่อนหัวเรื่องที่ pandoc ใส่ให้อัตโนมัติ
cp -R images "$TMP/images"
sed -i.bak -e 's#<header id="title-block-header">#<header id="title-block-header" style="display:none">#' "$TMP/manual.html"

"$CHROME" --headless=new --disable-gpu --no-pdf-header-footer --print-to-pdf="$TMP/out.pdf" "file://$TMP/manual.html" 2>/dev/null
mv "$TMP/out.pdf" "$OUT"
rm -rf "$TMP"
echo "สร้าง $OUT แล้ว"

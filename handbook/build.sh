#!/bin/bash
# build.sh — สร้าง main.pdf โดย build ใน local disk แล้ว copy กลับ
# เหตุผล: โปรเจกต์อยู่บน Google Drive ซึ่ง serve ไฟล์ aux/toc เป็น 0 ไบต์เป็นพักๆ
#         ระหว่าง build ทำให้สารบัญเพี้ยน การ build ใน /tmp แก้ปัญหานี้ถาวร
# วิธีใช้: bash build.sh
set -e
SRC="$(cd "$(dirname "$0")" && pwd)"
B="/tmp/esp32handbook_build"
OUT="คู่มืออบรม-ESP32-MQTT-NodeRED.pdf"

echo "[1/3] sync ไฟล์ build -> $B"
mkdir -p "$B"
rsync -a --delete --exclude='*.pdf' --exclude='*.aux' --exclude='*.toc' \
  --exclude='*.log' --exclude='*.out' --exclude='.DS_Store' "$SRC/" "$B/"

echo "[2/3] build XeLaTeX 3 passes"
cd "$B"
rm -f main.aux main.toc main.out
for i in 1 2 3; do
  xelatex -interaction=nonstopmode -halt-on-error main.tex > "/tmp/esp32handbook_pass$i.log" 2>&1 \
    || { echo "  pass $i ล้มเหลว ดู /tmp/esp32handbook_pass$i.log"; tail -30 "/tmp/esp32handbook_pass$i.log"; exit 1; }
done
PAGES=$(pdfinfo main.pdf | awk '/Pages/{print $2}')
ERR=$(grep -c '^!' "/tmp/esp32handbook_pass3.log" || true)

echo "[3/3] copy PDF กลับ ($PAGES หน้า, errors=$ERR)"
cp "$B/main.pdf" "$SRC/main.pdf"
cp "$B/main.pdf" "$SRC/$OUT"
sync
echo "เสร็จ: $OUT ($PAGES หน้า)"

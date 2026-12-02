"""สร้างกราฟเทียบเกณฑ์เดียวกับ Hysteresis -> images/hysteresis.png

ค่าจำลองแทน P1 ที่แกว่งรอบค่าตั้ง 50 มีระลอกเล็กซ้อนเพื่อให้เห็นการกระตุก
ตรรกะเดียวกับ function ในปฏิบัติการ 3.3 (BAND = 3)
"""
import pathlib
import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib import font_manager as fm

fp = [f for f in fm.findSystemFonts() if "THSarabunNew" in f.replace(" ", "") and "Bold" not in f]
if fp:
    fm.fontManager.addfont(fp[0])
    plt.rcParams["font.family"] = fm.FontProperties(fname=fp[0]).get_name()
plt.rcParams["font.size"] = 24

SET, BAND = 50, 3
t = np.linspace(0, 120, 600)
lvl = SET + 6 * np.sin(t / 9) + 1.4 * np.sin(t * 1.9)

out = np.zeros_like(t); s = 0
for i, v in enumerate(lvl):
    if not s and v >= SET + BAND: s = 1
    if s and v <= SET - BAND: s = 0
    out[i] = s
naive = (lvl >= SET).astype(int)

TEAL, WARN, MUT = "#0A6C7D", "#8E5410", "#4A585F"
fig, ax = plt.subplots(3, 1, figsize=(12, 6.2), sharex=True, gridspec_kw={"height_ratios": [3, 1, 1]})
ax[0].plot(t, lvl, color=TEAL, lw=2.5)
ax[0].axhline(SET, color=MUT, ls="--", lw=1.5)
ax[0].axhspan(SET - BAND, SET + BAND, color="#DEEFF2")
ax[0].text(122, 57, f"เปิดที่ {SET + BAND}", va="center", color=WARN)
ax[0].text(122, 50, f"ค่าตั้ง {SET}", va="center", color=MUT)
ax[0].text(122, 43, f"ปิดที่ {SET - BAND}", va="center", color=WARN)
ax[0].set_title("ค่ากระบวนการ P1 (ร้อยละ)", loc="left", color=MUT)
ax[0].set_ylim(40, 60)
ax[1].step(t, naive, color=WARN, where="post", lw=2)
ax[1].set_title(f"เกณฑ์เดียวที่ {SET}  สลับ {int(abs(np.diff(naive)).sum())} ครั้ง", loc="left", color=WARN)
ax[2].step(t, out, color=TEAL, where="post", lw=2)
ax[2].set_title(f"Hysteresis {SET - BAND} ถึง {SET + BAND}  สลับ {int(abs(np.diff(out)).sum())} ครั้ง", loc="left", color=TEAL)
for a in ax[1:]:
    a.set_yticks([0, 1]); a.set_yticklabels(["ดับ", "ติด"])
ax[2].set_xlabel("วินาที")
for a in ax:
    a.spines[["top", "right"]].set_visible(False)
fig.tight_layout()
out_path = pathlib.Path(__file__).parent / "images" / "hysteresis.png"
fig.savefig(out_path, dpi=130)
print(out_path)

"""Combine the two phone screenshots of the control page into one figure
with numbered markers. The numbers match the table in section 8 of the
project report.

Run from the repo root:  python docs/report/tools/phone_figure.py
"""
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

IMG = Path(__file__).resolve().parents[1] / "img"
TOP = IMG / "2026-12-12_phone_page_top.jpg"
BOTTOM = IMG / "2026-12-12_phone_page_bottom.jpg"
OUT = IMG / "2026-12-12_phone_page.jpg"

# Marker positions in original screenshot pixels (1220 x 2712).
MARKS_TOP = {
    1: (720, 200),    # sign-in popup "In ESP-NM anmelden"
    2: (608, 1145),   # LED ring preview
    3: (330, 1730),   # Colour
    4: (390, 1858),   # Brightness
    5: (1060, 2400),  # effect buttons (beside Custom)
    6: (440, 2508),   # Effect speed
}
MARKS_BOTTOM = {
    7: (85, 1617),    # Drive on/off
    8: (1160, 1617),  # Forward / Reverse
    9: (290, 1767),   # Speed slider
    10: (300, 2058),  # Set / Actual
    11: (310, 2190),  # Battery
    12: (1000, 2398), # STOP
}

R = 46          # marker radius in screenshot pixels
GAP = 60        # space between the two screenshots
PAD = 40


def font(size):
    for name in ("arialbd.ttf", "DejaVuSans-Bold.ttf"):
        try:
            return ImageFont.truetype(name, size)
        except OSError:
            pass
    return ImageFont.load_default()


def mark(img, marks):
    d = ImageDraw.Draw(img)
    f = font(int(R * 1.15))
    for n, (x, y) in marks.items():
        d.ellipse((x - R, y - R, x + R, y + R), fill=(230, 160, 0), outline=(255, 255, 255), width=6)
        d.text((x, y + 2), str(n), font=f, fill=(0, 0, 0), anchor="mm")
    return img


def main():
    a = mark(Image.open(TOP).convert("RGB"), MARKS_TOP)
    b = mark(Image.open(BOTTOM).convert("RGB"), MARKS_BOTTOM)
    w = a.width + b.width + GAP + 2 * PAD
    h = max(a.height, b.height) + 2 * PAD
    out = Image.new("RGB", (w, h), (255, 255, 255))
    out.paste(a, (PAD, PAD))
    out.paste(b, (PAD + a.width + GAP, PAD))
    out = out.resize((w // 2, h // 2), Image.LANCZOS)
    out.save(OUT, quality=85)
    print(f"wrote {OUT} {out.size}")


if __name__ == "__main__":
    main()

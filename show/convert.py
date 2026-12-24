from pathlib import Path
from PIL import Image

base = Path(__file__).resolve().parent
prog = Image.open(base / "code.ppm").convert("RGB")
bg = Image.open(base / "bg.ppm").convert("RGB")

prog_px = list(prog.getdata())
bg_px = list(bg.getdata())

limit = min(len(prog_px), len(bg_px))

for i in range(limit):
    pr, pg, pb = prog_px[i]
    br, bgc, bb = bg_px[i]
    nr = pr
    ng = pg if pr in (3, 4, 5, 6) else bgc
    nb = pb if pr == 5 else bb
    bg_px[i] = (nr, ng, nb)

w, h = bg.size
with open(base.parent / "program.ppm", "w", encoding="ascii") as f:
    f.write(f"P3\n{w} {h}\n255\n")
    for y in range(h):
        row = bg_px[y * w : (y + 1) * w]
        f.write("  ".join(f"{r} {g} {b}" for r, g, b in row) + "\n")
"""Renders the images for the README with dist/NeonBase.exe. Needs Pillow. Nothing is captured from the screen."""
import glob, os, shutil, subprocess, sys, tempfile
sys.dont_write_bytecode = True
from PIL import Image, ImageDraw, ImageFont

DOCS = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(DOCS)
sys.path.insert(0, ROOT)
import rooms
WIDTH = {r["key"]: r["w"] for r in rooms.ROOMS}
BACK, H, GAP = (7, 6, 15), 44, 3


def record(tmp, keys, seconds, script, **settings):
    """Frames of the base, each as {room: image}."""
    exe = os.path.join(tmp, "NeonBase.exe")
    shutil.copy(os.path.join(ROOT, "dist", "NeonBase.exe"), exe)
    ini = {"language": "en", "residents": 12, "pet": "none", "daytime": "night", "roomGap": 2, "rooms": ",".join(keys), **settings}
    with open(os.path.join(tmp, "NeonBase.ini"), "w") as f: f.write("[NeonBase]\n" + "".join(f"{k}={v}\n" for k, v in ini.items()))
    subprocess.run([exe, "--record", os.path.join(tmp, "f"), str(H), str(seconds), script], check=True)
    frames = []
    for name in sorted(glob.glob(os.path.join(tmp, "f*.png"))):
        with Image.open(name) as im: strip = im.convert("RGB")
        os.remove(name); x, cut = 0, {}
        for k in keys: cut[k] = strip.crop((x, 0, x + WIDTH[k], H)); x += WIDTH[k] + 2
        frames.append(cut)
    return frames


def layout(frame, rows, zoom):
    width = max(sum(WIDTH[k] for k in row) + GAP * (len(row) + 1) for row in rows)
    art = Image.new("RGB", (width, len(rows) * (H + GAP) + GAP), BACK)
    for n, row in enumerate(rows):
        x = (width - sum(WIDTH[k] for k in row) - GAP * (len(row) - 1)) // 2
        for k in row: art.paste(frame[k], (x, GAP + n * (H + GAP))); x += WIDTH[k] + GAP
    return art.resize((art.width * zoom, art.height * zoom), Image.Resampling.NEAREST)


def gif(name, images):
    pick = images[:: max(1, len(images) // 6)]
    sheet = Image.new("RGB", (images[0].width, images[0].height * len(pick)))
    for n, im in enumerate(pick): sheet.paste(im, (0, n * im.height))
    pal = sheet.quantize(256, Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    out = [im.quantize(palette=pal, dither=Image.Dither.NONE) for im in images]
    path = os.path.join(DOCS, name)
    out[0].save(path, save_all=True, append_images=out[1:], duration=80, loop=0, optimize=True)
    print(name, out[0].size, os.path.getsize(path) // 1024, "KB")


ROWS = [["pc", "lounge", "bedroom", "toilet"], ["gaming", "cinema", "kitchen", "plants"], ["lab", "clinic", "armory", "datacenter"], ["security", "club", "garage", "roof"]]
with tempfile.TemporaryDirectory() as tmp:
    # The pop-out window with all rooms
    cast = "0:pc:go:0:0;0:pc:go:2:1;0:lounge:go:1:2;0:gaming:go:0:3;0:kitchen:go:0:4;0:kitchen:go:2:5;0:armory:go:2:6;0:security:go:0:7;0:club:go:0:8;0:club:go:2:9;0:lab:go:0:10;0:garage:go:1:11;1:roof:95:42"
    frames = record(tmp, sum(ROWS, []), 8, cast, pet="all")
    gif("popout.gif", [layout(f, ROWS, 2) for f in frames[6:]])

    # A part of the taskbar
    row = ["pc", "lounge", "kitchen"]
    frames = record(tmp, row, 9, "0:pc:go:0:0;0:pc:go:2:1;0:lounge:go:1:2;0:lounge:go:2:3;0:kitchen:go:0:4;0:kitchen:go:1:5;3:lounge:go:4:6", pet="cat", residents=7)
    gif("taskbar.gif", [layout(f, [row], 2) for f in frames[6:]])

    # Light, blinds, sleeping, WC sign, film, alarm
    rows = [["bedroom", "toilet", "cinema"], ["garage", "datacenter", "club"]]
    script = ("0:bedroom:go:1:0;0:toilet:go:1:1;0:cinema:go:3:4;1.5:bedroom:40:20;3.5:bedroom:40:20;4.5:bedroom:100:10;6.5:bedroom:100:10;8:bedroom:go:0:0;"
              "2:toilet:go:0:1;7:toilet:go:1:1;2.5:cinema:go:1:4;0:garage:go:0:2;1:garage:72:33;0:datacenter:go:2:3;7:datacenter:98:20;3:club:104:9")
    frames = record(tmp, sum(rows, []), 15, script, residents=5)
    gif("interactions.gif", [layout(f, rows, 2) for f in frames[6:]])

    # Times of day
    row = ["lounge", "kitchen", "roof"]
    parts = [(t, layout(record(tmp, row, 1, "0:lounge:go:1:0;0:lounge:go:2:1;0:kitchen:go:0:2;0:roof:go:1:3", daytime=d, residents=4)[-1], [row], 2)) for t, d in (("Night", "night"), ("Morning", "morning"), ("Day", "day"), ("Evening", "evening"))]
    w, h = parts[0][1].size
    sheet = Image.new("RGB", (w, (h + 26) * len(parts)), BACK); draw = ImageDraw.Draw(sheet); font = ImageFont.truetype("segoeui.ttf", 16)
    for n, (t, im) in enumerate(parts): draw.text((8, n * (h + 26) + 3), t, font=font, fill=(230, 236, 255)); sheet.paste(im, (0, n * (h + 26) + 26))
    sheet.save(os.path.join(DOCS, "time-of-day.png"), optimize=True); print("time-of-day.png", sheet.size)

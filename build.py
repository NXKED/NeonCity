"""Baut dist/NeonBase.exe. Braucht Pillow und llvm-mingw (clang für Windows)."""
import base64, glob, io, os, shutil, subprocess, sys, tempfile
sys.dont_write_bytecode = True
from PIL import Image
os.chdir(os.path.dirname(os.path.abspath(__file__)))
import art, rooms, settings

# ── Bilder in einen Atlas packen ──
sprites = [(f"CHAR{i}", art.character(c)) for i, c in enumerate(art.CAST)] + list(art.pets())
sprites += list(rooms.SPR.items()) + [("BG_" + r["key"], r["bg"].im) for r in rooms.ROOMS]
W, place, x, y, h = 1024, [], 0, 0, 0
for name, im in sorted(sprites, key=lambda s: -s[1].height):
    assert im.width <= W, name
    if x + im.width > W: x, y, h = 0, y + h, 0
    place.append((name, x, y, im)); x += im.width; h = max(h, im.height)
atlas = Image.new("RGBA", (W, y + h))
for name, px, py, im in place: atlas.paste(im, (px, py))
buf = io.BytesIO(); atlas.save(buf, "PNG", optimize=True)
b64 = base64.b64encode(buf.getvalue()).decode()
names = {p[0] for p in place}

# ── Raumdaten als C++-Tabellen ──
def color(c): return "0xFF" + ("%02X%02X%02X" % tuple(c[:3]) if isinstance(c, tuple) else c)
def items(room):
    seen, out = {}, []
    for name, x, y, layer, frames, speed in room["items"]:
        spot = -1
        if "#" in name: name, spot = name.split("#")
        elif name in ("@PC", "CUSHIONED_BENCH"): spot = seen.get(name, 0); seen[name] = spot + 1
        need = ["PC_ON", "PC_FRONT_OFF"] if name == "@PC" else [name + "_ON", name + "_OFF"] if spot != -1 and name != "CUSHIONED_BENCH" else [name]
        assert names.issuperset(need), (room["key"], name)
        out.append(f'{{"{name}", {x}, {y}, {layer}, {frames}, {max(1, speed)}, {spot}}}')
    return ", ".join(out)
def effect(e):
    k = e[0]
    if k == "sky": return '{FxKind::Sky, %d, %d, %d, %d, 0, %d, false, ""}' % (*e[1:5], e[5] if len(e) > 5 else 0)
    if k == "leds": return '{FxKind::Leds, %d, %d, %d, %d, 0, 0, false, ""}' % e[1:]
    if k == "clock": return '{FxKind::Clock, %d, %d, 0, 0, 0, 0, false, ""}' % e[1:]
    return f"{{FxKind::Glow, {e[1]}, {e[2]}, {e[3]}, {e[4]}, {color(e[5])}, {e[6]}, {str(bool(e[7])).lower()}, \"{e[8] if len(e) > 8 else ''}\"}}"
def room(r):
    spots = ", ".join(f"{{{x}, Pose::{p.capitalize()}, {str(bool(f)).lower()}, {t}, \"{use[0] if use else ''}\"}}" for x, p, f, t, *use in r["spots"])
    return (f'    {{L"{r["key"]}", L"{r["de"]}", L"{r["en"]}", "BG_{r["key"]}", {r["w"]}, {color(r["neon"])},\n'
            f'     {{{items(r)}}},\n     {{{", ".join(map(effect, r["fx"]))}}},\n     {{{spots}}}}},')

src = "".join(open(f"src/{f}.cpp", encoding="utf8").read() + "\n" for f in ("1_base", "2_gfx", "3_world", "4_bar", "4b_popout", "5_main"))
for mark, text in {
    "//@@SETTINGS_CPP@@": settings.cpp(),
    "//@@ATLAS_B64@@": "\n".join(f'    "{b64[i:i + 120]}"' for i in range(0, len(b64), 120)),
    "//@@ATLAS_TAB@@": "\n".join(f'    {{"{n}", {px}, {py}, {im.width}, {im.height}}},' for n, px, py, im in place),
    "//@@ROOMS@@": "\n".join(map(room, rooms.ROOMS)),
}.items():
    assert src.count(mark) == 1, mark
    src = src.replace(mark, text)

# ── Übersetzen ──
cxx = os.environ.get("CXX") or shutil.which("x86_64-w64-mingw32-clang++") or next(iter(glob.glob(r"C:\Program Files\Windhawk\Compiler\bin\clang++.exe")), None)
if not cxx: sys.exit("No compiler found. Install llvm-mingw:  winget install MartinStorsjo.LLVM-MinGW.UCRT")
os.makedirs("dist", exist_ok=True)
exe = sys.argv[1] if len(sys.argv) > 1 else "dist/NeonBase.exe"  # anderer Name, falls das Programm gerade läuft
if os.environ.get("NEON_TEST"): src = src.replace("TaskbarNeonBase", "TaskbarNeonTest")  # neben einer laufenden Fassung testen
with tempfile.TemporaryDirectory() as tmp:
    cpp = os.path.join(tmp, "NeonBase.cpp")
    with open(cpp, "w", encoding="utf8") as f: f.write(src)
    r = subprocess.run([cxx, "-x", "c++", "-std=c++23", "-target", "x86_64-w64-mingw32", "-DUNICODE", "-D_UNICODE", "-DWINVER=0x0A00",
                        "-D_WIN32_WINNT=0x0A00", "-D_WIN32_IE=0x0A00", "-DNTDDI_VERSION=0x0A000008", "-D__USE_MINGW_ANSI_STDIO=0", "-O2", "-Wall", cpp,
                        "-static", "-municode", "-mwindows", "-s", "-o", exe,
                        "-lole32", "-loleaut32", "-luuid", "-lgdi32", "-lgdiplus", "-lshell32", "-luser32", "-lshlwapi"],
                       capture_output=True, text=True, encoding="utf8", errors="replace")
print((r.stdout + r.stderr)[:5000])
print("FAILED" if r.returncode else f"OK: {exe}, {os.path.getsize(exe) // 1024} KB")
sys.exit(r.returncode)

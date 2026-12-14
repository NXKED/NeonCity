"""Alle Räume der Basis: Hintergrund, Möbel, Animationen und Plätze, komplett aus Code gezeichnet.
Koordinaten: 44 Zeilen hoch, y = 0 ist die Decke, der Boden beginnt bei y = 24."""
import math, random
from PIL import Image
import art
from art import Pad, mix, rgb, CY, MG, YE, GR, D0, D1, D2, D3
D4, VI, OR, RE, WH = "7C88B8", "A46BFF", "FFB13F", "FF5468", "E6ECFF"
H, UP, FY = 44, 16, 24  # UP: zusätzliche Wand nach oben für hohe Taskleisten

SPR = {}      # Name -> Bild; Animationen: Bilder nebeneinander
def spr(name, p, n=1): SPR[name] = p.im if isinstance(p, Pad) else p; return name
def anim(name, n, w, h, draw):
    im = Image.new("RGBA", (w * n, h))
    for i in range(n):
        p = Pad(w, h); draw(p, i); im.paste(p.im, (i * w, 0))
    SPR[name] = im; return name
def box(p, x, y, w, h, c, hi=None, lo=None):  # Kasten mit Kontur, Licht oben, Schatten unten
    p.r(x, y, w, h, D0); p.r(x + 1, y + 1, w - 2, h - 2, c)
    if hi: p.r(x + 1, y + 1, w - 2, 1, hi)
    if lo: p.r(x + 1, y + h - 2, w - 2, 1, lo)

# ── Hintergründe ──
def background(w, wall, floor, neon, style, tile, seed):
    rnd = random.Random(seed); p = Pad(w, H + UP)
    W, F, N = rgb(wall), rgb(floor), rgb(neon)
    for y in range(UP + FY):
        t = (y - UP) / FY; p.r(0, y, w, 1, mix(mix(W, (255, 255, 255), .05), (6, 4, 18), max(0, min(.55, .1 + .45 * t))))
    def shade(x, y, ww, hh, t, c=(0, 0, 0)):
        for j in range(y, y + hh):
            for i in range(max(0, x), min(w, x + ww)): p.im.putpixel((i, j), mix(p.im.getpixel((i, j))[:3], c, t) + (255,))
    if style == "panel":
        for x in range(0, w, 24):
            shade(x, 0, 1, UP + FY, .45); shade(x + 1, 0, 1, UP + FY, .12, (200, 210, 255))
            for y in (UP + 3, UP + 18): shade(x + 3, y, 1, 1, .4, (200, 210, 255)); shade(x + 21, y, 1, 1, .4, (200, 210, 255))
        shade(0, UP + 14, w, 1, .35)
    elif style == "tile":
        for y in range(0, UP + FY, 5): shade(0, y, w, 1, .28)
        for y in range(0, UP + FY, 5):
            for x in range((y // 5 % 2) * 3, w, 6): shade(x, y, 1, 5, .28)
        for _ in range(w // 5): shade(rnd.randrange(w), rnd.randrange(UP + FY), 3, 1, .25, (220, 240, 255))
    elif style == "metal":
        for y in range(1, UP + FY, 4): shade(0, y, w, 1, .3); shade(0, y + 1, w, 1, .1, (200, 210, 255))
        for x in range(0, w, 38): shade(x, 0, 2, UP + FY, .4); shade(x + 2, 0, 1, UP + FY, .15, (200, 210, 255))
    elif style == "hex":
        for y in range(0, UP + FY, 4):
            for x in range((y // 4 % 2) * 4, w, 8): shade(x, y, 4, 1, .3); shade(x - 1, y + 1, 1, 2, .3); shade(x + 4, y + 1, 1, 2, .3)
    elif style == "soft":
        for x in range(0, w, 8): shade(x, 0, 4, UP + FY, .1)
    for y in range(FY, H):  # Boden mit Spiegelung der Neonleiste
        for x in range(w):
            k = y - FY; g = .55 + rnd.random() * .08
            if tile == "check": g *= 1.25 if (x // 8 + k // 5) % 2 else .85
            elif tile == "plank": g *= .6 if k % 5 == 0 or (x + k // 5 * 13) % 26 == 0 else 1
            elif tile == "grate": g *= .55 if (x + k) % 4 == 0 else 1.1 if (x + k) % 4 == 1 else .9
            elif tile == "tile": g *= .6 if x % 9 == 0 or k % 5 == 0 else 1.1
            elif tile == "carpet": g *= .9 + .2 * ((x * 3 + k * 5) % 7 < 3)
            c = tuple(min(255, int(v * g)) for v in F)
            p.im.putpixel((x, UP + y), mix(c, N, max(0, .3 - .03 * k)) + (255,))
    p.r(0, UP + FY - 2, w, 1, D0); p.r(0, UP + FY - 1, w, 1, neon)
    for k in range(1, 6): shade(0, UP + FY - 2 - k, w, 1, .3 - k * .05, N)
    p.r(0, UP, w, 1, mix(W, (0, 0, 0), .6))
    return p

# ── Gemeinsame Möbel ──
for k, v in art.furniture().items(): SPR[k] = v
SPR["PC_ON"] = Image.new("RGBA", (54, 23))
for i in range(3): SPR["PC_ON"].paste(SPR[f"PC_FRONT_ON_{i + 1}"], (i * 18, 0))
for i in (1, 2, 3): del SPR[f"PC_FRONT_ON_{i}"]

def d_lamp(p, i):  # Deckenlicht
    p.r(0, 0, 22, 1, D0); p.r(2, 1, 18, 1, WH); p.r(1, 1, 1, 1, D3); p.r(20, 1, 1, 1, D3)
anim("LAMP", 1, 22, 2, d_lamp)
def d_holo(p, i):  # großes Wand-Display: Stadtkarte mit Wegpunkten
    box(p, 0, 0, 40, 17, "08222E"); p.r(1, 1, 38, 1, CY); p.r(1, 15, 38, 1, "127A92")
    for x, h in ((4, 5), (7, 8), (10, 4), (14, 9), (18, 6), (21, 10), (25, 5), (28, 7)): p.r(x, 14 - h, 2, h, "125E74"); p.r(x, 14 - h, 2, 1, "4CD8F0")
    k = i * 3; p.r(3 + k, 12, 2, 1, MG); p.r(32, 3, 5, 1, GR); p.r(32, 5, 3 + i % 3, 1, GR); p.r(32, 7, 5 - i % 2, 1, YE); p.r(32, 9, 2 + i % 4, 1, MG)
    p.r(3 + (i * 7) % 28, 3 + i % 3, 1, 1, WH)
anim("HOLOMAP", 8, 40, 17, d_holo)
def d_vend(p, i):  # Getränkeautomat
    box(p, 0, 0, 18, 33, "5A1E4A", "B04488"); p.r(2, 3, 14, 4, MG); p.r(4, 4, 10, 1, "FFD0EC" if i != 3 else MG)
    p.r(2, 8, 10, 17, "0B1A2C")
    for r in range(4):
        for c in range(3): p.r(3 + c * 3, 9 + r * 4, 2, 3, [CY, GR, YE, MG, OR, VI][(r * 2 + c) % 6]); p.r(3 + c * 3, 9 + r * 4, 2, 1, WH)
    p.r(13, 10, 3, 4, "10304A"); p.r(13, 10, 3, 1, GR if i % 2 else CY); p.r(13, 16, 3, 1, D4); p.r(13, 18, 3, 1, D4)
    p.r(3, 27, 12, 3, D0); p.r(3, 27, 12, 1, "2A0C22"); p.r(1, 31, 16, 1, "35102C")
anim("VENDING", 4, 18, 33, d_vend)
p = Pad(20, 31)  # Barhocker-Tisch mit Ramen
box(p, 2, 12, 16, 4, "3A4272", D4); p.r(9, 16, 2, 13, D3); p.r(5, 29, 10, 2, D0); p.r(5, 29, 10, 1, MG); p.r(5, 9, 7, 3, RE); p.r(5, 8, 7, 1, "FFE2B0"); p.r(13, 5, 1, 7, "C8A060")
spr("RAMEN", p)
def d_steam(p, i):
    for k in range(3):
        y = (9 - (i * 2 + k * 3) % 10); p.r(1 + k * 2 + (y // 2) % 2, y, 1, 1, "C8D4FF", 60 + y * 12)
anim("STEAM", 5, 8, 10, d_steam)

# ── Schlafzimmer ──
p = Pad(60, 22)  # Bett von der Seite
box(p, 0, 0, 5, 21, "4A2A74", "8A5CD0"); box(p, 3, 10, 55, 8, "2C2148", "54408A"); p.r(4, 7, 52, 4, "C8CCE8"); p.r(4, 7, 52, 1, WH)
box(p, 5, 3, 13, 6, "E6ECFF", "FFFFFF", "A8B0D8"); box(p, 55, 8, 5, 13, "4A2A74", "8A5CD0"); p.r(5, 18, 50, 1, VI); p.r(6, 19, 48, 1, "5A34A0", 160); p.r(8, 20, 44, 1, "3A2070", 110)
spr("BED", p)
def blanket(on):
    p = Pad(40, 15)
    for x in range(40):
        t = 4 - round(3.4 * math.sin(min(1, x / 26) * math.pi)) if on and x < 26 else 4
        if on and 28 < x < 36: t = 2
        p.r(x, t, 1, 14 - t, "2A66A8"); p.r(x, t, 1, 1, "7CC8FF"); p.r(x, t - 1, 1, 1, D0)
        if x % 7 == 3: p.r(x, t + 2, 1, 10 - t + 1, "1F4E86")
    p.r(0, 3 if on else 4, 4, 9, "9AD4FF"); p.r(0, 13, 40, 1, "16365E"); p.r(39, 3, 1, 11, D0)
    return p
spr("BLANKET_ON", blanket(True)); spr("BLANKET_OFF", blanket(False))
p = Pad(14, 25)  # Nachttisch mit Lampe
box(p, 0, 13, 14, 12, "3B2C5E", "7A60B8"); p.r(3, 17, 8, 1, D0); p.r(3, 21, 8, 1, D0); p.r(6, 18, 2, 1, YE); p.r(6, 22, 2, 1, YE); p.r(6, 8, 2, 5, D3); p.r(3, 2, 8, 6, "FFB878"); p.r(4, 1, 6, 1, "FFE2B0"); p.r(3, 7, 8, 1, "D07838")
spr("NIGHTSTAND", p)
p = Pad(26, 35)  # Schrank mit Leuchtfuge und offenen Fächern
box(p, 0, 0, 26, 35, "33265A", "6A50A8"); p.r(12, 2, 2, 31, D0); p.r(12, 2, 1, 31, MG); p.r(9, 16, 2, 4, D4); p.r(15, 16, 2, 4, D4); p.r(3, 4, 7, 1, "4A3880"); p.r(16, 4, 7, 1, "4A3880"); p.r(3, 30, 7, 1, "241A44"); p.r(16, 30, 7, 1, "241A44"); p.r(2, 34, 22, 1, "5A1A44")
spr("WARDROBE", p)
p = Pad(15, 16); box(p, 0, 0, 15, 16, "1A0C30"); p.art(2, 2, ["...ppp.....", "..ppppp....", ".pp.p.pp...", ".ppppppp...", "..pp.pp....", "..ppppp....", "...p.p.....", "...........", "ccccccccccc", ".c.ccc.cc.."], {"p": rgb(MG), "c": rgb(CY)}); spr("POSTER_SKULL", p)
p = Pad(20, 3); p.r(0, 0, 20, 3, "6A2A78"); p.r(0, 0, 20, 1, "B050C0"); [p.r(x, 1, 1, 1, "D890E8") for x in range(2, 20, 4)]; spr("RUG", p)
p = Pad(10, 9); p.art(0, 0, [".oo....oo.", "opjo..ojpo", "opjjoojjpo", ".ojjjjjjo.", ".ojwjjwjo.", ".ojjnnjjo.", "..ojjjjo..", ".ojjjjjjo.", ".oooooooo."], {"o": rgb(D0), "j": rgb("9AA6D8"), "p": rgb(MG), "w": rgb(D0), "n": rgb(MG)}); spr("PLUSH", p)

# ── Toilette ──
def stall(shut):
    p = Pad(28, 38); box(p, 0, 0, 28, 38, "20485A", "58A8C0")
    if shut:
        p.r(3, 5, 22, 32, "2C6478"); p.r(3, 5, 22, 1, "7CD0E4"); p.r(3, 5, 1, 32, "4C98B0"); p.r(21, 20, 2, 3, WH); p.r(6, 9, 13, 1, "3F8298"); p.r(6, 30, 13, 1, "1E4A5C"); p.r(4, 36, 20, 1, D0); p.r(19, 2, 5, 2, RE)
    else:
        p.r(3, 5, 22, 32, "0E2230"); p.r(3, 5, 4, 32, "2C6478"); p.r(6, 5, 1, 32, "7CD0E4"); p.r(19, 2, 5, 2, GR)
        box(p, 13, 15, 10, 8, "DCE6F4", "FFFFFF", "A8B8D0"); p.r(15, 17, 2, 1, CY); box(p, 10, 23, 13, 4, "F2F6FF", "FFFFFF"); box(p, 12, 26, 9, 9, "C8D4E8", None, "90A0BC"); p.r(9, 13, 2, 4, WH); p.r(8, 12, 4, 1, D4)
        p.r(11, 27, 1, 1, CY)
    return p
spr("STALL_ON", stall(True)); spr("STALL_OFF", stall(False))
p = Pad(22, 33)  # Waschbecken mit Leuchtspiegel
box(p, 2, 0, 18, 14, "3A7C92", CY); p.r(3, 2, 16, 11, "173C4C"); p.r(5, 3, 2, 7, "3F8CA4"); p.r(8, 3, 1, 9, "2C6A80"); p.r(3, 13, 16, 1, CY)
p.r(10, 16, 2, 4, D4); p.r(10, 16, 5, 1, D4); box(p, 0, 20, 22, 6, "E2EAF8", "FFFFFF", "A0B0CC"); box(p, 7, 26, 8, 7, "B0BED8", None, "8090B0"); p.r(2, 17, 3, 3, GR); p.r(3, 16, 1, 1, WH)
spr("SINK", p)
p = Pad(6, 12); p.r(0, 0, 6, 1, D4); p.r(1, 1, 4, 10, MG); p.r(1, 1, 1, 10, "FF8AC8"); p.r(1, 9, 4, 1, WH); spr("TOWEL", p)
p = Pad(13, 7); box(p, 0, 0, 13, 7, "0A1A24"); p.art(2, 1, ["c.c.c.ccc", "c.c.c.c..", "c.c.c.c..", "ccccc.c..", ".c.c..ccc"], {"c": rgb(CY)}); spr("WC_SIGN", p)

# ── Gaming ──
def d_race(p, i):  # Rennspiel auf der großen Leinwand
    box(p, 0, 0, 58, 22, "140A2C"); p.r(1, 1, 56, 1, MG)
    for y in range(2, 11): p.r(1, y, 56, 1, mix(rgb("1E0C48"), rgb("E0408C"), (y - 2) / 9))
    for y in range(6): p.r(29 - [3, 5, 6, 6, 6, 6][y], 5 + y, 2 * [3, 5, 6, 6, 6, 6][y], 1, mix(rgb("FFE070"), rgb("FF5A8C"), y / 6))
    for x, h in ((3, 4), (7, 6), (12, 3), (42, 5), (46, 3), (51, 6)): p.r(x, 11 - h, 4, h, "2A1050")
    p.r(1, 11, 56, 10, "180A34")
    for k in range(6):
        y = 11 + k * k * .28 + (i / 6) * (k * .56 + .28)
        if y < 21: p.r(1, int(y), 56, 1, "7A2CA0")
    for s in (-1, 1):
        for y in range(10): p.r(int(29 + s * (2 + y * 2.1)), 11 + y, 1, 1, CY)
    for y in range(0, 10, 1):
        if (y * y // 6 + i) % 3 == 0: p.r(29, 11 + y, 1, 1, WH)
    cx = 29 + [0, 1, 2, 1, 0, -1][i]; p.r(cx - 4, 16, 9, 3, RE); p.r(cx - 2, 15, 5, 1, "FF9AA8"); p.r(cx - 4, 19, 2, 1, D0); p.r(cx + 3, 19, 2, 1, D0); p.r(cx - 4, 17, 1, 1, YE); p.r(cx + 4, 17, 1, 1, YE)
    p.r(3, 3, 8, 1, GR); p.r(48, 3, 4 + i % 4, 1, YE)
anim("RACE", 6, 58, 22, d_race)
def cabinet(body, hi, kind):
    def d(p, i):
        box(p, 0, 0, 19, 36, body, hi); p.r(2, 2, 15, 5, hi); p.r(4, 3, [9, 11, 9, 7][i], 2, WH); p.r(2, 8, 15, 12, D0); p.r(3, 9, 13, 10, "060418")
        if kind == 0:
            for r in range(2):
                for c in range(4): p.r(4 + c * 3 + i % 2, 10 + r * 3, 2, 2, GR if r else MG)
            p.r(6 + i * 2, 17, 3, 1, CY); p.r(7 + i * 2, 16 - i, 1, 1, WH)
        else:
            p.r(3, 18, 13, 1, "3A2A70"); p.r(4 + i, 14, 2, 4, CY); p.r(4 + i, 13, 2, 1, "F0C0A0"); p.r(12 - i // 2, 14, 2, 4, RE); p.r(12 - i // 2, 13, 2, 1, "F0C0A0"); p.r(4, 10, 5, 1, YE); p.r(11, 10, 4 - i // 2, 1, YE)
            if i == 2: p.r(8, 14, 3, 2, WH)
        p.r(1, 20, 17, 4, hi); p.r(1, 23, 17, 1, D0); p.r(5, 19, 1, 2, WH); p.r(4, 18, 3, 1, RE); p.r(10, 21, 1, 1, GR); p.r(12, 21, 1, 1, YE); p.r(14, 21, 1, 1, RE); p.r(3, 27, 13, 6, mix(rgb(body), (0, 0, 0), .35)); p.r(7, 28, 2, 3, YE); p.r(11, 28, 2, 3, YE); p.r(2, 34, 15, 1, hi)
    return d
anim("ARCADE_A", 4, 19, 36, cabinet("2A3C9A", CY, 0)); anim("ARCADE_B", 4, 19, 36, cabinet("8A2A5A", MG, 1))
def bean(c, hi):
    p = Pad(22, 13)
    for y, (x, w) in enumerate(((7, 8), (4, 14), (3, 16), (2, 18), (1, 20), (1, 20), (0, 22), (0, 22), (0, 22), (0, 22), (0, 22), (1, 20), (3, 16))): p.r(x, y, w, 1, D0); p.r(x + 1, y, w - 2, 1, c)
    p.r(6, 1, 9, 1, hi); p.r(3, 4, 3, 1, hi); p.r(5, 9, 12, 1, mix(rgb(c), (0, 0, 0), .35)); return p
spr("BEAN_A", bean("6A3CC0", "A884F0")); spr("BEAN_B", bean("1C8C8C", "6AE0D8"))
p = Pad(16, 24)  # Konsole und Spieleregal
box(p, 0, 0, 16, 24, "1E2040", D3)
for r in range(3): p.r(1, 7 + r * 8 - 1, 14, 1, D3); [p.r(2 + c * 2, 2 + r * 8, 1, 4, [CY, MG, YE, GR, VI, OR][(c + r * 2) % 6]) for c in range(6)]
spr("GAMESHELF", p)

# ── Pflanzenraum ──
def plant(p, x, y, s, c, hi):  # kleine Pflanze, y = Boden
    p.r(x + 1, y - s, 1, s, mix(rgb(c), (0, 0, 0), .4))
    for k in range(s):
        if k % 2 == 0: p.r(x - (k % 4 == 0), y - k - 1, 2, 1, c); p.r(x + 2, y - k - 2, 2, 1, c); p.r(x + 3, y - k - 2, 1, 1, hi)
    p.r(x, y - s - 1, 3, 1, hi)
p = Pad(46, 36)  # Regal mit UV-Röhren
p.r(0, 0, 2, 36, D3); p.r(44, 0, 2, 36, D3)
for t, (y, cs) in enumerate(((1, ("2FBF6E", "58D88A", "2FBF6E", "9AE060")), (18, ("38B8A0", "2FBF6E", "C060D8", "58D88A")))):
    p.r(2, y, 42, 1, D0); p.r(4, y + 1, 38, 1, "FF8AE8"); p.r(2, y + 12, 42, 5, D0); p.r(3, y + 13, 40, 3, "2E3A5C"); p.r(3, y + 13, 40, 1, D4); p.r(5, y + 12, 36, 1, "5A3A28")
    for k in range(6): plant(p, 5 + k * 6, y + 12, (4, 6, 5, 7, 4, 6)[(k + t * 2) % 6], cs[k % 4], "C8FFD8")
    for k in range(3): p.r(8 + k * 12, y + 15, 2, 1, GR)
spr("GROWRACK", p)
def d_tree(p, i):  # leuchtender Baum im Glaszylinder
    box(p, 0, 0, 26, 38, "0C2C38"); p.r(0, 0, 26, 4, D0); p.r(1, 1, 24, 2, D3); p.r(3, 2, 20, 1, GR); p.r(0, 32, 26, 6, D0); p.r(1, 33, 24, 4, D2); p.r(1, 33, 24, 1, GR); p.r(4, 35, 3, 1, CY); p.r(9, 35, 2, 1, YE)
    p.r(12, 18, 3, 14, "7A4A78"); p.r(12, 18, 1, 14, "B070A8"); p.r(9, 20, 3, 1, "7A4A78"); p.r(15, 22, 3, 1, "7A4A78"); p.r(10, 30, 7, 2, "5A3458")
    for x, y, w, h in ((7, 8, 12, 9), (4, 11, 8, 7), (15, 12, 8, 7), (9, 5, 8, 5)): p.r(x, y, w, h, "E05AA8"); p.r(x + 1, y, w - 3, 1, "FFB0DC"); p.r(x, y + h - 1, w, 1, "9A3078")
    for k in range(5): p.r(5 + (k * 5 + 2) % 17, 6 + (k * 7) % 11, 2, 1, "FFD0F0")
    for k in range(3): p.r(5 + (k * 8 + i) % 16, 18 + (i * 2 + k * 5) % 13, 1, 1, "FFB0DC")
    p.r(2, 5, 1, 26, "4C9CB0"); p.r(23, 6, 1, 20, "2C6C80")
anim("TREE", 7, 26, 38, d_tree)
def d_vine(p, i):
    for k, (x, l) in enumerate(((1, 9), (5, 14), (10, 7), (15, 12), (20, 16), (25, 8), (30, 11))):
        for y in range(l): o = 1 if (y + k + i) % 6 < 3 else 0; p.r(x + o, y, 1, 1, "1F9C5C"); (y % 3 == 0) and p.r(x + o + (1 if y % 2 else -1), y, 1, 1, "6AF09A")
        p.r(x, l, 2, 1, [MG, YE, CY][k % 3])
anim("VINES", 2, 34, 18, d_vine)
p = Pad(36, 13)  # Pflanztrog vorn
box(p, 0, 6, 36, 7, "3A4470", D4); p.r(1, 11, 34, 1, GR); p.r(2, 5, 32, 2, "4A2E20")
for k in range(8): plant(p, 2 + k * 4, 5, (2, 3, 2, 4, 3, 2, 3, 2)[k], "3FD07C", "B8FFD0")
spr("TROUGH", p)
p = Pad(14, 18)  # Wassertank
box(p, 0, 0, 14, 18, "1C5C8C", "8CE0FF"); p.r(2, 4, 10, 11, "2C9CD8"); p.r(2, 4, 10, 1, "B8F0FF"); p.r(3, 6, 1, 7, "8CE0FF"); p.r(5, 16, 4, 1, GR); spr("WATERTANK", p)

# ── Chemielabor ──
p = Pad(82, 18)  # Labortisch (vor der Figur)
box(p, 0, 0, 82, 4, "B8C4E0", "FFFFFF", "8090B0"); box(p, 1, 3, 80, 15, "2A3C5E", None, "1A2640")
for x in (4, 31, 58): p.r(x, 6, 20, 9, "35507C"); p.r(x, 6, 20, 1, "5A7CB0"); p.r(x + 8, 9, 4, 1, GR)
p.r(1, 16, 80, 1, GR); spr("LABBENCH", p)
def d_glass(p, i):  # Glasgeräte auf dem Tisch
    g = "A8E8F0"
    p.r(2, 8, 7, 6, GR); p.r(1, 12, 9, 2, GR); p.r(4, 3, 3, 5, g, 150); p.r(3, 2, 5, 1, g); p.r(3 + i % 4, 10 - i % 3, 1, 1, WH)  # Erlenmeyer
    p.r(14, 4, 2, 10, MG); p.r(14, 3, 2, 1, WH); p.r(18, 6, 2, 8, CY); p.r(18, 5, 2, 1, WH); p.r(22, 3, 2, 11, YE); p.r(22, 2, 2, 1, WH); p.r(12, 9, 14, 1, D4); p.r(12, 13, 14, 1, D4)
    p.r(31, 6, 8, 7, VI); p.r(32, 5, 6, 1, VI); p.r(32, 13, 6, 1, VI); p.r(34, 1, 2, 4, g, 160); p.r(32 + i % 5, 11 - (i * 2) % 5, 1, 1, WH); p.r(33 + (i + 2) % 4, 12 - (i + 3) % 5, 1, 1, WH)
    p.r(36, 1, 9, 1, g, 190); p.r(45, 1, 1, 5, g, 190); p.r(43, 7, 5, 7, OR); p.r(43, 6, 5, 1, "FFE0A0"); p.r(45, 5 - 0, 1, 1, OR if i % 2 else WH)
    p.r(33, 14, 4, 1, "FF7A1A" if i % 2 else YE)
    box(p, 52, 4, 11, 10, "1A2640", D4); p.r(54, 6, 7, 5, "062018"); [p.r(54 + x, 8 + round(1.6 * math.sin((x + i) * 1.3)), 1, 1, GR) for x in range(7)]
anim("GLASSWARE", 8, 64, 15, d_glass)
for n, a, b in (("GLASS_A", 0, 27), ("GLASS_B", 30, 64)):  # links und rechts von der Person am Tisch
    SPR[n] = Image.new("RGBA", ((b - a) * 8, 15))
    for i in range(8): SPR[n].paste(SPR["GLASSWARE"].crop((i * 64 + a, 0, i * 64 + b, 15)), (i * (b - a), 0))
del SPR["GLASSWARE"]
def d_tank(p, i):  # Bio-Tank mit schwebendem Wesen
    p.r(0, 0, 24, 40, D0); p.r(1, 1, 22, 4, D3); p.r(1, 1, 22, 1, D4); p.r(1, 34, 22, 5, D2); p.r(1, 34, 22, 1, GR); p.r(4, 36, 2, 1, RE); p.r(8, 36, 2, 1, GR); p.r(13, 36, 7, 1, CY)
    for y in range(5, 34): p.r(1, y, 22, 1, mix(rgb("1FA060"), rgb("0A3C34"), abs(y - 18) / 18))
    o = [0, 0, 1, 1, 2, 1, 1, 0][i]; b = "C8FFD8"
    p.r(8, 12 + o, 8, 7, b); p.r(9, 11 + o, 6, 1, b); p.r(9, 14 + o, 2, 2, D0); p.r(13, 14 + o, 2, 2, D0)
    for k in range(4): p.r(8 + k * 2 + (i // 2 + k) % 2, 19 + o, 1, 6 - k % 2, "8CE8B0")
    for k in range(5): p.r(4 + (k * 7) % 16, 32 - (i * 3 + k * 6) % 26, 1 + k % 2, 1, "D8FFE8")
    p.r(3, 7, 1, 24, "9AF0C0"); p.r(20, 8, 1, 14, "4CB888")
anim("BIOTANK", 8, 24, 40, d_tank)
p = Pad(30, 15); box(p, 0, 0, 30, 15, "0A1C2C"); r_ = random.Random(4)
for y in range(5):
    for x in range(13):
        if not (y == 0 and 1 < x < 11) and not (y == 1 and 3 < x < 8): p.r(2 + x * 2, 2 + y * 2 + (y > 3), 1, 1, [CY, MG, YE, GR, VI, OR][(x // 3 + y) % 6])
spr("PERIODIC", p)
p = Pad(13, 12); [p.r(6 - y // 2 - (y > 0), y, 1 + y + (y > 0), 1, D0 if y in (0, 10) else YE) for y in range(11)]; p.r(6, 3, 1, 4, D0); p.r(6, 8, 1, 1, D0); spr("HAZARD", p)
p = Pad(18, 33)  # Schrank mit Chemikalien
box(p, 0, 0, 18, 33, "24385A", "6A88C0"); p.r(2, 3, 14, 18, "0A1626")
for r in range(3): p.r(2, 8 + r * 6, 14, 1, D4); [p.r(3 + c * 3, 4 + r * 6 + (c + r) % 2, 2, 4 - (c + r) % 2, [GR, MG, CY, OR, VI, YE][(c + r * 3) % 6]) for c in range(4)]
p.r(2, 23, 14, 8, "2E4872"); p.r(7, 26, 4, 1, GR); spr("CHEMCAB", p)

# ── Waffenkammer ──
def rifle(p, x, y, c, n):  # erfundene Energiewaffen
    p.r(x, y + 2, 30, 3, D0); p.r(x + 1, y + 3, 24, 1, c); p.r(x, y + 1, 8, 5, D0); p.r(x + 1, y + 2, 6, 3, mix(rgb(c), (0, 0, 0), .35)); p.r(x + 9, y, 8, 3, D0); p.r(x + 10, y + 1, 6, 1, n); p.r(x + 11, y + 5, 3, 3, D0); p.r(x + 12, y + 5, 1, 2, c); p.r(x + 18, y + 3, 9, 1, n); p.r(x + 28, y + 3, 2, 1, WH)
p = Pad(42, 29)  # Wandhalterung
box(p, 0, 0, 42, 29, "242840", D3)
for y in range(3, 27, 3): p.r(2, y, 38, 1, "2E3450")
for k, (c, n) in enumerate((("8A96C8", CY), ("A07CC8", MG), ("98A878", GR))): p.r(6, 8 + k * 9, 2, 2, D4); p.r(31, 8 + k * 9, 2, 2, D4); rifle(p, 5, 2 + k * 9, c, n)
spr("GUNRACK", p)
def d_kat(p, i):  # Vitrine mit Neonklinge
    box(p, 0, 0, 16, 37, "141830", D4); p.r(2, 3, 12, 24, "0A1830"); p.r(3, 4, 1, 21, "3A6C9C"); n = [MG, "FF6AB8", "FF9AD0", "FF6AB8"][i]
    for k in range(17): p.r(11 - k // 4, 5 + k, 2, 1, n); p.r(11 - k // 4, 5 + k, 1, 1, WH)
    p.r(5, 21, 5, 1, YE); p.r(6, 22, 2, 4, "6A3C28"); p.r(1, 28, 14, 8, D2); p.r(1, 28, 14, 1, MG); p.r(4, 31, 8, 1, D4); p.r(6, 33, 4, 1, GR)
anim("KATANA", 4, 16, 37, d_kat)
def d_target(p, i):  # Hologramm-Zielscheibe
    c = [CY, MG][i // 4 % 2]; o = [0, 1, 2, 1][i % 4]
    p.r(5 + o, 2, 8, 8, "0E3A50", 200); p.r(6 + o, 1, 6, 1, c); p.r(6 + o, 10, 6, 1, c); p.r(4 + o, 3, 1, 6, c); p.r(13 + o, 3, 1, 6, c); p.r(8 + o, 5, 2, 2, RE)
    p.r(3 + o, 12, 12, 10, "0E3A50", 200); p.r(3 + o, 12, 12, 1, c); p.r(2 + o, 13, 1, 9, c); p.r(15 + o, 13, 1, 9, c); p.r(7 + o, 15, 4, 4, RE); p.r(8 + o, 16, 2, 2, WH)
    for y in range(1, 23, 2): p.r(3 + o, y, 12, 1, "66E0F0", 36)
    p.r(5, 25, 10, 1, c); p.r(3, 26, 14, 2, D0); p.r(4, 26, 12, 1, D3)
anim("TARGET", 8, 20, 28, d_target)
p = Pad(38, 19)  # Werkbank mit Teilen
box(p, 0, 5, 38, 4, "5A6494", "9AA6D8"); p.r(2, 9, 3, 10, D0); p.r(3, 9, 1, 9, D3); p.r(33, 9, 3, 10, D0); p.r(34, 9, 1, 9, D3); box(p, 8, 10, 22, 9, "3A3F5C", D4); p.r(10, 13, 8, 1, OR); p.r(20, 13, 8, 1, OR); p.r(10, 16, 8, 1, D0); p.r(20, 16, 8, 1, D0)
p.r(4, 2, 12, 2, D0); p.r(5, 2, 9, 1, CY); p.r(7, 4, 3, 1, D0); p.r(19, 3, 4, 2, RE); p.r(25, 1, 2, 4, YE); p.r(28, 2, 2, 3, YE); p.r(31, 3, 2, 2, YE); spr("WORKBENCH", p)
p = Pad(20, 17); box(p, 0, 5, 20, 12, "4A5438", "8A9868"); p.r(2, 10, 16, 1, D0); p.r(8, 9, 4, 3, YE); p.r(2, 14, 4, 1, OR); box(p, 4, 0, 13, 6, "5A3A3A", "A06C6C"); p.r(9, 2, 3, 1, YE); spr("CRATES", p)

# ── Rechenzentrum ──
p = Pad(20, 38)  # Serverschrank, LEDs kommen im Programm dazu
box(p, 0, 0, 20, 38, "141628", D3); p.r(2, 2, 16, 33, "0A0B18")
for k in range(8): p.r(3, 3 + k * 4, 14, 3, "262A48"); p.r(3, 3 + k * 4, 14, 1, "3A4070"); p.r(11, 4 + k * 4, 5, 1, D0)
p.r(1, 36, 18, 1, CY); spr("RACK", p)
def d_fan(p, i):
    box(p, 0, 0, 21, 21, "1E2240", D3); p.r(2, 2, 17, 17, "080A16")
    for k in range(3):
        a = k * 2.094 + i * .35
        for r in range(2, 9):
            for s in (0, .15, .3, .45, .6, .75, .9): p.r(int(10.5 + r * math.cos(a + s)), int(10.5 + r * math.sin(a + s)), 1, 1, mix(rgb("2C6C9C"), rgb(CY), r / 9))
    p.r(9, 9, 3, 3, WH)
anim("FAN", 6, 21, 21, d_fan)
def d_globe(p, i):  # Holo-Kugel: Netzwerkstatus
    for y in range(-9, 10):
        for x in range(-9, 10):
            d = math.hypot(x, y)
            if d <= 9.2:
                lon = math.atan2(x, math.sqrt(max(.1, 81 - d * d))) + i * .26; edge = d > 8.2
                if edge or abs(math.sin(lon * 3)) < .22 or y % 4 == 0: p.r(11 + x, 10 + y, 1, 1, CY if edge else "2A94B4", 230 if edge else 170)
                elif math.sin(lon * 2 + y * .5) > .45: p.r(11 + x, 10 + y, 1, 1, MG, 210)
                else: p.r(11 + x, 10 + y, 1, 1, "0C3448", 150)
    for y in range(20, 26): p.r(11 - (26 - y), y, 2 * (26 - y) + 1, 1, CY, 50)
    box(p, 3, 26, 17, 10, "20264A", D4); p.r(5, 29, 13, 1, CY); p.r(5, 32, 4, 1, GR); p.r(11, 32, 2, 1, RE)
anim("GLOBE", 8, 23, 36, d_globe)
p = Pad(60, 6)  # Kabeltrasse unter der Decke
p.r(0, 0, 60, 2, D0); p.r(0, 0, 60, 1, D3)
for k, c in enumerate((CY, MG, GR, YE, VI)): p.r(0, 2, 60, 1, "20264A"); [p.r(x + k * 2, 2 + (x // 8 + k) % 3, 6, 1, c) for x in range(0, 54, 12)]
spr("CABLES", p)

# ── Varianten für Klicks und automatische Reaktionen ──
TINY = {"P": "##.#.###.#..#..", "R": "##.#.###.#.##.#", "E": "####..##.#..###", "S": "####..###..####", "T": "###.#..#..#..#.", "A": ".#.#.#####.##.#",
        "3": "###..#.##..####", "2": "###..#####..###", "1": ".#.##..#..#.###", " ": "." * 15}
def tiny(p, x, y, text, c, z=1):
    for ch in text:
        for k, v in enumerate(TINY[ch]):
            if v == "#": p.r(x + k % 3 * z, y + k // 3 * z, z, z, c)
        x += 4 * z

def d_idle(p, i):  # niemand spielt
    box(p, 0, 0, 58, 22, "0C0820"); p.r(1, 1, 56, 1, MG)
    for k in range(9): p.r(3 + (k * 17 + i * 2) % 52, 3 + (k * 7) % 16, 1, 1, "4A3A88")
    if i < 4: tiny(p, 9, 9, "PRESS", CY); tiny(p, 31, 9, "START", MG)
anim("GAME_IDLE", 6, 58, 22, d_idle)
def d_space(p, i):  # Weltraum-Ballerspiel
    box(p, 0, 0, 58, 22, "05061A"); p.r(1, 1, 56, 1, MG)
    for k in range(14): p.r(1 + (k * 23) % 56, 2 + (k * 5 + i * 3) % 18, 1, 1, "6A78B8")
    o = [0, 1, 2, 3, 2, 1][i]
    for r in range(2):
        for c in range(6): x, y = 7 + c * 7 + o, 3 + r * 5; p.r(x, y + 1, 5, 2, GR if r else MG); p.r(x + 1, y, 3, 1, GR if r else MG); p.r(x + 1, y + 1, 1, 1, D0); p.r(x + 3, y + 1, 1, 1, D0); p.r(x + i % 2, y + 3, 1, 1, WH); p.r(x + 4 - i % 2, y + 3, 1, 1, WH)
    s = 24 + [0, 2, 4, 5, 3, 1][i]; p.r(s, 18, 7, 2, CY); p.r(s + 3, 16, 1, 2, WH); p.r(s + 3, 14 - i * 2 + 1, 1, 2, YE); p.r(48, 18 - i, 1, 2, RE)
anim("GAME_SPACE", 6, 58, 22, d_space)
def d_blocks(p, i):  # fallende Blöcke
    box(p, 0, 0, 58, 22, "101238"); p.r(1, 1, 56, 1, MG); p.r(18, 2, 22, 19, D0); p.r(17, 2, 1, 19, D4); p.r(40, 2, 1, 19, D4)
    for r, row in enumerate(("..cc.......", ".pccy....gg", "pppyyyo.ggv", "rroooo.vvvv")):
        for c, v in enumerate(row):
            if v != ".": col = {"c": CY, "p": MG, "y": YE, "o": OR, "g": GR, "v": VI, "r": RE}[v]; p.r(18 + c * 2, 13 + r * 2, 2, 2, col); p.r(18 + c * 2, 13 + r * 2, 1, 1, WH, 130)
    y = 2 + i * 2 - (i > 4) * 1; p.r(30, y, 2, 4, VI); p.r(32, y + 2, 2, 2, VI)
    p.r(4, 4, 9, 1, D4); p.r(4, 6, 6 + i % 2, 1, YE); p.r(4, 10, 9, 1, D4); p.r(4, 12, 5, 1, GR); box(p, 44, 4, 11, 8, "05061A", MG); p.r(47, 6, 4, 2, OR); p.r(49, 8, 4, 2, OR)
anim("GAME_BLOCKS", 6, 58, 22, d_blocks)

def holo(p, hi, lo): box(p, 0, 0, 40, 17, "08222E" if hi == CY else "2A0C22" if hi == MG else "0C2A1C"); p.r(1, 1, 38, 1, hi); p.r(1, 15, 38, 1, lo)
def d_radar(p, i):
    holo(p, GR, "2A8050")
    for r in (3, 6):
        for a in range(40): p.r(int(12.5 + r * math.cos(a * .157)), int(8.5 + r * math.sin(a * .157)), 1, 1, "2A8050")
    for r in range(7): p.r(int(12.5 + r * math.cos(i * .785)), int(8.5 + r * math.sin(i * .785)), 1, 1, GR)
    p.r(9, 5, 1, 1, RE if i % 4 < 2 else "802A34"); p.r(15, 11, 1, 1, YE); [p.r(23, 4 + k * 2, [12, 8, 10, 5, 9][(k + i // 3) % 5], 1, GR if k % 2 else WH) for k in range(5)]
anim("HOLO_RADAR", 8, 40, 17, d_radar)
def d_chart(p, i):
    holo(p, MG, "8A2460"); y0 = None
    for x in range(34):
        y = round(8 + 3.2 * math.sin((x + i * 2.1) * .37) + 1.6 * math.sin((x + i * 2.1) * .93)); p.r(3 + x, min(13, max(3, y)), 1, 1, YE if x > 30 else MG); p.r(3 + x, min(14, max(4, y + 1)), 1, 1, "8A2460")
anim("HOLO_CHART", 8, 40, 17, d_chart)

p = Pad(26, 35)  # Kleiderschrank offen
box(p, 0, 0, 26, 35, "33265A", "6A50A8"); p.r(3, 3, 20, 29, "120A24"); p.r(3, 5, 20, 1, D4); p.r(3, 2, 20, 1, "FFE2B0")
for k, (c, l) in enumerate((("2A66A8", 13), (MG, 11), ("3FD07C", 14), (OR, 10), ("8A5CD0", 13))): p.r(4 + k * 4, 6, 3, l, c); p.r(4 + k * 4, 6, 1, l, WH, 70); p.r(5 + k * 4, 5, 1, 1, WH)
p.r(3, 24, 20, 1, D4); p.r(5, 28, 5, 3, RE); p.r(5, 30, 6, 1, WH); p.r(14, 28, 5, 3, CY); p.r(14, 30, 6, 1, WH); p.r(0, 1, 2, 33, "5A44A0"); p.r(24, 1, 2, 33, "5A44A0"); p.r(2, 34, 22, 1, "5A1A44")
spr("WARDROBE_OPEN", p)
for on in (0, 1):  # Schild leuchtet nur, wenn jemand auf der Toilette ist
    p = Pad(13, 7); box(p, 0, 0, 13, 7, "3A0C1C" if on else "0C141C")
    p.art(2, 1, ["c.c.c.ccc", "c.c.c.c..", "c.c.c.c..", "ccccc.c..", ".c.c..ccc"], {"c": rgb("FF6A7C" if on else "2C4452")}); spr("WC_SIGN_" + ("ON" if on else "OFF"), p)
del SPR["WC_SIGN"]
def d_angry(p, i):  # das Wesen im Tank, wenn man an die Scheibe klopft
    d_tank(p, i); o = [0, 0, 1, 1, 2, 1, 1, 0][i]; p.r(8, 11 + o, 8, 8, "FFB0C0"); p.r(9, 14 + o, 2, 2, RE); p.r(13, 14 + o, 2, 2, RE); p.r(9, 13 + o, 1, 1, D0); p.r(14, 13 + o, 1, 1, D0); p.r(10, 17 + o, 4, 1, D0)
anim("BIOTANK_ANGRY", 8, 24, 40, d_angry)
for n, hue in (("TREE_B", (0, 1.15, 1.2)), ("TREE_C", (1.15, 1.05, .25))):  # Baum in Türkis und Gold
    im = SPR["TREE"].copy()
    for y in range(im.height):
        for x in range(im.width):
            r, g, b, a = im.getpixel((x, y))
            if r > g * 1.35 and r > 110 and b > g: v = r; im.putpixel((x, y), tuple(min(255, int((v * k + g * .35))) for k in hue) + (a,))
    SPR[n] = im
p = Pad(5, 4); p.r(0, 0, 5, 4, D0); p.r(1, 1, 3, 2, GR); p.r(1, 1, 1, 2, WH); spr("CAN", p)

# ── Kino ──
MW, MH = 72, 21
def d_count(p, i):  # Vorspann
    p.r(0, 0, MW, MH, "D8CFB8"); p.r(0, 10, MW, 1, "8A8270"); p.r(35, 0, 1, MH, "8A8270")
    for a in range(64): p.r(int(35.5 + 9 * math.cos(a * .098)), int(10.5 + 9 * math.sin(a * .098)), 1, 1, "4A4438")
    tiny(p, 31, 3, "321"[min(2, i)], "1A1610", 3); p.r((i * 29 + 5) % 70, 0, 1, MH, "A89E88")
anim("MOVIE_0", 3, MW, MH, d_count)
def d_mspace(p, i):  # Raumschlacht über einem Planeten
    p.r(0, 0, MW, MH, "05061C")
    for k in range(22): p.r((k * 31 - i * 2) % MW, (k * 7) % MH, 1, 1, "8A98D0" if k % 3 else WH)
    for y in range(9):
        w = int(math.sqrt(max(0, 400 - (20 - y) ** 2)) * 1.5); p.r(50 - w, 12 + y, w * 2, 1, mix(rgb("FF9A6A"), rgb("6A1E5A"), y / 9))
    x = 8 + i * 2; p.r(x, 8, 14, 3, "B8C4E0"); p.r(x + 3, 6, 6, 2, "8A98C0"); p.r(x + 14, 9, 3, 1, WH); p.r(x - 3 - i % 2, 9, 3 + i % 2, 1, CY); p.r(x + 5, 8, 2, 1, RE)
    if i % 4 < 2: p.r(x + 18, 9, 22, 1, GR)
    q = 56 + (i % 3); p.r(q, 5, 8, 2, "6A3A48"); p.r(q + 2, 3, 3, 2, RE); p.r(q - 2, 6, 2, 1, "6A3A48")
    if i % 4 == 1: p.r(q - 2, 4, 5, 5, YE); p.r(q - 1, 5, 3, 3, WH)
anim("MOVIE_1", 8, MW, MH, d_mspace)
def d_kaiju(p, i):  # Monster in der Stadt
    for y in range(MH): p.r(0, y, MW, 1, mix(rgb("3A0E30"), rgb("FF7A3A"), y / MH))
    for k in range(13): h = 5 + (k * 37) % 9; p.r(k * 6, MH - h, 5, h, "1A0A1E"); [p.r(k * 6 + 1 + j % 2 * 2, MH - h + 1 + j * 2, 1, 1, YE) for j in range(h // 2)]
    o = [0, 1, 1, 0, 0, 1, 1, 0][i]; b = "1E4A3A"; p.r(26, 5 + o, 12, 16, b); p.r(30, 1 + o, 12, 7, b); p.r(38, 3 + o, 2, 1, YE); p.r(40, 6 + o, 3, 1, WH); p.r(38, 10 + o, 6, 2, b); p.r(20, 13 + o, 6, 8, b); p.r(16, 17 + o, 4, 4, b)
    for k in range(5): p.r(28 - k, 4 + k * 3 + o, 2, 2, GR if i in (3, 4, 5) else "3A8A5A")
    if i in (4, 5, 6): p.r(43, 5 + o, 29, 3, CY); p.r(43, 6 + o, 29, 1, WH); p.r(64, 2, 7, 9, YE)
    hx = (i * 5 + 4) % 24; p.r(hx, 4, 5, 2, D0); p.r(hx - 1, 3, 7, 1, "8A98C0" if i % 2 else D0)
anim("MOVIE_2", 8, MW, MH, d_kaiju)
def d_love(p, i):  # Liebesfilm am Strand
    for y in range(14): p.r(0, y, MW, 1, mix(rgb("3A2A7A"), rgb("FFA06A"), y / 14))
    for y in range(7): w = [4, 6, 7, 8, 8, 8, 8][y]; p.r(36 - w, 7 + y, w * 2, 1, "FFE08A")
    p.r(0, 14, MW, 4, "3A4A9A"); [p.r((k * 11 + i * 2) % MW, 14 + k % 4, 4, 1, "FFC08A") for k in range(9)]; p.r(0, 18, MW, 3, "5A3A3A")
    for x, hair in ((27, "1A1020"), (34, "8A2A2A")): p.r(x, 8, 5, 5, hair); p.r(x + (2 if x < 30 else 0), 10, 3, 3, "F0B890"); p.r(x, 13, 5, 6, "203060" if x < 30 else "B03060")
    k = i % 8; p.art(30, 5 - k // 2, ["r.r", "rrr", ".r."], {"r": rgb(RE)}); p.r(6, 3, 1, 14, "2A1A20"); [p.r(1 + a, 2 + abs(a - 5) // 2, 1, 2, "2A5A3A") for a in range(11)]
anim("MOVIE_3", 8, MW, MH, d_love)

p = Pad(80, 26)  # Rahmen der Leinwand
box(p, 0, 0, 80, 26, "2A0E20", "8A3050"); p.r(3, 2, 74, 22, D0); p.r(4, 3, 72, 21, "C8C4D8"); p.r(0, 25, 80, 1, D0); spr("SCREEN", p)
p = Pad(22, 15)  # Kinosessel von hinten
p.r(3, 0, 16, 1, D0); p.r(2, 1, 18, 14, D0); p.r(3, 1, 16, 13, "A82444"); p.r(4, 1, 14, 1, "F06A84"); p.r(4, 6, 14, 1, "7A1430"); p.r(0, 6, 4, 9, D0); p.r(1, 7, 2, 7, "5A1428"); p.r(18, 6, 4, 9, D0); p.r(19, 7, 2, 7, "5A1428"); p.r(19, 7, 2, 1, YE); p.r(1, 7, 2, 1, YE)
spr("SEAT", p)
def d_pop(p, i):  # Popcornwagen
    box(p, 0, 0, 18, 33, "8A1C34", "FF6A84"); p.r(1, 1, 16, 4, "C83050"); [p.r(1 + k * 4, 1, 2, 4, WH) for k in range(4)]; p.r(2, 6, 14, 12, "2A1420"); p.r(2, 6, 14, 1, "FFE2B0"); p.r(3, 13, 12, 5, "FFE8A0"); [p.r(3 + (k * 5) % 12, 12 + k % 3, 1, 1, WH) for k in range(7)]
    for k in range(4): p.r(3 + (k * 7 + i * 3) % 12, 8 + (k * 3 + i * 2) % 5, 2, 1, "FFF4C8")
    p.r(1, 19, 16, 1, YE); box(p, 4, 22, 10, 8, "E6ECFF"); [p.r(5 + k * 2, 23, 1, 6, RE) for k in range(4)]
anim("POPCORN", 4, 18, 33, d_pop)
p = Pad(17, 22); box(p, 0, 0, 17, 22, "140A24", YE); p.r(2, 3, 13, 12, "3A1060"); p.r(5, 4, 7, 6, GR); p.r(6, 6, 2, 2, D0); p.r(9, 6, 2, 2, D0); p.r(7, 10, 3, 4, GR); p.r(3, 16, 11, 1, MG); p.r(5, 18, 7, 1, WH); [p.r(2 + k * 3, 1, 1, 1, YE) for k in range(5)]; spr("MOVIEPOSTER", p)

# ── Garage ──
p = Pad(62, 24); box(p, 0, 0, 62, 24, "3A4468", "7C88B8"); p.r(2, 2, 58, 22, D0); [p.r(1 + k * 6, 0, 3, 2, YE) for k in range(10)]; spr("GDOOR", p)
def d_bike(p, i):  # Schwebemotorrad von der Seite
    p.r(4, 6, 24, 5, D0); p.r(5, 7, 22, 3, "C8284E"); p.r(5, 7, 22, 1, "FF6A8C"); p.r(8, 4, 11, 3, D0); p.r(9, 5, 9, 1, "2A2E4C"); p.r(20, 3, 6, 4, D0); p.r(21, 4, 4, 3, "8CE8FF"); p.r(24, 1, 2, 3, D0); p.r(22, 1, 3, 1, D4)
    p.r(27, 7, 5, 3, D0); p.r(28, 8, 3, 1, WH); p.r(1, 7, 4, 3, D0); p.r(2, 8, 2, 1, RE); p.r(10, 8, 8, 1, YE)
    for x in (4, 22): p.r(x, 11, 8, 3, D0); p.r(x + 1, 12, 6, 1, D4); p.r(x + 1, 14, 6, 1, CY if i else "8CF6FF"); p.r(x + 2, 15, 4, 1, CY, 120 if i else 70)
anim("BIKE", 2, 34, 16, d_bike)
b = SPR["BIKE"].crop((0, 0, 34, 16)); SPR["BIKE_M"] = b.resize((21, 10), 0); SPR["BIKE_S"] = b.resize((13, 6), 0)
p = Pad(44, 5); p.r(0, 0, 44, 5, D0); p.r(1, 1, 42, 2, D2); p.r(2, 1, 40, 1, CY); [p.r(2 + k * 6, 3, 3, 1, YE) for k in range(7)]; spr("LIFTPAD", p)
p = Pad(30, 17); box(p, 0, 0, 30, 17, "3A3048", "6A5A80")  # Werkzeugwand
for x, h, c in ((3, 9, D4), (7, 7, RE), (11, 10, D4), (15, 6, CY)): p.r(x, 3, 2, h, c); p.r(x - 1, 3, 4, 2, WH if c == D4 else c)
p.r(20, 3, 7, 1, D4); p.r(20, 3, 1, 7, D4); p.r(26, 3, 1, 4, D4); p.r(20, 12, 8, 2, YE); p.r(22, 11, 2, 1, YE); spr("TOOLWALL", p)
p = Pad(24, 20); box(p, 0, 0, 24, 20, "A82434", "FF6A7C"); [(p.r(2, 4 + k * 5, 20, 1, D0), p.r(8, 6 + k * 5, 8, 1, WH)) for k in range(3)]; p.r(2, 18, 4, 2, D0); p.r(18, 18, 4, 2, D0); spr("TOOLBOX", p)
p = Pad(13, 18); box(p, 0, 0, 13, 18, "2C5A3C", "6AC08A"); p.r(1, 5, 11, 1, D0); p.r(1, 12, 11, 1, D0); p.r(4, 7, 5, 4, YE); p.r(6, 8, 1, 2, D0); spr("BARREL", p)

# ── Ramenküche ──
p = Pad(48, 19)  # Herd mit Töpfen, vor dem Koch
box(p, 0, 5, 48, 14, "5A6484", "C8D4F0"); p.r(1, 7, 46, 1, D0); [(box(p, 3 + k * 15, 9, 12, 8, "343C5C", "5A6494"), p.r(6 + k * 15, 11, 6, 1, OR)) for k in range(3)]
box(p, 3, 0, 14, 6, "A8B4D8", WH); p.r(4, 1, 12, 1, "FFD890"); box(p, 30, 2, 15, 4, "3A3F5C", D4); p.r(21, 3, 6, 3, "E6ECFF"); p.r(22, 2, 4, 1, GR); spr("STOVE", p)
def d_noren(p, i):  # Stoffbahn mit Schrift
    p.r(0, 0, 48, 1, "8A5A38")
    for k in range(4): x = k * 12; o = (i + k) % 2; p.r(x, 1, 11, 9 + o, "B8243C"); p.r(x, 1, 11, 1, "FF6A7C"); p.r(x + 10, 2, 1, 8, "7A1428")
    g = (("#####", "....#", "#####", "...#.", "..#.."), (".....", "#####", ".....", ".....", "....."), ("#####", ".#..#", "...#.", "..#..", ".#..."), ("##..#", "....#", "...#.", "..#..", "##..."))
    for k, rows in enumerate(g): p.art(3 + k * 12, 3, list(rows), {"#": rgb("FFF0D8")})
anim("NOREN", 2, 48, 12, d_noren)
p = Pad(9, 14); p.r(4, 0, 1, 2, D0); p.r(2, 2, 5, 1, D0); p.r(1, 3, 7, 8, "FF6A3C"); p.r(2, 3, 2, 8, "FFB070"); p.r(1, 5, 7, 1, "C83A20"); p.r(1, 8, 7, 1, "C83A20"); p.r(2, 11, 5, 1, D0); p.r(4, 12, 1, 2, YE); spr("LANTERN", p)
for o in (0, 1):
    p = Pad(18, 35); box(p, 0, 0, 18, 35, "8CA4C8", "D8E8FF")
    if o:
        p.r(2, 2, 14, 31, "E8F6FF"); [p.r(2, 9 + k * 8, 14, 1, "8CB0D0") for k in range(3)]
        for k, c in enumerate((GR, RE, YE, CY, MG, OR, GR, WH, RE)): p.r(3 + k % 3 * 5, 5 + k // 3 * 8, 3, 4, c)
        p.r(0, 1, 2, 33, "5A78A0")
    else: p.r(1, 12, 16, 1, D0); p.r(3, 5, 1, 5, D0); p.r(3, 16, 1, 8, D0); p.r(10, 4, 4, 3, GR); p.r(8, 17, 3, 3, MG); p.r(12, 21, 2, 2, YE)
    spr("FRIDGE_OPEN" if o else "FRIDGE", p)
p = Pad(70, 15); box(p, 0, 0, 70, 4, "B87840", "FFC080", "7A4A24"); box(p, 2, 3, 66, 12, "5A2A2A", None, "3A1818"); [p.r(6 + k * 10, 6, 1, 7, "7A3A34") for k in range(7)]; p.r(2, 13, 66, 1, OR); spr("BAR", p)
p = Pad(11, 6); p.r(0, 1, 11, 1, D0); p.r(1, 1, 9, 1, "FFE0A0"); p.r(3, 0, 2, 2, WH); p.r(4, 0, 1, 1, OR); p.r(7, 0, 2, 1, GR); p.r(1, 2, 9, 2, "D8283C"); p.r(2, 4, 7, 1, "D8283C"); p.r(1, 2, 9, 1, WH); p.r(3, 5, 5, 1, D0); spr("BOWL", p)
p = Pad(16, 11); p.r(1, 0, 14, 4, D0); p.r(2, 1, 12, 2, "D8283C"); p.r(2, 1, 12, 1, "FF7A8C"); p.r(7, 4, 2, 5, D4); p.r(3, 9, 10, 2, D0); p.r(4, 9, 8, 1, D3); spr("STOOL", p)

# ── Club ──
def d_eq(p, i):
    box(p, 0, 0, 52, 17, "0C0620"); p.r(1, 1, 50, 1, VI)
    for k in range(12):
        h = 2 + int(5.5 * (1 + math.sin(k * 1.9 + i * 1.57)) * (.6 + .4 * math.sin(k * .8 + i * .785)))
        for y in range(h): p.r(3 + k * 4, 14 - y, 3, 1, GR if y < 4 else YE if y < 8 else MG) if y % 2 == 0 else None
anim("EQ", 8, 52, 17, d_eq)
def d_ball(p, i):
    p.r(6, 0, 1, 3, D4)
    for y in range(11):
        w = [2, 4, 5, 6, 6, 6, 6, 6, 5, 4, 2][y]
        for x in range(-w, w): p.r(6 + x if x < 0 else 6 + x, 3 + y, 1, 1, [WH, "8C9AD8", "5A64A8", CY, "8C9AD8", MG][(x + 7 + y * 2 + i) % 6])
anim("BALL", 6, 13, 15, d_ball)
def d_speaker(p, i):
    box(p, 0, 0, 17, 36, "181430", D3); r = 5 + i
    for cy, R in ((8, 3 + i), (24, r)):
        for y in range(-R, R + 1):
            for x in range(-R, R + 1):
                d = math.hypot(x, y)
                if d <= R + .3: p.r(8 + x, cy + y, 1, 1, MG if d > R - .8 else "3A3460" if d > 1.5 else D4)
    p.r(2, 33, 13, 1, VI)
anim("SPEAKER", 2, 17, 36, d_speaker)
p = Pad(48, 18); box(p, 0, 0, 48, 4, "4A4280", "A89CF0"); box(p, 2, 3, 44, 15, "1E1638"); p.r(3, 16, 42, 1, MG)
for x in (6, 31): p.r(x, 1, 11, 1, D0); p.r(x + 3, 1, 5, 1, CY)
p.r(20, 1, 8, 1, YE); tiny(p, 12, 8, "PART", CY); p.art(28, 8, ["#.#", "#.#", ".#.", ".#.", ".#."], {"#": rgb(MG)}); spr("DJBOOTH", p)
def d_floor(p, i):
    for r in range(3):
        for c in range(6): k = (c * 2 + r * 3 + i * 2) % 7; col = [MG, CY, VI, YE, GR, "2A1E54", "2A1E54"][k]; p.r(r * -2 + 4 + c * 10, r * 5, 10, 5, D0); p.r(r * -2 + 5 + c * 10, r * 5, 8, 4, col, 215); p.r(r * -2 + 5 + c * 10, r * 5, 8, 1, WH, 90)
anim("DANCEFLOOR", 7, 64, 15, d_floor)

# ── Cyber-Klinik ──
p = Pad(42, 27)  # Behandlungsstuhl
p.r(8, 22, 24, 5, D0); p.r(9, 23, 22, 2, D3); p.r(17, 17, 7, 6, D0); p.r(18, 17, 5, 6, D4); box(p, 4, 13, 32, 6, "DCE6F4", WH, "90A0BC"); box(p, 8, 1, 24, 14, "C8D4EC", WH, "90A0BC"); p.r(11, 4, 18, 9, "3C8C9C"); p.r(11, 4, 18, 1, "8CE8F0"); p.r(2, 10, 5, 4, D0); p.r(3, 11, 3, 2, GR); p.r(34, 10, 5, 4, D0); p.r(35, 11, 3, 2, RE); spr("CHAIR", p)
p = Pad(30, 9); p.r(0, 0, 30, 2, D0); p.r(1, 0, 28, 1, D4); p.r(13, 2, 4, 4, D0); p.r(14, 2, 2, 3, D4); p.r(10, 5, 10, 4, D0); p.r(11, 6, 8, 1, WH); p.r(11, 7, 8, 1, CY); spr("SCANARM", p)
def d_heart(p, i):
    box(p, 0, 0, 32, 16, "06201C"); p.r(1, 1, 30, 1, GR); pts = [8, 8, 8, 7, 8, 8, 11, 3, 12, 8, 8, 8, 6, 7, 8, 8]
    for x in range(28): y = pts[x % 16]; on = (x - i * 4) % 32; p.r(2 + x, y, 1, 1, WH if on == 0 else GR if on > 5 else "1A5A44")
    p.art(26, 11, ["r.r", "rrr", ".r."], {"r": rgb(RE if i % 4 < 2 else "7A2434")}); p.r(3, 13, 9 + i % 3, 1, CY)
anim("HEART", 8, 32, 16, d_heart)
def d_body(p, i):  # Hologramm eines Körpers mit Implantaten
    c = "2A94B4"
    p.r(6, 1, 6, 6, c, 190); p.r(7, 2, 4, 4, "0C3448"); p.r(8, 7, 2, 2, c); p.r(4, 9, 10, 9, c, 190); p.r(5, 10, 8, 7, "0C3448"); p.r(2, 9, 2, 10, c, 190); p.r(14, 9, 2, 10, c, 190); p.r(5, 18, 3, 11, c, 190); p.r(10, 18, 3, 11, c, 190)
    p.r(8, 3, 3, 1, MG); p.r(14, 12, 2, 7, YE if i % 2 else MG); p.r(8, 11, 2, 2, RE if i < 2 else "7A2434"); p.r(0, (i * 8 + 2) % 30, 18, 1, WH, 130); p.r(2, 31, 14, 1, CY); p.r(1, 32, 16, 3, D0); p.r(2, 32, 14, 1, D3)
anim("BODY", 4, 18, 35, d_body)
p = Pad(24, 35); box(p, 0, 0, 24, 35, "2A4458", "8CC8D8"); p.r(2, 2, 20, 23, "0A1C28")  # Schrank mit Ersatzteilen
p.r(2, 13, 20, 1, D4); p.r(4, 4, 3, 9, D4); p.r(4, 4, 3, 1, WH); p.r(3, 3, 1, 3, D4); p.r(5, 7, 1, 1, CY); p.r(10, 3, 3, 8, "B87848"); p.r(10, 10, 5, 2, "B87848"); p.r(11, 6, 1, 1, MG)
for k, c in enumerate((CY, GR, MG)): p.r(4 + k * 6, 17, 5, 6, "1E4A5C"); p.r(5 + k * 6, 18, 3, 3, WH); p.r(6 + k * 6, 19, 1, 1, c)
p.r(17, 5, 4, 5, D4); p.r(18, 6, 2, 2, RE); p.r(3, 28, 18, 5, "1E3444"); p.r(10, 30, 4, 1, GR); spr("IMPLANTS", p)
p = Pad(11, 11); box(p, 0, 0, 11, 11, "0C2A1C"); p.r(4, 2, 3, 7, GR); p.r(2, 4, 7, 3, GR); spr("CROSS", p)

# ── Überwachung ──
p = Pad(36, 18); box(p, 0, 0, 36, 18, "20264A", D4); p.r(2, 2, 32, 14, "05060F"); p.r(30, 16, 3, 1, GR); spr("MON", p)
def d_cons(p, i):
    box(p, 0, 0, 66, 4, "5A6494", "A8B4E0"); box(p, 2, 3, 62, 12, "262C50", None, "181C38")
    for k in range(18): p.r(5 + k * 3, 1, 2, 1, [GR, RE, YE, CY, "3A4270"][(k * 7 + (i if k % 3 == 0 else 0)) % 5])
    for k in range(4): p.r(6 + k * 15, 6, 11, 5, "141832"); p.r(7 + k * 15, 7 + (k + i) % 3, 7, 1, CY if k % 2 else MG)
    p.r(3, 13, 60, 1, RE)
anim("CONSOLE", 5, 66, 15, d_cons)

# ── Dach ──
p = Pad(164, 10)  # Brüstung
p.r(0, 0, 164, 2, D0); p.r(0, 0, 164, 1, "7C88B8"); p.r(0, 2, 160, 8, "2A2E4C"); p.r(0, 2, 160, 1, "3E4470"); p.r(0, 9, 160, 1, D0); [(p.r(x, 2, 1, 7, D0), p.r(x + 1, 3, 1, 5, "3A4068")) for x in range(0, 164, 20)]; p.r(0, 6, 160, 1, CY, 120); spr("PARAPET", p)
p = Pad(60, 9)
for y, (x, w) in enumerate(((10, 40), (6, 48), (3, 54), (1, 58), (0, 60), (1, 58), (3, 54), (6, 48), (10, 40))): p.r(x, y, w, 1, D0); p.r(x + 1, y, w - 2, 1, "3A4068" if 0 < y < 8 else D3)
p.r(22, 2, 3, 5, YE); p.r(35, 2, 3, 5, YE); p.r(25, 4, 10, 1, YE); [p.r(x, 4, 2, 1, RE) for x in (3, 55)]; spr("PAD", p)
def d_ant(p, i):
    for y in range(6, 40): s = (y - 6) // 6; p.r(8 - s, y, 1, 1, D4); p.r(9 + s, y, 1, 1, D3); (y % 6 == 0) and p.r(8 - s, y, 2 + 2 * s, 1, D4)
    p.r(8, 1, 2, 6, D4); p.r(7, 0, 4, 2, RE if i < 2 else "5A1C2A"); p.r(1, 12, 5, 6, WH); p.r(2, 13, 4, 4, "A8B4D8"); p.r(6, 14, 2, 1, D4)
anim("ANTENNA", 4, 18, 40, d_ant)
def d_ac(p, i):
    box(p, 0, 0, 28, 19, "5A6484", "A8B4D8"); p.r(3, 3, 13, 13, D0); [p.r(int(9.5 + r * math.cos(a * 1.571 + i * .52)), int(9.5 + r * math.sin(a * 1.571 + i * .52)), 1, 1, D4) for a in range(4) for r in range(1, 6)]; p.r(9, 9, 1, 1, WH)
    [p.r(18, 4 + k * 3, 8, 1, D0) for k in range(4)]; p.r(19, 16, 2, 1, GR); p.r(23, 16, 2, 1, RE)
anim("ACUNIT", 3, 28, 19, d_ac)
def d_ddrone(p, i):  # Lieferdrohne
    p.r(8, 3, 12, 5, D0); p.r(9, 4, 10, 3, "E0A030"); p.r(9, 4, 10, 1, "FFE08A"); p.r(13, 5, 2, 1, CY); p.r(2, 3, 24, 1, D0)
    for x in (0, 20): p.r(x + (1 if i else 0), 1, 8 if not i else 6, 1, "C8D4FF"); p.r(x + 3, 2, 2, 1, D4)
    p.r(6, 8, 1, 2, D4); p.r(21, 8, 1, 2, D4); p.r(8, 5, 1, 1, RE if i else WH); p.r(19, 5, 1, 1, GR)
anim("CARGODRONE", 2, 28, 10, d_ddrone)
p = Pad(13, 10); box(p, 0, 0, 13, 10, "B87840", "E8A860", "7A4A24"); p.r(6, 1, 1, 8, "FFE0A0"); p.r(2, 5, 3, 2, WH); spr("PARCEL", p)
def d_koi(p, i):  # Hologramm-Werbung: schwimmender Koi
    box(p, 0, 0, 42, 20, "0A0C28"); p.r(1, 1, 40, 1, MG); p.r(1, 18, 40, 1, "7A2460")
    for k in range(6): p.r(3 + (k * 13 + 40 - i * 2) % 36, 3 + (k * 5) % 14, 1, 1, "2A94B4")
    hs = [3, 5, 6, 7, 7, 7, 7, 7, 6, 6, 5, 5, 4, 3, 3, 2, 2, 3, 5, 7, 8]
    for x, h in enumerate(hs):  # Kopf links, Schwanz rechts, der Körper schlängelt sich
        y = 10 + round((x / 20) * 2.2 * math.sin(x * .3 - i * .785)); c = OR if x in (4, 5, 6, 7, 11, 12, 13) else "FFF0E0"
        p.r(10 + x, y - h // 2, 1, h, c); p.r(10 + x, y - h // 2 + h - 1, 1, 1, "FFB890")
        if x == 18 or x == 20: p.r(10 + x, y, 1, 1, "0A0C28")
    p.r(12, 8, 1, 2, D0); p.r(17, 13 + i % 2, 4, 2, "FFB070"); p.r(17, 5 + i % 2, 5, 1, OR); p.r(8, 11, 2, 1, "FFB070")
anim("KOI", 8, 42, 20, d_koi)

# ── Räume ──
# items: (Sprite, x, Unterkante, Ebene, Bilder, Tempo)   Ebene 0 = hinten, 1 = vor den Figuren
# fx:    ("sky", x, y, b, h[, 1 = offener Himmel ohne Fenster]) | ("glow", x, y, rx, ry, Farbe, Stärke, Puls[, Gerät]) | ("leds", x, y, b, h) | ("clock", rechts, y)
#        Ein Glühen mit Gerät bleibt auch bei ausgeschaltetem Raumlicht an ("*" = immer).
# spots: (x, Haltung, gespiegelt, Dauer s[, benutztes Gerät]); Möbel mit _ON/_OFF zeigen, ob der Platz mit der Nummer belegt ist
def room(key, de, en, w, wall, floor, neon, style, tile, items, fx, spots):
    return dict(key=key, de=de, en=en, w=w, neon=neon, bg=background(w, wall, floor, neon, style, tile, key), items=items, fx=fx, spots=spots)
def desk(x): return [("DESK_FRONT", x, 37, 0, 1, 0), ("@PC", x + 13, 27, 0, 3, 4)]
ROOMS = [
 room("pc", "PC-Raum", "PC room", 178, "2A3160", "3E4A86", CY, "panel", "grate",
  [("LAMP", 18, 2, 0, 1, 0), ("LAMP", 66, 2, 0, 1, 0), ("LAMP", 142, 2, 0, 1, 0), ("HOLOMAP", 99, 20, 0, 8, 6), *desk(5), *desk(52), *desk(131),
   ("COFFEE", 38, 25, 0, 1, 0), ("COFFEE", 164, 25, 0, 1, 0), ("CUSHIONED_BENCH", 21, 43, 0, 1, 0), ("CUSHIONED_BENCH", 68, 43, 0, 1, 0), ("CUSHIONED_BENCH", 147, 43, 0, 1, 0)],
  [("sky", 4, 3, 42, 17), ("sky", 50, 3, 44, 17), ("glow", 119, 11, 30, 16, CY, 70, 0, "*"), ("glow", 27, 14, 24, 16, CY, 60, 0, "PC0"), ("glow", 74, 14, 24, 16, CY, 60, 0, "PC1"), ("glow", 153, 14, 24, 16, CY, 60, 0, "PC2")],
  [(19, "desk", 0, 50), (66, "desk", 0, 50), (145, "desk", 0, 50), (108, "back", 0, 18)]),
 room("lounge", "Pausenraum", "Break room", 146, "3A2468", "5A4496", VI, "panel", "plank",
  [("LAMP", 2, 2, 0, 1, 0), ("WHITEBOARD", 58, 15, 0, 1, 0), ("VENDING", 3, 37, 0, 4, 5), ("SOFA_FRONT", 28, 40, 0, 1, 0), ("SOFA_FRONT", 84, 40, 0, 1, 0), ("PLANT", 127, 42, 0, 1, 0), ("COFFEE_TABLE", 58, 54, 1, 1, 0), ("COFFEE", 66, 37, 1, 1, 0), ("COFFEE", 76, 37, 1, 1, 0)],
  [("sky", 25, 3, 98, 17), ("clock", 144, 2), ("glow", 71, 10, 24, 13, MG, 80, 1, "WHITEBOARD"), ("glow", 12, 18, 16, 22, MG, 50, 0, "*")],
  [(28, "sofa", 0, 35), (44, "sofa", 0, 35), (84, "sofa", 0, 35), (100, "sofa", 0, 35), (6, "back", 0, 12, "VENDING")]),
 room("bedroom", "Schlafzimmer", "Bedroom", 132, "3C2460", "543A86", MG, "soft", "carpet",
  [("POSTER_SKULL", 48, 18, 0, 1, 0), ("WARDROBE", 3, 38, 0, 1, 0), ("NIGHTSTAND", 33, 39, 0, 1, 0), ("BED", 49, 42, 0, 1, 0), ("RUG", 110, 43, 0, 1, 0), ("PLUSH", 112, 41, 0, 1, 0), ("BLANKET#0", 66, 40, 1, 1, 0)],
  [("sky", 68, 3, 56, 16), ("glow", 40, 20, 18, 16, OR, 85, 0), ("glow", 78, 41, 34, 7, VI, 90, 1)],
  [(54, "sleep", 0, 90), (113, "stand", 0, 15)]),
 room("toilet", "Toilette", "Toilet", 62, "2C6478", "5A90A8", CY, "tile", "check",
  [("LAMP", 5, 2, 0, 1, 0), ("WC_SIGN#0", 33, 8, 0, 1, 0), ("STALL#0", 2, 41, 0, 1, 0), ("SINK", 34, 41, 0, 1, 0), ("TOWEL", 56, 22, 0, 1, 0)],
  [("glow", 45, 14, 16, 14, CY, 60, 0), ("glow", 39, 5, 17, 13, RE, 150, 1, "WC")],
  [(8, "hidden", 0, 14, "WC"), (37, "back", 0, 7, "SINK")]),
 room("gaming", "Gaming-Raum", "Gaming room", 150, "38205C", "4A3480", MG, "hex", "carpet",
  [("LAMP", 3, 2, 0, 1, 0), ("RACE", 30, 23, 0, 6, 2), ("ARCADE_A", 106, 38, 0, 4, 5), ("ARCADE_B", 128, 38, 0, 4, 6), ("GAMESHELF", 6, 38, 0, 1, 0), ("BEAN_A", 33, 44, 1, 1, 0), ("BEAN_B", 64, 44, 1, 1, 0)],
  [("glow", 59, 14, 44, 24, MG, 70, 1, "*"), ("glow", 115, 14, 15, 18, CY, 95, 0, "ARCADE_A"), ("glow", 137, 14, 15, 18, MG, 95, 0, "ARCADE_B")],
  [(36, "desk", 0, 60, "RACE"), (67, "desk", 0, 60, "RACE"), (107, "back", 0, 30, "ARCADE_A"), (129, "back", 0, 30, "ARCADE_B")]),
 room("cinema", "Kino", "Cinema", 132, "3A1830", "5A2440", RE, "soft", "carpet",
  [("LAMP", 2, 2, 0, 1, 0), ("SCREEN", 26, 26, 0, 1, 0), ("MOVIEPOSTER", 4, 26, 0, 1, 0), ("POPCORN", 111, 39, 0, 4, 4), ("SEAT", 29, 44, 1, 1, 0), ("SEAT", 55, 44, 1, 1, 0), ("SEAT", 81, 44, 1, 1, 0)],
  [("glow", 66, 14, 56, 30, "B8C8FF", 60, 0, "SCREEN"), ("glow", 120, 12, 14, 14, OR, 60, 0, "*")],
  [(32, "watch", 0, 70, "SCREEN"), (58, "watch", 0, 70, "SCREEN"), (84, "watch", 0, 70, "SCREEN"), (104, "back", 0, 10, "POPCORN")]),
 room("kitchen", "Ramenküche", "Ramen kitchen", 148, "4A2430", "6A4038", OR, "panel", "plank",
  [("LAMP", 2, 2, 0, 1, 0), ("FRIDGE", 3, 39, 0, 1, 0), ("LANTERN", 75, 17, 0, 1, 0), ("LANTERN", 137, 17, 0, 1, 0), ("NOREN", 86, 13, 0, 2, 14), ("BAR", 76, 37, 0, 1, 0), ("STOVE", 24, 44, 1, 1, 0),
   ("STOOL", 81, 44, 1, 1, 0), ("STOOL", 103, 44, 1, 1, 0), ("STOOL", 125, 44, 1, 1, 0)],
  [("sky", 26, 3, 44, 14), ("glow", 79, 10, 22, 20, OR, 95, 0, "LANTERN"), ("glow", 141, 10, 22, 20, OR, 95, 0, "LANTERN"), ("glow", 58, 24, 24, 18, OR, 110, 1, "STOVE")],
  [(38, "bench", 0, 50, "STOVE"), (81, "desk", 0, 25, "BAR"), (103, "desk", 0, 25, "BAR"), (125, "desk", 0, 25, "BAR"), (4, "back", 0, 7, "FRIDGE")]),
 room("plants", "Pflanzenraum", "Plant room", 130, "1C4440", "2E6A58", GR, "metal", "grate",
  [("VINES", 50, 18, 0, 2, 14), ("GROWRACK", 3, 39, 0, 1, 0), ("LAMP", 56, 2, 0, 1, 0), ("TREE", 81, 41, 0, 7, 8), ("WATERTANK", 113, 39, 0, 1, 0), ("TROUGH", 45, 45, 1, 1, 0)],
  [("sky", 104, 3, 22, 14), ("glow", 26, 8, 28, 10, MG, 90, 0, "GROWRACK"), ("glow", 26, 26, 28, 10, MG, 80, 0, "GROWRACK"), ("glow", 94, 16, 22, 20, MG, 60, 1, "*")],
  [(56, "read", 0, 25, "WATERTANK"), (105, "stand", 0, 20), (18, "back", 0, 20)]),
 room("lab", "Chemielabor", "Chemistry lab", 142, "203C5C", "3A6484", GR, "tile", "tile",
  [("LAMP", 95, 2, 0, 1, 0), ("PERIODIC", 26, 17, 0, 1, 0), ("HAZARD", 99, 14, 0, 1, 0), ("CHEMCAB", 3, 38, 0, 1, 0), ("BIOTANK", 115, 42, 0, 8, 5), ("LABBENCH", 23, 44, 1, 1, 0), ("GLASS_A", 24, 27, 1, 8, 4), ("GLASS_B", 69, 27, 1, 8, 4)],
  [("glow", 127, 20, 24, 24, GR, 75, 1, "*"), ("glow", 60, 20, 34, 12, GR, 35, 0, "*"), ("sky", 64, 3, 32, 13)],
  [(52, "bench", 0, 50, "GLASS_A"), (101, "read", 0, 20, "BIOTANK"), (4, "back", 0, 15)]),
 room("clinic", "Cyber-Klinik", "Cyber clinic", 134, "285060", "5A8A98", CY, "tile", "tile",
  [("LAMP", 56, 2, 0, 1, 0), ("IMPLANTS", 3, 41, 0, 1, 0), ("CROSS", 31, 15, 0, 1, 0), ("SCANARM", 52, 11, 0, 1, 0), ("HEART", 84, 19, 0, 8, 2), ("CHAIR", 46, 42, 0, 1, 0), ("BODY", 115, 42, 0, 4, 5)],
  [("glow", 36, 9, 14, 12, GR, 70, 1, "*"), ("glow", 100, 11, 22, 14, GR, 60, 0, "*"), ("glow", 124, 24, 16, 22, CY, 60, 1, "*"), ("glow", 67, 20, 26, 24, CY, 110, 1, "CHAIR")],
  [(58, "sofa", 0, 14, "CHAIR"), (94, "read", 1, 25), (6, "back", 0, 12)]),
 room("armory", "Waffenkammer", "Armory", 132, "3C2C34", "5A4A50", OR, "metal", "grate",
  [("GUNRACK", 4, 30, 0, 1, 0), ("KATANA", 50, 40, 0, 4, 6), ("TARGET", 108, 40, 0, 8, 5), ("WORKBENCH", 68, 42, 0, 1, 0), ("CRATES", 9, 44, 1, 1, 0), ("LAMP", 76, 2, 0, 1, 0)],
  [("glow", 25, 16, 26, 16, OR, 50, 0), ("glow", 58, 14, 14, 18, MG, 75, 1, "*"), ("glow", 117, 24, 16, 20, CY, 60, 1, "*")],
  [(78, "back", 0, 30), (31, "back", 0, 18), (62, "aim", 0, 18, "TARGET")]),
 room("datacenter", "Rechenzentrum", "Data center", 152, "16203C", "26406A", CY, "metal", "grate",
  [("CABLES", 2, 6, 0, 1, 0), ("CABLES", 62, 6, 0, 1, 0), *[("RACK", 3 + k * 21, 41, 0, 1, 0) for k in range(4)], ("GLOBE", 87, 41, 0, 8, 4), ("LAMP", 129, 2, 0, 1, 0), ("FAN", 110, 27, 0, 6, 1), ("RACK", 131, 41, 0, 1, 0)],
  [*[("leds", 5 + k * 21, 7, 8, 30) for k in range(4)], ("leds", 133, 7, 8, 30), ("glow", 45, 42, 46, 8, CY, 70, 1, "*"), ("glow", 98, 16, 20, 18, CY, 70, 1, "*")],
  [(113, "read", 1, 25, "GLOBE"), (16, "back", 0, 20), (58, "back", 0, 20)]),
 room("security", "Überwachung", "Security room", 118, "1C2438", "30384E", RE, "panel", "grate",
  [("MON", 3, 22, 0, 1, 0), ("MON", 41, 22, 0, 1, 0), ("MON", 79, 22, 0, 1, 0), ("LAMP", 48, 2, 0, 1, 0), ("CONSOLE", 26, 39, 0, 5, 5), ("CUSHIONED_BENCH", 53, 43, 0, 1, 0)],
  [("glow", 20, 14, 24, 16, "8CB8FF", 45, 0, "*"), ("glow", 58, 14, 24, 16, "8CB8FF", 45, 0, "*"), ("glow", 96, 14, 24, 16, "8CB8FF", 45, 0, "*")],
  [(51, "desk", 0, 55, "CONSOLE"), (98, "read", 1, 20), (4, "back", 0, 12)]),
 room("club", "Club", "Club", 152, "2A1650", "3A2266", VI, "hex", "carpet",
  [("LAMP", 78, 2, 0, 1, 0), ("SPEAKER", 1, 39, 0, 2, 4), ("SPEAKER", 134, 39, 0, 2, 4), ("EQ", 20, 20, 0, 8, 2), ("BALL", 98, 15, 0, 6, 3), ("DANCEFLOOR", 70, 44, 0, 7, 5), ("DJBOOTH", 22, 44, 1, 1, 0)],
  [("glow", 46, 12, 34, 18, VI, 80, 1, "PARTY"), ("glow", 102, 40, 44, 10, MG, 110, 1, "PARTY"), ("glow", 104, 9, 16, 14, WH, 60, 0, "PARTY")],
  [(38, "bench", 0, 60, "DJBOOTH"), (74, "dance", 0, 35, "DANCEFLOOR"), (94, "dance", 0, 35, "DANCEFLOOR"), (113, "dance", 0, 35, "DANCEFLOOR")]),
 room("garage", "Garage", "Garage", 142, "30344C", "44485C", OR, "metal", "grate",
  [("LAMP", 8, 2, 0, 1, 0), ("LAMP", 112, 2, 0, 1, 0), ("GDOOR", 40, 26, 0, 1, 0), ("TOOLWALL", 5, 20, 0, 1, 0), ("TOOLBOX", 6, 41, 0, 1, 0), ("POSTER_SKULL", 114, 20, 0, 1, 0), ("BARREL", 110, 40, 0, 1, 0), ("BARREL", 125, 42, 0, 1, 0),
   ("LIFTPAD", 50, 44, 0, 1, 0), ("BIKE", 55, 40, 1, 2, 3)],
  [("glow", 72, 42, 32, 9, CY, 100, 1, "*"), ("glow", 20, 12, 26, 16, OR, 45, 0), ("glow", 121, 12, 24, 16, OR, 45, 0)],
  [(37, "read", 0, 30, "BIKEFIX"), (62, "ride", 0, 20, "RIDE"), (10, "back", 0, 15)]),
 room("roof", "Dach", "Roof", 164, "1A1440", "3A3E58", CY, "metal", "grate",
  [("PARAPET", 0, 30, 0, 1, 0), ("KOI", 26, 25, 0, 8, 2), ("ANTENNA", 3, 41, 0, 4, 7), ("ACUNIT", 134, 41, 0, 3, 1), ("PAD", 66, 44, 0, 1, 0)],
  [("sky", 0, 0, 164, 24, 1), ("glow", 47, 14, 32, 18, MG, 70, 1, "KOI"), ("glow", 96, 40, 38, 8, YE, 45, 1)],
  [(74, "stand", 0, 6, "PARCEL"), (112, "back", 0, 25), (46, "back", 0, 20)]),
]

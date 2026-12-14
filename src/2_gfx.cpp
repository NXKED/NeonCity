// ───────────────────────────── Grafik ─────────────────────────────

static const char kAtlasB64[] =
//@@ATLAS_B64@@
;
struct Cell { const char* name; int x, y, w, h; };
static const Cell kCells[] = {
//@@ATLAS_TAB@@
};

static vector<u32> g_atlas;  // ARGB
static int g_atlasW = 0;
static std::map<string, Cell> g_cells;

static bool LoadAtlas() {
    vector<BYTE> raw;
    u32 acc = 0;
    int bits = 0;
    for (const char* p = kAtlasB64; *p && *p != '='; p++) {
        char c = *p;
        int v = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 : c == '+' ? 62 : 63;
        acc = acc << 6 | (u32)v;
        bits += 6;
        if (bits >= 8) { bits -= 8; raw.push_back((BYTE)(acc >> bits)); }
    }
    IStream* st = SHCreateMemStream(raw.data(), (UINT)raw.size());
    if (!st) return false;
    {
        Gdiplus::Bitmap bmp(st);
        int w = (int)bmp.GetWidth(), h = (int)bmp.GetHeight();
        Gdiplus::BitmapData d;
        Gdiplus::Rect r(0, 0, w, h);
        if (w > 0 && bmp.LockBits(&r, Gdiplus::ImageLockModeRead, PixelFormat32bppARGB, &d) == Gdiplus::Ok) {
            g_atlasW = w;
            g_atlas.resize((size_t)(w * h));
            for (int y = 0; y < h; y++) memcpy(&g_atlas[(size_t)(y * w)], (BYTE*)d.Scan0 + y * d.Stride, (size_t)w * 4);
            bmp.UnlockBits(&d);
        }
    }
    st->Release();
    for (auto& c : kCells) g_cells[c.name] = c;
    return !g_atlas.empty();
}

static u32 Alpha(u32 c, int a) { return (c & 0xFFFFFF) | (u32)a << 24; }

// Bild in Kunstpixeln, vormultipliziertes ARGB.
struct Fb {
    int w = 0, h = 0, cx0 = 0, cx1 = 0;
    vector<u32> p;
    vector<float> dk;  // Dunkelheit je Spalte: 0 = Licht an, 1 = aus
    void init(int W, int H) { w = W; h = H; cx0 = 0; cx1 = W; p.assign((size_t)(W * H), 0); dk.assign((size_t)W, 0); }
    void clip(int a, int b) { cx0 = max(0, a); cx1 = min(w, b); }
    void put(int x, int y, u32 c) {  // c: nicht vormultipliziert
        if (x < cx0 || x >= cx1 || y < 0 || y >= h) return;
        u32 a = c >> 24;
        if (!a) return;
        u32& d = p[(size_t)(y * w + x)];
        if (a == 255) { d = c; return; }
        u32 r = 0, ia = 255 - a;
        for (int s = 0; s < 24; s += 8) r |= min<u32>(255, ((c >> s & 255) * a + (d >> s & 255) * ia) / 255) << s;
        d = r | min<u32>(255, a + (d >> 24) * ia / 255) << 24;
    }
    void add(int x, int y, u32 c, int a) {  // Licht aufaddieren, nur wo schon etwas ist
        if (x < cx0 || x >= cx1 || y < 0 || y >= h || a <= 0) return;
        u32& d = p[(size_t)(y * w + x)];
        u32 da = d >> 24, o = d & 0xFF000000;
        for (int s = 0; s < 24; s += 8) o |= min<u32>(da, (d >> s & 255) + (c >> s & 255) * (u32)a / 255) << s;
        d = o;
    }
    void glow(double cx, double cy, double rx, double ry, u32 c, int a) {
        for (int y = (int)(cy - ry); y <= cy + ry; y++)
            for (int x = (int)(cx - rx); x <= cx + rx; x++) {
                double d = hypot((x - cx) / rx, (y - cy) / ry);
                if (d < 1) add(x, y, c, (int)(a * (1 - d) * (1 - d)));
            }
    }
    void rect(int x, int y, int W, int H, u32 c) {
        for (int j = y; j < y + H; j++)
            for (int i = x; i < x + W; i++) put(i, j, c);
    }
};
static u32 Shade(u32 c, double f) {
    u32 r = c & 0xFF000000;
    for (int s = 0; s < 24; s += 8) r |= (u32)min(255.0, max(0.0, (c >> s & 255) * f)) << s;
    return r;
}
static u32 Mix(u32 a, u32 b, double t) {
    u32 r = 0xFF000000;
    for (int s = 0; s < 24; s += 8) r |= (u32)((a >> s & 255) * (1 - t) + (b >> s & 255) * t) << s;
    return r;
}

static u32 Dim(u32 c, double d) {  // Farbe im dunklen Raum, leicht bläulich
    if (d <= 0) return c;
    u32 r = c & 0xFF000000;
    for (int s = 0; s < 24; s += 8) r |= min<u32>(255, (u32)((c >> s & 255) * (1 - d * (s ? 0.86 : 0.78)) + (s ? 1 : 5) * d)) << s;
    return r;
}
struct Fx {
    u32 visor = 0xFF22E6FF;  // ersetzt die Schlüsselfarben des Visiers
    bool lit = false;        // helle Pixel leuchten auch im Dunkeln
    double dim = 0;          // Gerät aus: zusätzlich abdunkeln; -1 = Bildschirm, nie abdunkeln
};
static void Blit(Fb& f, const Cell& c, int sx, int sy, int sw, int sh, int dx, int dy, bool flip = false, Fx fx = {}) {
    for (int y = 0; y < sh; y++)
        for (int x = 0; x < sw; x++) {
            u32 px = g_atlas[(size_t)((c.y + sy + y) * g_atlasW + c.x + sx + (flip ? sw - 1 - x : x))];
            if (px == 0xFF01FEFD) px = fx.visor;
            else if (px == 0xFF03FCFB) px = Mix(fx.visor, 0xFFFFFFFF, 0.65);
            else if (int X = dx + x; X >= 0 && X < f.w && fx.dim >= 0 && (f.dk[(size_t)X] > 0 || fx.dim > 0)) {
                if (!fx.lit || max({px & 255, px >> 8 & 255, px >> 16 & 255}) < 150) px = Dim(px, max((double)f.dk[(size_t)X], fx.dim));
            }
            f.put(dx + x, dy + y, px);
        }
}
static const Cell& C(const char* n) { return g_cells[n]; }
static void Spr(Fb& f, const char* n, int x, int y) { const Cell& c = C(n); Blit(f, c, 0, 0, c.w, c.h, x, y); }

// Text in Kunstpixeln. "Small Fonts" ist eine echte Windows-Pixelschrift.
struct TextMask { int w = 0, h = 0; vector<BYTE> m; };
static const TextMask& MaskText(const wstring& s) {
    static std::map<wstring, TextMask> cache;
    auto it = cache.find(s);
    if (it != cache.end()) return it->second;
    if (cache.size() > 400) cache.clear();
    TextMask t;
    HDC dc = CreateCompatibleDC(nullptr);
    HFONT font = CreateFontW(-8, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, NONANTIALIASED_QUALITY, 0, L"Small Fonts");
    HGDIOBJ of = SelectObject(dc, font);
    SIZE z{};
    GetTextExtentPoint32W(dc, s.c_str(), (int)s.size(), &z);
    t.w = max(1L, z.cx); t.h = max(1L, z.cy);
    BITMAPINFO bi{};
    bi.bmiHeader = {sizeof(BITMAPINFOHEADER), t.w, -t.h, 1, 32, BI_RGB, 0, 0, 0, 0, 0};
    void* bits = nullptr;
    HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    t.m.resize((size_t)(t.w * t.h));
    if (bm) {
        HGDIOBJ ob = SelectObject(dc, bm);
        SetTextColor(dc, 0xFFFFFF);
        SetBkColor(dc, 0);
        TextOutW(dc, 0, 0, s.c_str(), (int)s.size());
        GdiFlush();
        for (size_t i = 0; i < t.m.size(); i++) t.m[i] = (((u32*)bits)[i] & 0xFF) > 127;
        SelectObject(dc, ob);
        DeleteObject(bm);
    }
    SelectObject(dc, of);
    DeleteObject(font);
    DeleteDC(dc);
    return cache[s] = t;
}
static int Text(Fb& f, int x, int y, wstring s, u32 col, int maxW) {
    if (MaskText(s).w > maxW) {
        while (s.size() > 1 && MaskText(s + L"..").w > maxW) s.pop_back();
        while (!s.empty() && s.back() == L' ') s.pop_back();
        s += L"..";
    }
    const TextMask& t = MaskText(s);
    for (int j = 0; j < t.h; j++)
        for (int i = 0; i < t.w; i++)
            if (t.m[(size_t)(j * t.w + i)]) f.put(x + i, y + j, col);
    return t.w;
}

static void Pattern(Fb& f, int x, int y, u32 col, std::initializer_list<const char*> rows) {
    for (const char* r : rows) {
        for (int i = 0; r[i]; i++)
            if (r[i] != ' ') f.put(x + i, y, r[i] == '#' ? col : 0xFF555566);
        y++;
    }
}
// Himmel und Licht zu einer Uhrzeit.
struct Sky { u32 top, bottom, far_, near_; double lit, sun; u32 light; double pos; };  // lit: Fenster, sun: Tageslicht 0..1, pos: Lauf der Sonne
static Sky SkyAt(double hour, double rise, double set) {
    static const Sky k[] = {
        {0xFF1A1440, 0xFFA83A84, 0xFF3A2864, 0xFF100C22, 1.00, 0.00, 0xFF8FB8FF, 0},  // Nacht
        {0xFF4A4A98, 0xFFFF9A78, 0xFF8A5A98, 0xFF3A2858, 0.60, 0.40, 0xFFFFA878, 0},  // Morgengrauen
        {0xFF6AAEE8, 0xFFFFDC9C, 0xFFB0A8C4, 0xFF665E86, 0.12, 0.90, 0xFFFFD68A, 0},  // Vormittag
        {0xFF3C8EDC, 0xFFB4E2F8, 0xFF8EA6CE, 0xFF4E5E8C, 0.06, 1.00, 0xFFFFF2D0, 0},  // Mittag
        {0xFF3E7CC8, 0xFFFFD49A, 0xFF8C90BC, 0xFF4A4C7C, 0.15, 0.85, 0xFFFFDC9A, 0},  // Nachmittag
        {0xFF5A3A90, 0xFFFF7A3C, 0xFF84406E, 0xFF2A1A40, 0.75, 0.35, 0xFFFF8440, 0},  // Abendrot
        {0xFF1A1440, 0xFFA83A84, 0xFF3A2864, 0xFF100C22, 1.00, 0.00, 0xFF8FB8FF, 0}};
    if (set < rise + 5) set = rise + 5;
    const double at[] = {rise - 1.2, rise + 0.2, rise + 2, (rise + set) / 2, set - 2, set, set + 1.3};
    Sky r = k[0];
    for (int i = 0; i < 6; i++) {
        if (hour < at[i] || hour >= at[i + 1]) continue;
        double t = (hour - at[i]) / (at[i + 1] - at[i]);
        const Sky &a = k[i], &b = k[i + 1];
        r = {Mix(a.top, b.top, t), Mix(a.bottom, b.bottom, t), Mix(a.far_, b.far_, t), Mix(a.near_, b.near_, t), a.lit + (b.lit - a.lit) * t, a.sun + (b.sun - a.sun) * t, Mix(a.light, b.light, t), 0};
    }
    r.pos = (hour - rise) / (set - rise);
    return r;
}
// Skyline: Hochhäuser mit Lichtern, nachts Regen, ab und zu ein fliegendes Auto, tagsüber Sonne.
static void Skyline(Fb& f, int x0, int y0, int w, int h, u32 seed, u32 neon, int frame, const Sky& sky, bool sun) {
    double night = 1 - sky.sun, glow = min(1.0, sky.sun * 3);  // glow: wie weit der Himmel am Horizont leuchtet
    for (int y = 0; y < h; y++) f.rect(x0, y0 + y, w, 1, Mix(sky.top, Mix(sky.bottom, neon, 0.3 * night), min(1.0, 0.8 * y * y / (h * h) * (1 - glow) + 1.7 * y / h * glow)));
    if (sun && sky.sun > 0.05) {
        double cx = x0 + w * (0.12 + 0.76 * min(1.0, max(0.0, sky.pos))), cy = y0 + h * (0.5 - 0.32 * sin(3.1416 * min(1.0, max(0.0, sky.pos))));
        u32 c = Mix(0xFFFF6A50, 0xFFFFF6D8, min(1.0, sky.sun * 1.1));
        f.clip(x0, x0 + w);
        for (int y = y0; y < y0 + h; y++)
            for (int x = x0; x < x0 + w; x++) {
                double d = hypot(x - cx, y - cy);
                if (d < 2.6) f.put(x, y, c); else f.add(x, y, c, (int)(110 * max(0.0, 1 - d / 13)));
            }
    }
    auto rnd = [&](u32 a, u32 b) { u32 v = (a * 374761393u + b * 668265263u) ^ seed; v = (v ^ (v >> 13)) * 1274126177u; return v ^ (v >> 16); };
    for (int layer = 0; layer < 2; layer++) {
        u32 body = layer ? sky.near_ : sky.far_, glass = Mix(body, 0xFFD8ECFF, layer ? 0.16 : 0.22);
        for (int bx = -(int)(rnd(9, (u32)layer) % 4), i = 0; bx < w; i++) {
            u32 q = rnd((u32)i, 17 + (u32)layer);
            int bw = 4 + (int)(q % 5), bh = h * (layer ? 25 + (int)(q >> 4) % 50 : 50 + (int)(q >> 4) % 45) / 100;
            for (int x = max(0, bx); x < min(w, bx + bw); x++) f.rect(x0 + x, y0 + h - bh, 1, bh, x == bx ? Mix(body, sky.light, 0.35 * sky.sun) : body);
            for (int y = 1; y < bh; y += 2)
                for (int x = 1; x < bw - 1; x += 2) {
                    u32 l = rnd((u32)(i * 31 + x), (u32)(y * 7 + layer));
                    if (l % 5 > 1 || bx + x < 0 || bx + x >= w || (l % 11 == 0 && (frame / 20 + l) % 7 == 0)) continue;
                    bool on = (l >> 8) % 100 < sky.lit * 100;
                    f.put(x0 + bx + x, y0 + h - bh + y, on ? Shade(l % 5 ? 0xFFFFD27A : neon, layer ? 1.0 : 0.7) : glass);
                }
            if (!(q >> 9 & 3) && bx + bw / 2 > 0 && bx + bw / 2 < w && bh + 3 < h) {
                f.rect(x0 + bx + bw / 2, y0 + h - bh - 2, 1, 2, body);
                if ((frame / 8 + i) % 3 == 0) f.put(x0 + bx + bw / 2, y0 + h - bh - 3, 0xFFFF4A5E);
            }
            bx += bw + (int)(q >> 12) % 2;
        }
    }
    int car = (frame + (int)(seed % 400)) % 400;
    if (car < w && h > 8) { f.put(x0 + car, y0 + 2 + (int)(seed % 3), sky.sun > 0.5 ? 0xFF2A3050 : 0xFFFFFFFF); if (car) f.put(x0 + car - 1, y0 + 2 + (int)(seed % 3), 0xFFFF3FA4); }
    for (int i = 0; i < w / 5 * night; i++) {
        int rx = (int)(rnd((u32)i, 77) % (u32)w), ry = (int)((rnd((u32)i, 78) + (u32)frame * 2) % (u32)(h + 4)) - 2;
        for (int k = 0; k < 2; k++) if (ry + k >= 0 && ry + k < h) f.add(x0 + rx, y0 + ry + k, 0xFF8FB8FF, 70);
    }
}
static void Frame1(Fb& f, int x, int y, int w, int h, u32 c) {
    f.rect(x, y, w, 1, c); f.rect(x, y + h - 1, w, 1, c); f.rect(x, y, 1, h, c); f.rect(x + w - 1, y, 1, h, c);
}

static void Upscale(const Fb& f, int scale, int srcX, u32* dst, int dw, int dh, int radius) {
    for (int y = 0; y < dh; y++) {
        int sy = min(f.h - 1, y / scale);
        for (int x = 0; x < dw; x++) {
            int sx = srcX + x / scale;
            dst[y * dw + x] = sx >= 0 && sx < f.w ? f.p[(size_t)(sy * f.w + sx)] : 0;
        }
    }
    radius = min(radius, min(dw, dh) / 2);
    for (int y = 0; y < radius; y++)
        for (int x = 0; x < radius; x++) {
            double d = radius - hypot(radius - x - 0.5, radius - y - 0.5) + 0.5;
            if (d >= 1) continue;
            int a = d <= 0 ? 0 : (int)(d * 255);
            for (int k = 0; k < 4; k++) {
                u32& p = dst[(k & 1 ? dh - 1 - y : y) * dw + (k & 2 ? dw - 1 - x : x)];
                u32 r = 0;
                for (int s = 0; s < 32; s += 8) r |= (p >> s & 255) * (u32)a / 255 << s;
                p = r;
            }
        }
}

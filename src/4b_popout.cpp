// ───────────────────────────── Großes Fenster ─────────────────────────────
// Zeigt dieselbe Basis wie die Taskleiste, nur größer: Die Räume werden in Reihen umbrochen,
// sodass sie das Fenster möglichst gut füllen. Es gibt nur eine Welt, beide Ansichten laufen gleich.

static World g_world;
static HWND g_pop;
static int g_focus = -1;  // nur diesen Raum zeigen, -1 = alle
struct Place { int room, x, y, a, w; };  // Raum an (x, y), zeigt die Spalten a..a+w der Basis
static vector<Place> g_places;
static double g_popScale = 1;
static int g_popX = 0, g_popY = 0;
static const u32 kPopBack = 0xFF07060F;

static void Menu(int room, HWND owner);
static void Tick();

static bool PopActive() { return g_pop && IsWindowVisible(g_pop) && !IsIconic(g_pop); }

// Verteilt die Räume auf Reihen und liefert die Größe in Kunstpixeln.
static SIZE PopLayout(const World& w, int cw, int ch, int focus) {
    const int gap = 3, H = w.fb.h;
    vector<Hit> rooms;
    for (auto& h : w.hits)
        if (focus < 0 || h.room == focus) rooms.push_back(h);
    g_places.clear();
    if (rooms.empty()) return {0, 0};
    auto width = [&](size_t i) { return rooms[i].x1 - rooms[i].x0; };
    auto rowsFor = [&](int limit) {  // Reihen, wenn keine breiter als limit sein darf
        int rows = 1, x = 0;
        for (size_t i = 0; i < rooms.size(); i++) {
            if (x && x + gap + width(i) > limit) { rows++; x = 0; }
            x += (x ? gap : 0) + width(i);
        }
        return rows;
    };
    int widest = 0, all = -gap;
    for (size_t i = 0; i < rooms.size(); i++) { widest = max(widest, width(i)); all += width(i) + gap; }
    double best = 0;
    int limit = all, rows = 1;
    for (int k = 1; k <= (int)rooms.size(); k++) {
        int lo = widest, hi = all;
        while (lo < hi) { int mid = (lo + hi) / 2; if (rowsFor(mid) <= k) hi = mid; else lo = mid + 1; }
        double s = min((double)cw / (lo + 2 * gap), (double)ch / (k * (H + gap) + gap));
        if (s > best) { best = s; limit = lo; rows = rowsFor(lo); }
    }
    SIZE z{limit + 2 * gap, rows * (H + gap) + gap};
    int y = gap;
    for (size_t i = 0; i < rooms.size();) {
        size_t e = i;
        int x = 0;
        for (; e < rooms.size() && (!x || x + gap + width(e) <= limit); e++) x += (x ? gap : 0) + width(e);
        for (int px = ((int)z.cx - x) / 2; i < e; i++) { g_places.push_back({rooms[i].room, px, y, rooms[i].x0, width(i)}); px += width(i) + gap; }
        y += H + gap;
    }
    return z;
}
// Vergrößert stufenlos, aber mit scharfen Pixelkanten: nur Zielpixel genau auf einer Kante werden gemischt.
static void PopCompose(const World& w, int cw, int ch, int focus, vector<u32>& out) {
    out.assign((size_t)cw * (size_t)ch, kPopBack);
    SIZE z = PopLayout(w, cw, ch, focus);
    if (!z.cx) return;
    static vector<u32> art;
    art.assign((size_t)(z.cx * z.cy), kPopBack);
    for (auto& p : g_places)
        for (int y = 0; y < w.fb.h; y++) memcpy(&art[(size_t)((p.y + y) * z.cx + p.x)], &w.fb.p[(size_t)(y * w.fb.w + p.a)], (size_t)p.w * 4);
    double s = min((double)cw / z.cx, (double)ch / z.cy);
    int dw = min(cw, (int)(z.cx * s)), dh = min(ch, (int)(z.cy * s));
    g_popScale = s;
    g_popX = (cw - dw) / 2;
    g_popY = (ch - dh) / 2;
    struct Tap { int i, t; };  // Quellpixel und Anteil (0..256) des nächsten
    auto taps = [&](int n, int src) {
        vector<Tap> v((size_t)n);
        for (int d = 0; d < n; d++) {
            int i = min(src - 1, (int)(d / s));
            double over = (d + 1) / s - (i + 1);
            v[(size_t)d] = {i, i + 1 < src && over > 0 ? min(256, (int)(over * s * 256)) : 0};
        }
        return v;
    };
    auto mix = [](u32 a, u32 b, int t) {
        u32 rb = (((a & 0xFF00FF) * (u32)(256 - t) + (b & 0xFF00FF) * (u32)t) >> 8) & 0xFF00FF, g = (((a & 0xFF00) * (u32)(256 - t) + (b & 0xFF00) * (u32)t) >> 8) & 0xFF00;
        return 0xFF000000 | rb | g;
    };
    vector<Tap> tx = taps(dw, z.cx), ty = taps(dh, z.cy);
    for (int y = 0; y < dh; y++) {
        u32* d = &out[(size_t)(g_popY + y) * (size_t)cw + (size_t)g_popX];
        Tap v = ty[(size_t)y];
        if (y && !v.t && !ty[(size_t)y - 1].t && ty[(size_t)y - 1].i == v.i) { memcpy(d, d - cw, (size_t)dw * 4); continue; }
        const u32 *r0 = &art[(size_t)(v.i * z.cx)], *r1 = v.t ? r0 + z.cx : r0;
        for (int x = 0; x < dw; x++) {
            Tap h = tx[(size_t)x];
            u32 c = h.t ? mix(r0[h.i], r0[h.i + 1], h.t) : r0[h.i];
            if (v.t) c = mix(c, h.t ? mix(r1[h.i], r1[h.i + 1], h.t) : r1[h.i], v.t);
            d[x] = c;
        }
    }
}
static void PopPaint() {
    RECT r;
    if (!PopActive() || !GetClientRect(g_pop, &r) || r.right < 8 || r.bottom < 8) return;
    static vector<u32> buf;
    PopCompose(g_world, r.right, r.bottom, g_focus, buf);
    BITMAPINFO bi{};
    bi.bmiHeader = {sizeof(BITMAPINFOHEADER), r.right, -r.bottom, 1, 32, BI_RGB, 0, 0, 0, 0, 0};
    HDC dc = GetDC(g_pop);
    SetDIBitsToDevice(dc, 0, 0, (DWORD)r.right, (DWORD)r.bottom, 0, 0, 0, (UINT)r.bottom, buf.data(), &bi, DIB_RGB_COLORS);
    ReleaseDC(g_pop, dc);
}
// Fensterkoordinaten -> Spalte der Basis und Höhe im Raum. Liefert den Raum oder -1.
static int PopHit(int px, int py, int& ax, int& y) {
    int cx = (int)floor((px - g_popX) / g_popScale), cy = (int)floor((py - g_popY) / g_popScale);
    for (auto& p : g_places)
        if (cx >= p.x && cx < p.x + p.w && cy >= p.y && cy < p.y + g_world.fb.h) {
            ax = p.a + cx - p.x;
            y = cy - p.y - g_world.top;
            return p.room;
        }
    return -1;
}

static void PopSave() {
    WINDOWPLACEMENT wp{};
    wp.length = sizeof wp;
    if (!g_pop || !GetWindowPlacement(g_pop, &wp)) return;
    RECT r = wp.rcNormalPosition;
    bool zoomed = wp.showCmd == SW_SHOWMAXIMIZED || (wp.showCmd == SW_SHOWMINIMIZED && (wp.flags & WPF_RESTORETOMAXIMIZED));
    wstring v = std::to_wstring(r.left) + L"," + std::to_wstring(r.top) + L"," + std::to_wstring(r.right - r.left) + L"," + std::to_wstring(r.bottom - r.top) + (zoomed ? L",1" : L",0");
    if (v != S(L"popRect")) SetSetting(L"popRect", v);
}
static void PopClose() {
    PopSave();
    SetSetting(L"popOpen", L"0");
    HWND h = g_pop;
    g_pop = nullptr;
    DestroyWindow(h);
}
static void PopStep(int dir) {  // in der Einzelansicht zum nächsten Raum
    auto& v = g_world.shown;
    auto it = std::find(v.begin(), v.end(), g_focus);
    if (g_focus < 0 || it == v.end()) return;
    g_focus = v[(size_t)(((int)(it - v.begin()) + dir + (int)v.size()) % (int)v.size())];
    PopPaint();
}
static LRESULT CALLBACK PopProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    int ax = 0, y = 0, room;
    switch (msg) {
        case WM_ERASEBKGND: return 1;
        case WM_PAINT: ValidateRect(h, nullptr); PopPaint(); return 0;
        case WM_SIZE: PopPaint(); return 0;
        case WM_GETMINMAXINFO: ((MINMAXINFO*)lp)->ptMinTrackSize = {320, 160}; return 0;
        case WM_ENTERSIZEMOVE: SetTimer(h, 1, 15, nullptr); return 0;  // beim Ziehen weiterlaufen
        case WM_EXITSIZEMOVE: KillTimer(h, 1); PopSave(); return 0;
        case WM_TIMER: Tick(); return 0;
        case WM_DPICHANGED: {
            RECT* r = (RECT*)lp;
            SetWindowPos(h, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
            return 0;
        }
        case WM_SETCURSOR:
            if (LOWORD(lp) != HTCLIENT) break;
            {
                POINT p;
                GetCursorPos(&p);
                ScreenToClient(h, &p);
                int r;
                string n = PopHit(p.x, p.y, ax, y) < 0 ? "-" : Under(g_world, ax, y, r);
                SetCursor(LoadCursor(nullptr, n == "" || n == "-" ? IDC_ARROW : IDC_HAND));
            }
            return TRUE;
        case WM_LBUTTONDOWN:
        case WM_LBUTTONDBLCLK: {
            room = PopHit(GET_X_LPARAM(lp), GET_Y_LPARAM(lp), ax, y);
            if (room < 0) return 0;
            int r;
            bool wall = Under(g_world, ax, y, r) == "";
            Click(g_world, ax, y);  // beim Doppelklick schaltet der zweite Klick das Licht wieder zurück
            if (msg == WM_LBUTTONDBLCLK && wall) g_focus = g_focus < 0 ? room : -1;
            PopPaint();
            return 0;
        }
        case WM_RBUTTONUP: Menu(PopHit(GET_X_LPARAM(lp), GET_Y_LPARAM(lp), ax, y), h); return 0;
        case WM_MOUSEWHEEL: PopStep(GET_WHEEL_DELTA_WPARAM(wp) > 0 ? -1 : 1); return 0;
        case WM_KEYDOWN:
            if (wp == VK_ESCAPE) g_focus = -1;
            if (wp == VK_LEFT) PopStep(-1);
            if (wp == VK_RIGHT) PopStep(1);
            PopPaint();
            return 0;
        case WM_CLOSE: PopClose(); return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}
static HICON PopIcon(int scale) {  // Kopf eines Bewohners als Symbol
    const Cell& c = C("CHAR0");
    int n = 16 * scale;
    vector<u32> px((size_t)(n * n));
    for (int y = 0; y < n; y++)
        for (int x = 0; x < n; x++) {
            u32 v = g_atlas[(size_t)((c.y + 5 + y / scale) * g_atlasW + c.x + 16 + x / scale)];
            px[(size_t)(y * n + x)] = v == 0xFF01FEFD ? 0xFF22E6FF : v == 0xFF03FCFB ? 0xFFB0F6FF : v;
        }
    vector<BYTE> mask((size_t)(n * n / 8 + n * 4));
    ICONINFO ii{TRUE, 0, 0, CreateBitmap(n, n, 1, 1, mask.data()), CreateBitmap(n, n, 1, 32, px.data())};
    HICON icon = CreateIconIndirect(&ii);
    DeleteObject(ii.hbmMask);
    DeleteObject(ii.hbmColor);
    return icon;
}
static void PopOpen(bool activate) {
    if (g_pop) {
        if (IsIconic(g_pop)) ShowWindow(g_pop, SW_RESTORE);
        SetForegroundWindow(g_pop);
        return;
    }
    static ATOM cls = 0;
    HINSTANCE inst = GetModuleHandleW(nullptr);
    if (!cls) {
        WNDCLASSW wc{};
        wc.style = CS_DBLCLKS;
        wc.lpfnWndProc = PopProc;
        wc.hInstance = inst;
        wc.hIcon = PopIcon(2);
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.lpszClassName = L"TaskbarNeonBasePopout";
        cls = RegisterClassW(&wc);
    }
    g_pop = CreateWindowExW(WS_EX_APPWINDOW, L"TaskbarNeonBasePopout", L"Neon Base", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 800, 400, nullptr, nullptr, inst, nullptr);
    if (!g_pop) return;
    SendMessageW(g_pop, WM_SETICON, ICON_SMALL, (LPARAM)PopIcon(1));
    if (HMODULE dwm = LoadLibraryExW(L"dwmapi.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32))  // dunkle Titelleiste
        if (auto set = (HRESULT(WINAPI*)(HWND, DWORD, const void*, DWORD))(void*)GetProcAddress(dwm, "DwmSetWindowAttribute")) {
            BOOL on = TRUE;
            COLORREF col = 0x1A0A0D;
            set(g_pop, 20, &on, sizeof on);
            set(g_pop, 35, &col, sizeof col);
        }
    int x = 0, y = 0, w = 0, h = 0, zoomed = 0;
    WINDOWPLACEMENT wp{};
    wp.length = sizeof wp;
    RECT r;
    if (swscanf(S(L"popRect").c_str(), L"%d,%d,%d,%d,%d", &x, &y, &w, &h, &zoomed) >= 4 && w >= 200 && h >= 100) {
        r = {x, y, x + w, y + h};
        if (!MonitorFromRect(&r, MONITOR_DEFAULTTONULL)) w = 0;  // Bildschirm nicht mehr da
    }
    if (w < 200) {
        MONITORINFO mi{};
        mi.cbSize = sizeof mi;
        GetMonitorInfoW(MonitorFromWindow(FindBar(I(L"monitor")), MONITOR_DEFAULTTOPRIMARY), &mi);
        int mw = mi.rcWork.right - mi.rcWork.left, mh = mi.rcWork.bottom - mi.rcWork.top;
        w = min(mw * 9 / 10, 1760);
        h = min(mh * 8 / 10, 640);
        r = {mi.rcWork.left + (mw - w) / 2, mi.rcWork.top + (mh - h) / 2, 0, 0};
        r.right = r.left + w;
        r.bottom = r.top + h;
        zoomed = 0;
    }
    wp.rcNormalPosition = r;
    wp.showCmd = zoomed ? SW_SHOWMAXIMIZED : activate ? SW_SHOWNORMAL : SW_SHOWNOACTIVATE;
    SetWindowPlacement(g_pop, &wp);
    if (activate) SetForegroundWindow(g_pop);
    if (!I(L"popOpen")) SetSetting(L"popOpen", L"1");
}
// Je Bild: Einstellungen übernehmen und zeichnen.
static void PopFrame() {
    if (!g_pop) return;
    if (g_focus >= 0 && !g_world.at.count(g_focus)) g_focus = -1;
    bool top = I(L"popTop") != 0, is = (GetWindowLongW(g_pop, GWL_EXSTYLE) & WS_EX_TOPMOST) != 0;
    if (top != is) SetWindowPos(g_pop, top ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    static wstring title;
    wstring t = g_focus < 0 ? wstring(L"Neon Base") : wstring(T(kRooms[(size_t)g_focus].de, kRooms[(size_t)g_focus].en)) + L" – Neon Base";
    if (t != title || GetWindowTextLengthW(g_pop) != (int)t.size()) SetWindowTextW(g_pop, (title = t).c_str());
    PopPaint();
}

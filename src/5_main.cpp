// ───────────────────────────── Fenster und Bedienung ─────────────────────────────

struct Pane { HWND wnd = nullptr; int srcX = 0, w = 0, scroll = 0, a = 0, b = 0; double curX = -1; };  // zeigt Spalten a..b der Basis
static Pane g_pane[2], *g_hot = &g_pane[0];  // g_hot: Fenster unter der Maus
static int g_scale = 1, g_dragX = 0, g_dragOff = 0;
static bool g_drag = false;
static ull g_iniMs = 0;

static int ScaleFor(int h) {
    int f = I(L"pixelScale");
    return f > 0 ? min(f, max(1, h / 22)) : max(1, h / 34);
}
static void Frame(double dt) {
    HWND bar = FindBar(I(L"monitor"));
    RECT rc;
    BarInfo b;
    {
        std::lock_guard<std::mutex> l(g_barMx);
        b = g_bar;
    }
    auto hide = [] { for (auto& p : g_pane) if (IsWindowVisible(p.wnd)) ShowWindow(p.wnd, SW_HIDE); };
    if (!bar || b.bar != bar || !IsWindowVisible(bar) || !GetWindowRect(bar, &rc) ||
        (I(L"hideFullscreen") && FullscreenOn(MonitorFromWindow(bar, MONITOR_DEFAULTTONEAREST)))) {
        if (PopActive()) { RenderWorld(g_world, 44, ReadOpts(), EpochMs(), dt); PopFrame(); }  // das Fenster läuft auch ohne Taskleiste weiter
        return hide();
    }
    int dpi = (int)GetDpiForWindow(bar), barW = rc.right - rc.left, barH = rc.bottom - rc.top;
    auto px = [&](int v) { return MulDiv(v, dpi, 96); };
    int h = max(22, barH - 2 * px(I(L"margin")));
    g_scale = ScaleFor(h);
    int H = h / g_scale, ph = H * g_scale, total = RenderWorld(g_world, H, ReadOpts(), EpochMs(), dt);
    PopFrame();
    if (!total || (PopActive() && I(L"popHideBar"))) return hide();
    static vector<u32> buf;
    auto show = [&](Pane& p, int a, int e, int L, int R, bool fromRight, int off) {  // Spalten a..e in den Bereich L..R
        int avail = fromRight ? R - L + min(0, off) : R - L - max(0, off), full = (e - a) * g_scale;
        if (int mw = I(L"maxWidth")) avail = min(avail, px(mw));
        int w = min(full, max(px(40), avail));
        w -= w % g_scale;
        if (w <= 0) { if (IsWindowVisible(p.wnd)) ShowWindow(p.wnd, SW_HIDE); return; }
        p.a = a; p.b = e; p.w = w;
        p.scroll = max(0, min(p.scroll, full - w));
        p.srcX = a + p.scroll / g_scale;
        buf.resize((size_t)(w * ph));
        Upscale(g_world.fb, g_scale, p.srcX, buf.data(), w, ph, px(I(L"corner")));
        int tx = max(0, min((fromRight ? R - w : L) + off, barW - w));
        // Sanft nachrücken, wenn Nachbarn ihre Breite ändern.
        if (p.curX < 0 || g_drag || fabs(p.curX - tx) < 1) p.curX = tx;
        else p.curX += (tx - p.curX) * min(1.0, dt * 9);
        Present(p.wnd, rc.left + (int)lround(p.curX), rc.top + (barH - ph) / 2 + px(I(L"offsetY")), w, ph, buf.data());
        if (!IsWindowVisible(p.wnd)) ShowWindow(p.wnd, SW_SHOWNOACTIVATE);
    };
    wstring anchor = S(L"anchor");
    int sp = px(I(L"spacing")), L = b.leftEnd + sp, R = b.appsL - sp, L2 = b.rightEnd + sp, R2 = b.trayL - sp;
    int off = g_drag ? g_dragOff : px(I(L"offsetX"));
    if (anchor == L"both") {  // so viele ganze Räume wie möglich links, der Rest rechts der Symbole
        int cut = 0, next = 0;
        for (size_t i = 0; i < g_world.hits.size(); i++)
            if (g_world.hits[i].x1 * g_scale <= R - L) { cut = g_world.hits[i].x1; next = i + 1 < g_world.hits.size() ? g_world.hits[i + 1].x0 : total; }
        show(g_pane[0], 0, cut, L, R, false, 0);
        show(g_pane[1], next, total, L2, R2, false, 0);
    } else {
        bool fromRight = anchor == L"before_tray" || anchor == L"before_start";
        if (anchor == L"left_edge") L = sp;
        if (anchor == L"after_apps" || anchor == L"before_tray") { L = L2; R = R2; }
        else if (b.ok && R - L < px(40)) { L = L2; R = R2; fromRight = false; }
        show(g_pane[0], 0, total, L, R, fromRight, off);
        show(g_pane[1], 0, 0, 0, 0, false, 0);
    }
    Raise();
}

static int ArtX(int px) { return g_hot->srcX + px / max(1, g_scale); }
static int ArtY(int py) { return py / max(1, g_scale) - g_world.top; }
static int RoomAt(int px) {
    int ax = ArtX(px);
    for (auto& h : g_world.hits)
        if (ax >= h.x0 && ax < h.x1) return h.room;
    return -1;
}
static void Menu(int room, HWND owner) {
    HMENU m = CreatePopupMenu(), rm = CreatePopupMenu(), an = CreatePopupMenu(), pt = CreatePopupMenu(), rs = CreatePopupMenu(), sh = CreatePopupMenu(), dy = CreatePopupMenu(), lg = CreatePopupMenu();
    auto add = [](HMENU h, int id, const wstring& t, bool on = false, bool off = false) {
        AppendMenuW(h, MF_STRING | (on ? MF_CHECKED : 0u) | (off ? MF_GRAYED : 0u), (UINT_PTR)id, t.c_str());
    };
    auto sub = [&](HMENU s, PCWSTR t) { AppendMenuW(m, MF_POPUP, (UINT_PTR)s, t); };
    auto sep = [](HMENU h) { AppendMenuW(h, MF_SEPARATOR, 0, nullptr); };
    using Opt = std::pair<PCWSTR, PCWSTR>;
    const Opt anchors[] = {{L"after_left", T(L"Rechts neben Widgets / Media Player", L"Right of widgets / media player")}, {L"left_edge", T(L"Ganz links", L"Far left")},
        {L"before_start", T(L"Links neben dem Startknopf", L"Left of the Start button")}, {L"after_apps", T(L"Rechts neben den App-Symbolen", L"Right of the app icons")},
        {L"before_tray", T(L"Links neben dem Infobereich", L"Left of the system tray")}, {L"both", T(L"Auf beiden Seiten der Symbole", L"On both sides of the icons")}};
    const Opt pets[] = {{L"none", T(L"Keins", L"None")}, {L"cat", T(L"Katze", L"Cat")}, {L"dog", T(L"Hund", L"Dog")}, {L"drone", T(L"Mini-Bot: Drohne", L"Mini bot: drone")},
        {L"wheel", T(L"Mini-Bot: Einrad", L"Mini bot: wheel")}, {L"spider", T(L"Mini-Bot: Spinne", L"Mini bot: spider")}, {L"all", T(L"Alle zusammen", L"All of them")}};
    const Opt toggles[] = {{L"labels", T(L"Raumnamen", L"Room names")}, {L"skyline", T(L"Fenster mit Skyline", L"Skyline windows")}, {L"border", T(L"Rahmen um Räume", L"Border around rooms")},
        {L"emptyDark", T(L"Licht aus in leeren Räumen", L"Lights off in empty rooms")}, {L"lightning", T(L"Blitze in der Nacht", L"Lightning at night")},
        {L"popTop", T(L"Fenster immer im Vordergrund", L"Window always on top")}, {L"popHideBar", T(L"Taskleiste ausblenden, solange das Fenster offen ist", L"Hide taskbar view while the window is open")}};
    const Opt days[] = {{L"night", T(L"Immer Nacht", L"Always night")}, {L"auto", T(L"Nach Uhrzeit", L"Follow the clock")}, {L"morning", T(L"Morgen", L"Morning")}, {L"day", T(L"Tag", L"Day")}, {L"evening", T(L"Abend", L"Evening")}};
    const Opt langs[] = {{L"auto", T(L"Automatisch", L"Automatic")}, {L"de", L"Deutsch"}, {L"en", L"English"}};
    const int counts[] = {0, 2, 4, 6, 8, 12};
    vector<int> cur = ParseRooms(S(L"rooms"));
    auto pos = std::find(cur.begin(), cur.end(), room);
    bool windows = false;
    add(m, 18, T(L"Großes Fenster", L"Pop-out window"), g_pop != nullptr);
    if (g_pop && g_focus >= 0) add(m, 20, T(L"Fenster: alle Räume zeigen", L"Window: show all rooms"));
    sep(m);
    if (pos != cur.end())
        windows = HasBlinds(kRooms[(size_t)room]);
    if (pos != cur.end()) {
        wstring n = T(kRooms[(size_t)room].de, kRooms[(size_t)room].en);
        if (!g_pop || g_focus != room) add(m, 19, n + T(L": groß im Fenster", L": open in window"));
        add(m, 13, n + (g_world.st[room].light ? T(L": Licht aus", L": light off") : T(L": Licht an", L": light on")));
        if (windows) add(m, 14, n + T(L": Jalousie", L": blinds"), g_world.st[room].blind > 0.5);
        add(m, 10, n + T(L": nach links", L": move left"), false, pos == cur.begin());
        add(m, 11, n + T(L": nach rechts", L": move right"), false, pos + 1 == cur.end());
        add(m, 12, n + T(L": ausblenden", L": hide"), false, cur.size() == 1);
        sep(m);
    }
    for (int i = 0; i < (int)kRooms.size(); i++) add(rm, 100 + i, T(kRooms[(size_t)i].de, kRooms[(size_t)i].en), std::find(cur.begin(), cur.end(), i) != cur.end());
    sep(rm);
    add(rm, 98, T(L"Alle zeigen", L"Show all"));
    auto list = [&](HMENU h, int id, const auto& opts, PCWSTR key) { for (auto& s : opts) add(h, id++, s.second, S(key) == s.first); };
    list(an, 200, anchors, L"anchor");
    sep(an);
    add(an, 250, T(L"Versatz zurücksetzen", L"Reset offset"));
    list(pt, 300, pets, L"pet");
    list(lg, 450, langs, L"language");
    list(dy, 480, days, L"daytime");
    int id = 350;
    for (int c : counts) add(rs, id++, std::to_wstring(c), I(L"residents") == c);
    id = 400;
    for (auto& s : toggles) add(sh, id++, s.second, I(s.first) != 0);
    sub(rm, T(L"Räume", L"Rooms"));
    sub(rs, T(L"Bewohner", L"Residents"));
    sub(pt, T(L"Haustier", L"Pet"));
    sub(dy, T(L"Tageszeit", L"Time of day"));
    add(m, 15, T(L"Überall Licht aus", L"All lights off"));
    add(m, 16, T(L"Überall Licht an", L"All lights on"));
    add(m, 17, T(L"Alle Jalousien", L"All blinds"), ParseRooms(S(L"blinds")).size() >= kRooms.size());
    sep(m);
    sub(an, L"Position");
    sub(sh, T(L"Anzeigen", L"Show"));
    sub(lg, T(L"Sprache", L"Language"));
    add(m, 3, T(L"Alle Einstellungen (NeonBase.ini)…", L"All settings (NeonBase.ini)…"));
    sep(m);
    add(m, 4, T(L"Beenden", L"Quit"));
    POINT p;
    GetCursorPos(&p);
    SetForegroundWindow(owner);
    int c = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON | (owner == g_pop ? 0u : TPM_BOTTOMALIGN), p.x, p.y, 0, owner, nullptr);
    DestroyMenu(m);
    if (c == 3) ShellExecuteW(nullptr, L"open", L"notepad.exe", (L"\"" + IniPath() + L"\"").c_str(), nullptr, SW_SHOWNORMAL);
    else if (c == 4) PostQuitMessage(0);
    else if (c == 18) { if (g_pop) PopClose(); else { g_focus = -1; PopOpen(true); } }
    else if (c == 19) { g_focus = room; PopOpen(true); }
    else if (c == 20) g_focus = -1;
    else if (c == 13) SetLight(g_world, room, !g_world.st[room].light);
    else if (c == 14) ToggleBlinds(g_world, room);
    else if (c == 15 || c == 16) for (int r : cur) SetLight(g_world, r, c == 16);
    else if (c == 17) {
        vector<int> all;
        for (int k = 0; k < (int)kRooms.size(); k++) all.push_back(k);
        SetSetting(L"blinds", ParseRooms(S(L"blinds")).size() >= kRooms.size() ? L"" : RoomsToString(all));
    }
    else if ((c >= 10 && c <= 12) || (c >= 98 && c < 200)) {
        if (c == 10) std::iter_swap(pos, pos - 1);
        else if (c == 11) std::iter_swap(pos, pos + 1);
        else if (c == 12) cur.erase(pos);
        else if (c == 98) {
            for (int k = 0; k < (int)kRooms.size(); k++)
                if (std::find(cur.begin(), cur.end(), k) == cur.end()) cur.push_back(k);
        } else {
            auto it = std::find(cur.begin(), cur.end(), c - 100);
            if (it == cur.end()) cur.push_back(c - 100);
            else if (cur.size() > 1) cur.erase(it);
        }
        SetSetting(L"rooms", RoomsToString(cur));
    } else if (c >= 200 && c < 206) { SetSetting(L"anchor", anchors[c - 200].first); SetSetting(L"offsetX", L"0"); }
    else if (c == 250) { SetSetting(L"offsetX", L"0"); SetSetting(L"offsetY", L"0"); }
    else if (c >= 300 && c < 307) SetSetting(L"pet", pets[c - 300].first);
    else if (c >= 350 && c < 356) SetSetting(L"residents", std::to_wstring(counts[c - 350]));
    else if (c >= 400 && c < 407) SetSetting(toggles[c - 400].first, I(toggles[c - 400].first) ? L"0" : L"1");
    else if (c >= 480 && c < 485) SetSetting(L"daytime", days[c - 480].first);
    else if (c >= 450 && c < 453) SetSetting(L"language", langs[c - 450].first);
}
static LRESULT CALLBACK WndProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    POINT p;
    g_hot = &g_pane[h == g_wnd2 && h];
    switch (msg) {
        case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
        case WM_SETCURSOR: {  // Hand über allem, was man anklicken kann
            RECT r;
            GetCursorPos(&p);
            GetWindowRect(h, &r);
            int room;
            string n = Under(g_world, ArtX(p.x - r.left), ArtY(p.y - r.top), room);
            SetCursor(LoadCursor(nullptr, n == "" || n == "-" ? IDC_ARROW : IDC_HAND));
            return TRUE;
        }
        case WM_MOUSEMOVE:
            if (g_drag) {
                GetCursorPos(&p);
                g_dragOff += p.x - g_dragX;
                g_dragX = p.x;
                Frame(0);
            }
            return 0;
        case WM_MOUSEWHEEL:
            g_hot->scroll -= GET_WHEEL_DELTA_WPARAM(wp) / 2;
            return 0;
        case WM_LBUTTONDOWN:
            if (GetKeyState(VK_CONTROL) < 0 && S(L"anchor") != L"both") {
                GetCursorPos(&p);
                g_dragX = p.x;
                g_dragOff = MulDiv(I(L"offsetX"), (int)GetDpiForWindow(h), 96);
                g_drag = true;
                SetCapture(h);
            } else Click(g_world, ArtX(GET_X_LPARAM(lp)), ArtY(GET_Y_LPARAM(lp)));
            return 0;
        case WM_LBUTTONUP:
            if (g_drag) {
                SetSetting(L"offsetX", std::to_wstring(MulDiv(g_dragOff, 96, (int)GetDpiForWindow(h))));
                ReleaseCapture();
            }
            return 0;
        case WM_CAPTURECHANGED: g_drag = false; return 0;
        case WM_RBUTTONUP: Menu(RoomAt(GET_X_LPARAM(lp)), h); return 0;
        case WM_CLOSE: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}
static ull g_last = 0, g_next = 0;
static void Tick() {  // nächstes Bild, sobald es fällig ist
    ull t = GetTickCount64();
    if (t < g_next) return;
    WIN32_FILE_ATTRIBUTE_DATA d{};
    GetFileAttributesExW(IniPath().c_str(), GetFileExInfoStandard, &d);
    ull im = FtMs(d.ftLastWriteTime);
    if (im != g_iniMs) {
        if (g_iniMs) LoadSettings();
        g_iniMs = im;
    }
    if (!g_drag) Frame(g_last ? min(0.5, (double)(t - g_last) / 1000) : 0);
    g_last = t;
    g_next = t + (ull)(1000 / min(30, max(2, I(L"fps"))));
}
static void CALLBACK OnForeground(HWINEVENTHOOK, DWORD, HWND, LONG, LONG, DWORD, DWORD) {
    Raise();
}

static void RunWindow() {
    SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    if (HMODULE ux = LoadLibraryExW(L"uxtheme.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32)) {  // dunkles Menü
        auto setMode = (int(WINAPI*)(int))(void*)GetProcAddress(ux, MAKEINTRESOURCEA(135));
        auto flush = (void(WINAPI*)())(void*)GetProcAddress(ux, MAKEINTRESOURCEA(136));
        if (setMode && flush) { setMode(2); flush(); }
    }
    HINSTANCE inst = GetModuleHandleW(nullptr);
    WNDCLASSW wc{};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = inst;
    wc.lpszClassName = L"TaskbarNeonBase";
    RegisterClassW(&wc);
    g_wnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TOPMOST, wc.lpszClassName, L"Neon Base", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, inst, nullptr);
    g_wnd2 = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TOPMOST, wc.lpszClassName, L"Neon Base 2", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, inst, nullptr);
    g_pane[0].wnd = g_wnd;
    g_pane[1].wnd = g_wnd2;
    HWINEVENTHOOK h1 = SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, nullptr, OnForeground, 0, 0, WINEVENT_OUTOFCONTEXT);
    HWINEVENTHOOK h2 = SetWinEventHook(EVENT_OBJECT_REORDER, EVENT_OBJECT_REORDER, nullptr, OnForeground, 0, 0, WINEVENT_OUTOFCONTEXT);
    if (I(L"popOpen")) PopOpen(false);
    for (bool run = true; run;) {
        MSG m;
        while (run && PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) {
            if (m.message == WM_QUIT) { run = false; break; }
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
        if (!run) break;
        Tick();
        ull t = GetTickCount64();
        if (g_next > t) MsgWaitForMultipleObjects(0, nullptr, FALSE, (DWORD)(g_next - t), QS_ALLINPUT);
    }
    if (g_pop) { PopSave(); DestroyWindow(g_pop); g_pop = nullptr; }
    UnhookWinEvent(h1);
    UnhookWinEvent(h2);
    DestroyWindow(g_wnd2);
    DestroyWindow(g_wnd);
}

// --shots <Datei> [Höhe] [Sekunden]: rendert die Basis in eine Datei, zum Prüfen der Grafik.
// Mit --record entstehen fortlaufende Bilder <Datei>0000.png … (12 je Sekunde).
// Ablauf "Sekunde:Raum:x:y;…" klickt, "Sekunde:Raum:go:Platz:Bewohner;…" setzt einen Bewohner auf einen Platz.
static int Shots(const wstring& file, int H, int seconds, bool record, const wstring& script) {
    srand(11);
    World w;
    struct Step { double at; int room, x, y, who; };
    vector<Step> steps;
    for (size_t a = 0; a < script.size();) {
        size_t e = min(script.size(), script.find(L';', a));
        wstring s = script.substr(a, e - a);
        a = e + 1;
        WCHAR room[32] = L"";
        Step t{0, -1, 0, 0, -1};
        if (swscanf(s.c_str(), L"%lf:%31[^:]:go:%d:%d", &t.at, room, &t.x, &t.who) != 4) { t.who = -1; swscanf(s.c_str(), L"%lf:%31[^:]:%d:%d", &t.at, room, &t.x, &t.y); }
        t.room = RoomIndex(room);
        if (t.who >= 0 && t.room >= 0 && (t.x < 0 || t.x >= (int)kRooms[(size_t)t.room].spots.size())) return 5;
        if (t.room >= 0) steps.push_back(t);
    }
    CLSID png;
    CLSIDFromString(L"{557CF406-1A04-11D3-9A73-0000F81EF32E}", &png);
    ull t0 = EpochMs();
    for (int i = 0, n = seconds * 12; i <= n; i++) {
        int total = RenderWorld(w, H, ReadOpts(), t0 + (ull)i * 83, 1 / 12.0);
        for (auto& s : steps) {
            if (i != (int)(s.at * 12)) continue;
            if (s.who < 0) Click(w, w.at[s.room] + s.x, s.y);
            else if (s.who < (int)w.people.size()) {
                Person& p = w.people[(size_t)s.who];
                for (auto& q : w.people) if (&q != &p && q.room == s.room && q.spot == s.x) std::swap(q.room, p.room), std::swap(q.spot, p.spot);
                p.room = s.room; p.spot = s.x;
                Arrive(w, p);
            }
        }
        if (!total) return 3;
        if (!record && i < n) continue;
        WCHAR num[16] = L"";
        if (record) wsprintfW(num, L"%04d.png", i);
        Gdiplus::Bitmap b(total, H, total * 4, PixelFormat32bppPARGB, (BYTE*)w.fb.p.data());
        if (b.Save((file + num).c_str(), &png, nullptr) != Gdiplus::Ok) return 4;
    }
    return 0;
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, LPWSTR, int) {
    int n;
    LPWSTR* v = CommandLineToArgvW(GetCommandLineW(), &n);
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    Gdiplus::GdiplusStartupInput gi;
    ULONG_PTR gt;
    Gdiplus::GdiplusStartup(&gt, &gi, nullptr);
    if (!LoadAtlas()) return 2;
    if (n >= 3 && (!wcscmp(v[1], L"--shots") || !wcscmp(v[1], L"--record") || !wcscmp(v[1], L"--pop"))) {
        LoadSettings();
        if (!wcscmp(v[1], L"--pop") && n >= 5) {  // --pop <Datei> <Breite> <Höhe> [Raum]: großes Fenster als Bild
            srand(11);
            for (int i = 0; i < 40; i++) RenderWorld(g_world, 44, ReadOpts(), EpochMs() + (ull)i * 83, 1 / 12.0);
            vector<u32> px;
            int w = _wtoi(v[3]), h = _wtoi(v[4]);
            PopCompose(g_world, w, h, n > 5 ? RoomIndex(v[5]) : -1, px);
            CLSID png;
            CLSIDFromString(L"{557CF406-1A04-11D3-9A73-0000F81EF32E}", &png);
            Gdiplus::Bitmap b(w, h, w * 4, PixelFormat32bppPARGB, (BYTE*)px.data());
            return b.Save(v[2], &png, nullptr) == Gdiplus::Ok ? 0 : 4;
        }
        return Shots(v[2], n > 3 ? _wtoi(v[3]) : 44, n > 4 ? _wtoi(v[4]) : 2, !wcscmp(v[1], L"--record"), n > 5 ? v[5] : L"");
    }
    HANDLE mx = CreateMutexW(nullptr, TRUE, L"TaskbarNeonBase.Single");
    if (GetLastError() == ERROR_ALREADY_EXISTS) return 1;
    WriteDefaultIni();
    UpgradeIni();
    LoadSettings();
    srand((unsigned)GetTickCount());
    std::thread bar(BarThread);
    RunWindow();
    g_stop = true;
    bar.join();
    CloseHandle(mx);
    return 0;
}

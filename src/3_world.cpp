// ───────────────────────────── Räume und Bewohner ─────────────────────────────

enum class Pose { Desk, Watch, Aim, Dance, Ride, Bench, Sofa, Sleep, Stand, Back, Read, Hidden };
struct Item { const char* sprite; int x, y, layer, frames, speed, spot; };  // spot >= 0: hängt von der Belegung ab
enum class FxKind { Sky, Glow, Leds, Clock };
struct Effect { FxKind kind; int x, y, w, h; u32 col; int power; bool pulse; const char* src; };  // src: Gerät, zu dem das Glühen gehört
struct SpotDef { int x; Pose pose; bool flip; int seconds; const char* use; };  // use: benutztes Gerät
struct RoomDef { PCWSTR key, de, en; const char* bg; int w; u32 neon; vector<Item> items; vector<Effect> fx; vector<SpotDef> spots; };
static const vector<RoomDef> kRooms = {
//@@ROOMS@@
};
static const int kUp = 16, kCast = 12;  // kUp: zusätzliche Wandhöhe im Hintergrundbild
static const std::pair<PCWSTR, const char*> kPets[] = {{L"cat", "CAT"}, {L"dog", "DOG"}, {L"drone", "DRONE"}, {L"wheel", "WHEEL"}, {L"spider", "SPIDER"}};

static int RoomIndex(const wstring& key) {
    for (size_t i = 0; i < kRooms.size(); i++)
        if (key == kRooms[i].key) return (int)i;
    return -1;
}
static vector<int> ParseRooms(const wstring& s) {  // "pc, lounge, …": Auswahl und Reihenfolge
    vector<int> r;
    wstring cur;
    for (WCHAR c : s + L",") {
        if (c != L',') {
            if (c != L' ') cur += (WCHAR)towlower(c);
            continue;
        }
        int i = RoomIndex(cur);
        if (i >= 0 && std::find(r.begin(), r.end(), i) == r.end()) r.push_back(i);
        cur.clear();
    }
    return r;
}
static wstring RoomsToString(const vector<int>& v) {
    wstring s;
    for (int i : v) s += (s.empty() ? L"" : L",") + wstring(kRooms[(size_t)i].key);
    return s;
}

struct Opts {
    vector<int> rooms, blinds;
    int gap, residents, glow;
    bool border, labels, sky, emptyDark, lightning;
    u32 borderCol;
    wstring pet;
    Sky day;
};
static u32 HexColor(wstring t, u32 def) {
    if (!t.empty() && t[0] == L'#') t.erase(0, 1);
    WCHAR* e;
    u32 v = wcstoul(t.c_str(), &e, 16);
    return t.size() != 6 || *e ? def : 0xFF000000 | v;
}
static Sky CurrentSky() {
    wstring d = S(L"daytime");
    double rise = min(12, max(2, I(L"sunrise"))), set = min(22, max(13, I(L"sunset"))), h = 0;
    if (d == L"auto") {
        SYSTEMTIME t;
        GetLocalTime(&t);
        h = t.wHour + t.wMinute / 60.0;
    } else if (d == L"morning") h = rise + 1.4;
    else if (d == L"day") h = (rise + set) / 2 + 1;
    else if (d == L"evening") h = set - 0.1;
    return SkyAt(h, rise, set);
}
static Opts ReadOpts() {
    return {ParseRooms(S(L"rooms")), ParseRooms(S(L"blinds")), min(40, max(0, I(L"roomGap"))), min(kCast, max(0, I(L"residents"))), min(200, max(0, I(L"glow"))),
            I(L"border") != 0, I(L"labels") != 0, I(L"skyline") != 0, I(L"emptyDark") != 0, I(L"lightning") != 0, HexColor(S(L"borderColor"), 0xFF0D0A1A), S(L"pet"), CurrentSky()};
}

struct Person {
    int room = -1, spot = -1;  // Ziel: Raum und Platz
    double x = 0;
    bool walking = false, left = false, inside = false, hurry = false;  // inside: hat den Zielraum schon betreten
    ull untilMs = 0, sinceMs = 0, emoteMs = 0;
    char emote = 0;
    u32 visor = 0xFF22E6FF;  // ändert sich in der Cyber-Klinik
};
struct Pet { double x = 20, target = 20; bool left = false, placed = false; ull nextMs = 0, loveMs = 0; };
struct Hit { int x0, x1, room; };
struct Bit { int room; double x, y, vx, vy, g; u32 col; ull until; int size; };  // Teilchen: Funken, Herzen, Popcorn …
struct RoomState {
    bool light = true, sleepBlind = false;  // sleepBlind: Jalousie zu, weil tagsüber jemand schläft
    double dark = 0, blind = 0, curtain = 0;
    ull filmMs = 0;
    std::map<string, ull> t;  // Gerät -> zuletzt ausgelöst
    std::map<string, int> v;  // Gerät -> Schalterstellung
};
struct World {
    Fb fb;
    vector<Person> people;
    vector<Hit> hits;
    vector<int> shown;
    std::map<int, int> at;  // Raum -> linke Kante
    std::map<int, RoomState> st;
    vector<Bit> bits;
    Pet pets[5];
    wstring pet;
    int frame = 0, top = 0;
    double acc = 0, sun = 0;
    ull now = 0, chatMs = 0;
    ull rideMs = 0, rideLen = 0;      // Ausflug mit dem Schwebemotorrad
    ull flashMs = 0, nextFlash = 0;   // Blitz
    vector<u32> prev;                 // letztes Bild für die Überwachungsmonitore
    int prevW = 0, prevH = 0;
};
static const ull kRideOut = 3100;  // Tor auf und hinaus, am Ende dasselbe zurück
static bool HasBlinds(const RoomDef& r) {
    return std::any_of(r.fx.begin(), r.fx.end(), [](const Effect& e) { return e.kind == FxKind::Sky && !e.power; });
}

static const SpotDef& SpotOf(const Person& p) { return kRooms[(size_t)p.room].spots[(size_t)p.spot]; }
static bool Taken(const World& w, int room, int spot, const Person* except) {
    for (auto& p : w.people)
        if (&p != except && p.room == room && p.spot == spot) return true;
    return false;
}
static bool Busy(const World& w, int room, int spot) {
    for (auto& p : w.people)
        if (p.room == room && p.spot == spot && !p.walking) return true;
    return false;
}
static Person* UserOf(World& w, int room, const string& device) {  // wer benutzt das Gerät gerade?
    for (auto& p : w.people)
        if (p.room == room && !p.walking && p.spot >= 0 && device == SpotOf(p).use) return &p;
    return nullptr;
}
static Person* Sleeper(World& w, int room) {
    for (auto& p : w.people)
        if (p.room == room && !p.walking && p.spot >= 0 && SpotOf(p).pose == Pose::Sleep) return &p;
    return nullptr;
}
static bool Fresh(World& w, int room, const string& device, ull ms) {
    auto& t = w.st[room].t;
    auto it = t.find(device);
    return it != t.end() && w.now - it->second < ms;
}
static void Burst(World& w, int room, double x, double y, int n, std::initializer_list<u32> cols, double up, double side, double g, int ms, int size = 1) {
    for (int i = 0; i < n && w.bits.size() < 400; i++) {
        auto r = [] { return rand() % 1000 / 1000.0; };
        w.bits.push_back({room, x + r() * 4 - 2, y + r() * 2 - 1, (r() * 2 - 1) * side, -up * (0.5 + r() * 0.5), g, *(cols.begin() + rand() % (int)cols.size()), w.now + (ull)(ms * (0.6 + r() * 0.6)), size});
    }
}
static void Emote(World& w, Person& p, char kind) { p.emote = kind; p.emoteMs = w.now; }

// ── Licht, Wege und Ereignisse ──
static void SetLight(World& w, int room, bool on) {
    w.st[room].light = on;
    if (Person* p = on ? Sleeper(w, room) : nullptr) { p->untilMs = w.now + 1500; Emote(w, *p, '!'); }  // Licht an weckt
}
static bool Party(World& w, int room) { return UserOf(w, room, "DANCEFLOOR") || UserOf(w, room, "DJBOOTH") || Fresh(w, room, "BALL", 25000); }
static bool Riding(const World& w) { return w.rideMs && w.now - w.rideMs < w.rideLen; }
// Schickt den nächsten freien Bewohner zu einem Gerät.
static Person* Call(World& w, int room, const string& device, char emote) {
    auto& spots = kRooms[(size_t)room].spots;
    for (int s = 0; s < (int)spots.size(); s++) {
        if (device != spots[(size_t)s].use || Taken(w, room, s, nullptr)) continue;
        Person* best = nullptr;
        double bd = 1e9, x = w.at[room] + spots[(size_t)s].x;
        for (auto& p : w.people) {
            if (p.room < 0 || p.hurry || fabs(p.x - x) >= bd) continue;
            Pose k = SpotOf(p).pose;
            if (!p.walking && (k == Pose::Sleep || k == Pose::Hidden || k == Pose::Ride)) continue;
            bd = fabs(p.x - x);
            best = &p;
        }
        if (!best) return nullptr;
        best->inside = best->room == room;
        best->room = room;
        best->spot = s;
        best->walking = best->hurry = true;
        Emote(w, *best, emote);
        return best;
    }
    return nullptr;
}
static bool Film(World& w, int room) { return UserOf(w, room, "SCREEN") || Fresh(w, room, "SCREEN", 25000); }

static bool Choose(World& w, Person& p) {  // nächster freier Platz, möglichst in einem anderen Raum
    vector<std::pair<int, int>> other, same;
    for (int r : w.shown)
        for (int s = 0; s < (int)kRooms[(size_t)r].spots.size(); s++)
            if (!Taken(w, r, s, &p) && !(p.room == r && p.spot == s)) {
                auto& list = r == p.room ? same : other;
                Pose k = kRooms[(size_t)r].spots[(size_t)s].pose;  // Arbeitsplätze öfter besetzen, zu laufenden Filmen dazusetzen
                string use = kRooms[(size_t)r].spots[(size_t)s].use;
                int weight = use == "BAR" ? (UserOf(w, r, "STOVE") ? 3 : 1) : k == Pose::Desk || k == Pose::Bench ? 3 : k == Pose::Watch && Film(w, r) ? 4 : k == Pose::Dance && Party(w, r) ? 3 : 1;
                list.insert(list.end(), (size_t)weight, {r, s});
            }
    auto& from = other.empty() || (!same.empty() && rand() % 4 == 0) ? same : other;
    if (from.empty()) return false;
    auto c = from[(size_t)rand() % from.size()];
    p.inside = c.first == p.room;
    p.room = c.first;
    p.spot = c.second;
    return true;
}
static ull StayMs(const SpotDef& s) { return (ull)(s.seconds * 10 * (60 + rand() % 80)); }

static void Trigger(World& w, int room, const string& n) {  // ein Gerät auslösen, per Klick oder durch einen Bewohner
    RoomState& s = w.st[room];
    s.t[n] = w.now;
    auto pos = [&](PCSTR name) {  // Mitte des Möbels in Raumkoordinaten
        for (auto& it : kRooms[(size_t)room].items)
            if (!strcmp(it.sprite, name)) { const Cell& c = g_cells[name]; return std::pair<double, double>{it.x + c.w / it.frames / 2.0, it.y - c.h / 2.0}; }
        return std::pair<double, double>{20, 20};
    };
    auto [x, y] = pos(n.c_str());
    if (n == "HOLOMAP" || n == "RACE" || n == "TREE" || n == "SCREEN") s.v[n]++;
    if (n == "WARDROBE" || n == "WHITEBOARD" || n == "GROWRACK" || n == "FAN" || n == "FRIDGE" || n == "LANTERN" || n == "KOI" || n == "GDOOR" || n.rfind("PC", 0) == 0) s.v[n] ^= 1;
    if (n == "TREE") Burst(w, room, x, y - 8, 14, {0xFFFFB0DC, 0xFF8CF6FF, 0xFFFFE27A}, 8, 16, 14, 2200);
    if (n == "PLUSH") Burst(w, room, x, y - 4, 4, {0xFFFF4AA0}, 16, 8, 0, 1400, 3);
    if (n == "GLASS_A") Burst(w, room, x - 8, y - 6, 16, {0xFF53FF9A, 0xFFB8FFD0, 0xFF2A9A60}, 16, 8, -4, 1500, 2);
    if (n == "GLASS_B") Burst(w, room, x - 8, y - 6, 16, {0xFFA46BFF, 0xFFD8B8FF, 0xFFFF4AA0}, 16, 8, -4, 1500, 2);
    if (n == "POPCORN") Burst(w, room, x, y - 10, 14, {0xFFFFF4C8, 0xFFFFE8A0, 0xFFFFFFFF}, 42, 16, 90, 1300);
    if (n == "TARGET") Burst(w, room, x, y + 3, 8, {0xFFFFFFFF, 0xFFFFD23F, 0xFF22E6FF}, 18, 26, 60, 500);
    if (n == "KATANA") Burst(w, room, x + 1, y - 4, 12, {0xFFFF3FA4, 0xFFFFFFFF}, 22, 22, 50, 700);
    if (n.rfind("ARCADE", 0) == 0) Burst(w, room, x, y, 6, {0xFFFFD23F, 0xFFFFF0A0}, 26, 14, 80, 900);
    if (n == "MON" || n == "CONSOLE") s.v["CAM"]++;
    if (n == "BIKE" && !Riding(w)) { w.rideMs = w.now; w.rideLen = 2 * kRideOut + (ull)(w.fb.w + 60) * 1000 / 130; }
    if (n == "BIKEFIX") Burst(w, room, 58, 31, 9, {0xFFFFFFFF, 0xFFFFD23F, 0xFFFF9A3C}, 24, 24, 80, 500);
    if (n == "STOVE") Burst(w, room, 61, 24, 12, {0xFFFFB13F, 0xFF53FF9A, 0xFFFF5468, 0xFFFFE27A}, 40, 5, 90, 800);
    if (n == "BAR") Call(w, room, n, 'h');
    if (n == "DJBOOTH" || n == "DANCEFLOOR") Call(w, room, n, 'n');
    if (n == "EQ") s.t["BALL"] = w.now;
    if (n == "ANTENNA") w.flashMs = w.now;
    if (n == "CHAIR") {  // neue Visierfarbe
        static const u32 visor[] = {0xFFFF4AA0, 0xFF53FF9A, 0xFFFFD23F, 0xFFB98CFF, 0xFFFF7A3C, 0xFF22E6FF};
        if (Person* p = UserOf(w, room, n)) {
            int k = rand() % 6;
            p->visor = visor[k] == p->visor ? visor[(k + 1) % 6] : visor[k];
            Burst(w, room, x - 1, 14, 16, {p->visor, 0xFFFFFFFF}, 24, 30, 40, 900);
            Emote(w, *p, 'v');
        } else { s.t.erase(n); Call(w, room, n, '!'); }
    }
    if (n == "PAD") {  // Paket: abholen lassen oder neu bestellen
        if (s.v["PARCEL"]) Call(w, room, "PARCEL", '!');
        else if (!Fresh(w, room, "DROP", 6000)) s.t["DROP"] = w.now;
    }
    if (n == "GLOBE") {  // Alarm: der nächste freie Bewohner rennt hin und behebt ihn
        s.v["ALARM"] = 1;
        Call(w, room, n, '!');
    }
}
static void Arrive(World& w, Person& p) {
    const SpotDef& s = SpotOf(p);
    RoomState& r = w.st[p.room];
    p.walking = p.hurry = false;
    p.inside = true;
    p.sinceMs = w.now;
    p.untilMs = w.now + StayMs(s);
    p.x = w.at[p.room] + s.x;
    string use = s.use;
    if (s.pose == Pose::Sleep) { r.light = false; r.sleepBlind = w.sun > 0.2; }
    if (use == "VENDING" || use == "WATERTANK" || use == "POPCORN" || use == "BIOTANK") Trigger(w, p.room, use);
    if (use == "RIDE") {
        if (Riding(w)) p.untilMs = w.now + 500;
        else { Trigger(w, p.room, "BIKE"); p.untilMs = w.now + w.rideLen; }
    }
    if (use == "PARCEL" && r.v["PARCEL"]) { r.v["PARCEL"] = 0; Emote(w, p, 'h'); Burst(w, p.room, 96, 34, 10, {0xFFFFD23F, 0xFFFFFFFF, 0xFFFF4AA0}, 26, 22, 60, 900); }
    if (use == "RACE" && !Fresh(w, p.room, "RACE", 20000)) Trigger(w, p.room, use);
}
static void Leave(World& w, Person& p) {
    const SpotDef& s = SpotOf(p);
    if (s.pose == Pose::Sleep) { w.st[p.room].light = true; w.st[p.room].sleepBlind = false; }
    if (!strcmp(s.use, "WC")) w.st[p.room].t["FLUSH"] = w.now;
}
static void MovePeople(World& w, int count, double dt) {
    if ((int)w.people.size() != count) w.people.resize((size_t)count);
    for (auto& p : w.people) {
        // Wird der Raum ausgeblendet, sofort woanders weitermachen.
        if (p.room >= 0 && !w.at.count(p.room)) p = Person{};
        if (p.room < 0) {
            if (!Choose(w, p)) continue;
            Arrive(w, p);
        }
        if (!p.walking) {
            p.x = w.at[p.room] + SpotOf(p).x;
            if (w.now < p.untilMs) continue;
            Person old = p;
            if (Choose(w, p)) { Leave(w, old); p.walking = true; }
            else p.untilMs = w.now + 20000;
        }
        if (p.walking) {
            int x0 = w.at[p.room];
            if (!p.inside && p.x + 8 > x0 && p.x + 8 < x0 + kRooms[(size_t)p.room].w) {  // kommt herein: Licht an, außer dort schläft jemand
                p.inside = true;
                if (!Sleeper(w, p.room)) w.st[p.room].light = true;
            }
            double tx = x0 + SpotOf(p).x, d = tx - p.x, step = (p.hurry ? 95 : 38) * dt;
            p.left = d < 0;
            if (fabs(d) > step) p.x += d < 0 ? -step : step;
            else Arrive(w, p);
        }
    }
}
static void Live(World& w, const Opts& o, double dt) {  // alles, was von allein passiert
    if (w.sun > 0.15 || !o.lightning) w.nextFlash = 0;
    else if (!w.nextFlash) w.nextFlash = w.now + 15000 + (ull)(rand() % 30000);
    else if (w.now > w.nextFlash) { w.flashMs = w.now; w.nextFlash = w.now + 25000 + (ull)(rand() % 45000); }
    for (int ri : w.shown) {
        const RoomDef& r = kRooms[(size_t)ri];
        RoomState& s = w.st[ri];
        auto every = [&](const char* dev, ull ms) { if (UserOf(w, ri, dev) && !Fresh(w, ri, dev, ms)) Trigger(w, ri, dev); };
        every("TARGET", 1400);
        every("GLASS_A", 11000);
        every("WATERTANK", 14000);
        every("STOVE", 7000);
        if (!Riding(w)) every("BIKEFIX", 1700);
        if (Person* p = UserOf(w, ri, "CHAIR"); p && w.now - p->sinceMs > 5000 && (!s.t.count("CHAIR") || s.t["CHAIR"] < p->sinceMs)) Trigger(w, ri, "CHAIR");
        if (Person* p = UserOf(w, ri, "DJBOOTH"); p && w.now - p->emoteMs > 7000) Emote(w, *p, 'n');
        if (RoomIndex(L"roof") == ri) {  // Lieferdrohne
            if (!s.t.count("DROP")) s.t["DROP"] = w.now - 35000;
            if (!s.v["PARCEL"] && !Fresh(w, ri, "DROP", 50000)) { s.t["DROP"] = w.now; s.v["LANDED"] = 0; }
            if (w.now - s.t["DROP"] < 3300) s.v["LANDED"] = 0;
            else if (!s.v["LANDED"] && w.now - s.t["DROP"] < 8000) { s.v["LANDED"] = s.v["PARCEL"] = 1; Call(w, ri, "PARCEL", '!'); }
        }
        if (UserOf(w, ri, "SINK")) s.t["SINK"] = w.now;
        if (s.v["ALARM"]) {
            Person* p = UserOf(w, ri, "GLOBE");
            if (p && w.now - p->sinceMs > 2500 && w.now - s.t["GLOBE"] > 3000) { s.v["ALARM"] = 0; Emote(w, *p, 'v'); }
            else if (w.now - s.t["GLOBE"] > 45000) s.v["ALARM"] = 0;
        }
        bool film = Film(w, ri), party = Party(w, ri), windows = false, someone = false;
        if (film && !s.filmMs) s.filmMs = w.now;
        if (!film) s.filmMs = 0;
        for (auto& e : r.fx) windows = windows || (o.sky && e.kind == FxKind::Sky);
        for (auto& p : w.people) someone = someone || (p.room == ri && p.inside);
        bool shut = HasBlinds(r) && (s.sleepBlind || std::find(o.blinds.begin(), o.blinds.end(), ri) != o.blinds.end());
        bool on = s.light && !film && !party && (someone || !o.emptyDark);
        double dark = on ? 0 : film ? 0.85 : party ? 0.5 : windows ? 1 - 0.6 * w.sun * (1 - s.blind) : 1;
        auto slide = [&](double& v, double to, double speed) { v = w.frame <= 1 ? to : v < to ? min(to, v + speed * dt) : max(to, v - speed * dt); };
        slide(s.dark, dark, 4);
        slide(s.blind, shut, 1.8);
        ull ride = w.now - w.rideMs;
        bool gate = RoomIndex(L"garage") == ri && (s.v["GDOOR"] || (Riding(w) && (ride < kRideOut + 400 || ride + kRideOut + 900 > w.rideLen)));
        slide(s.curtain, film || gate, 0.9);
    }
    if (w.now - w.chatMs > 6000) {  // Plaudern im Pausenraum, Reaktionen im Kino
        w.chatMs = w.now;
        vector<Person*> c;
        for (auto& p : w.people)
            if (p.room >= 0 && !p.walking && (SpotOf(p).pose == Pose::Sofa || SpotOf(p).pose == Pose::Watch)) c.push_back(&p);
        if (c.size() > 1) Emote(w, *c[(size_t)rand() % c.size()], "htn"[rand() % 3]);
    }
    for (auto& b : w.bits) { b.x += b.vx * dt; b.y += b.vy * dt; b.vy += b.g * dt; }
    std::erase_if(w.bits, [&](const Bit& b) { return w.now > b.until || b.y > 43; });
}
static bool PetStep(Pet& p, int lo, int hi, ull now, double dt) {
    if (hi <= lo) return false;
    auto in = [&](double v) { return min((double)hi, max((double)lo, v)); };
    p.x = in(p.x);
    p.target = in(p.target);
    if (now - p.loveMs < 1600) return false;
    double d = p.target - p.x;
    if (fabs(d) > 1) {
        p.left = d < 0;
        p.x += (p.left ? -1 : 1) * min(32 * dt, fabs(d));
        p.nextMs = now + 3000 + (ull)(rand() % 12000);
        return true;
    }
    if (now > p.nextMs) p.target = in(p.x + rand() % 400 - 200);
    return false;
}

// ── Klicks ──
static const char* const kClickable[] = {"LAMP", "NIGHTSTAND", "HOLOMAP", "WHITEBOARD", "VENDING", "WARDROBE", "PLUSH", "STALL", "SINK", "RACE", "ARCADE_A", "ARCADE_B", "SCREEN", "POPCORN",
                                        "BIKE", "GDOOR", "STOVE", "FRIDGE", "LANTERN", "BAR", "DJBOOTH", "EQ", "SPEAKER", "BALL", "DANCEFLOOR", "CHAIR", "HEART", "MON", "CONSOLE", "PAD", "ANTENNA", "KOI",
                                        "GROWRACK", "TREE", "WATERTANK", "GLASS_A", "GLASS_B", "BIOTANK", "GUNRACK", "KATANA", "TARGET", "GLOBE", "FAN"};
// Was liegt unter (ax, y)? "" = freie Wand. ax in Kunstpixeln der ganzen Basis, y ab Decke.
static string Under(World& w, int ax, int y, int& room) {
    room = -1;
    for (auto& h : w.hits)
        if (ax >= h.x0 && ax < h.x1) room = h.room;
    if (room < 0) return "-";
    for (int i = 0; i < (int)std::size(kPets); i++)
        if ((w.pet == L"all" || w.pet == kPets[i].first) && abs(ax - (int)w.pets[i].x - 16) < 9 && y > 26) return "#pet" + std::to_string(i);
    for (size_t i = 0; i < w.people.size(); i++) {
        auto& p = w.people[i];
        if (p.room < 0 || ax < p.x + 2 || ax > p.x + 14) continue;
        if (p.walking ? y > 15 : p.room == room && SpotOf(p).pose != Pose::Sleep && SpotOf(p).pose != Pose::Hidden && SpotOf(p).pose != Pose::Ride && y > 18) return "#who" + std::to_string(i);
    }
    const RoomDef& r = kRooms[(size_t)room];
    int x = ax - w.at[room];
    for (int layer = 1; layer >= 0; layer--)
        for (size_t i = r.items.size(); i-- > 0;) {
            auto& it = r.items[i];
            if (it.layer != layer) continue;
            string n = it.sprite;
            const Cell& c = g_cells[n == "@PC" ? "PC_FRONT_OFF" : n == "STALL" ? "STALL_OFF" : n];
            int cw = n == "@PC" ? 18 : c.w / it.frames, y0 = it.y - c.h, y1 = n == "LAMP" ? 5 : it.y;
            if (x < it.x || x >= it.x + cw || y < y0 || y >= y1) continue;
            if (n == "@PC") return "PC" + std::to_string(it.spot);
            for (auto k : kClickable)
                if (n == k) return n;
        }
    for (auto& e : r.fx)
        if (e.kind == FxKind::Sky && !e.power && x >= e.x && x < e.x + e.w && y >= e.y && y <= e.y + e.h) return "SKY";
    return "";
}
static void ToggleBlinds(World& w, int room) {
    if (!HasBlinds(kRooms[(size_t)room])) return;
    RoomState& s = w.st[room];
    vector<int> b = ParseRooms(S(L"blinds"));
    auto it = std::find(b.begin(), b.end(), room);
    if (s.sleepBlind) { s.sleepBlind = false; if (it == b.end()) return; }
    if (it == b.end()) b.push_back(room); else b.erase(it);
    SetSetting(L"blinds", RoomsToString(b));
}
static void Click(World& w, int ax, int y) {
    int room;
    string n = Under(w, ax, y, room);
    if (room < 0) return;
    if (n == "" || n == "LAMP" || n == "NIGHTSTAND") SetLight(w, room, !w.st[room].light);
    else if (n == "SKY") ToggleBlinds(w, room);
    else if (n.rfind("#pet", 0) == 0) {
        Pet& p = w.pets[n[4] - '0'];
        p.loveMs = w.now;
        Burst(w, room, p.x + 16 - w.at[room], 28, 3, {0xFFFF4AA0}, 14, 6, 0, 1300, 3);
    } else if (n.rfind("#who", 0) == 0) Emote(w, w.people[(size_t)atoi(n.c_str() + 4)], "hn!t"[rand() % 4]);
    else if (n == "STALL") w.st[room].t[Busy(w, room, 0) ? "KNOCK" : "FLUSH"] = w.now;
    else Trigger(w, room, n);
}

// ── Zeichnen ──
// Liegende Figur: Kopf im Profil um 90 Grad gedreht, Scheitel links, Gesicht oben.
static void BlitLying(Fb& f, const Cell& c, int dx, int dy, u32 visor) {
    for (int y = 0; y < 15; y++)
        for (int x = 0; x < 16; x++) {
            u32 px = g_atlas[(size_t)((c.y + 68 + y) * g_atlasW + c.x + 16 + x)];
            if (px == 0xFF01FEFD || px == 0xFF03FCFB) px = visor;
            int X = dx + y;
            if (X >= 0 && X < f.w) f.put(X, dy + 15 - x, Dim(px, f.dk[(size_t)X] * 0.8));
        }
}
static void Bubble(Fb& f, int x, int y, char kind) {
    u32 c = kind == '!' ? 0xFFFFB020 : kind == 'h' ? 0xFFFF4AA0 : kind == 'v' ? 0xFF53FF9A : 0xFF22E6FF;
    y = max(0, y);
    f.rect(x, y, 11, 9, 0xFF0D0A1A);
    Frame1(f, x, y, 11, 9, c);
    f.put(x + 2, y + 9, c);
    if (kind == 'h') Pattern(f, x + 3, y + 2, c, {"## ##", "#####", " ### ", "  #  "});
    else if (kind == 'n') Pattern(f, x + 3, y + 2, c, {" ####", " #  #", "## ##", "## ##"});
    else if (kind == 'v') Pattern(f, x + 3, y + 2, c, {"    #", "   # ", "# #  ", " #   "});
    else if (kind == '!') Pattern(f, x + 5, y + 2, c, {"#", "#", "#", " ", "#"});
    else Pattern(f, x + 3, y + 4, c, {"# # #"});
}
static void DrawScreen(Fb& f, World& w, int ri, int x, int y) {  // Kinoleinwand: Vorspann, Film, Vorhang
    RoomState& s = w.st[ri];
    const int W = 72, H = 21;
    x += 4; y += 3;
    if (s.filmMs) {
        ull e = w.now - s.filmMs;
        if (e < 4500) { const Cell& c = C("MOVIE_0"); Blit(f, c, (int)min<ull>(2, e < 1500 ? 0 : (e - 1500) / 1000) * W, 0, W, H, x, y, false, {0, true, -1}); }
        else {
            int film = (s.v["SCREEN"] + (int)((e - 4500) / 16000)) % 3 + 1;
            const Cell& c = g_cells["MOVIE_" + std::to_string(film)];
            Blit(f, c, w.frame / 3 % 8 * W, 0, W, H, x, y, false, {0, true, -1});
        }
    }
    int half = (int)lround((1 - s.curtain) * W / 2) + 3;
    for (int side = 0; side < 2; side++)
        for (int i = 0; i < half; i++) {
            int X = side ? x + W - 1 - i : x + i;
            u32 c = i % 4 == 0 ? 0xFF6A1430 : i % 4 == 2 ? 0xFFD03A5C : 0xFFA02444;
            f.rect(X, y, 1, H, Dim(c, s.dark));
            f.put(X, y + H - 1, Dim(0xFFFFD23F, s.dark));
        }
}
static int BikeLift(const World& w) {  // Höhe über der Plattform
    int bob = w.frame / 9 % 2;
    if (!Riding(w)) return bob;
    double t = (double)(w.now - w.rideMs), back = (double)w.rideLen - t;
    return bob + (int)(9 * min(1.0, max(0.0, (min(t, back) - 900) / 900)));
}
static bool BikeAway(Fb& f, const World& w, int x0) {  // fliegt durchs Tor, wird dabei kleiner; liefert true, solange es nicht auf der Plattform steht
    if (!Riding(w)) return false;
    double t = (double)(w.now - w.rideMs), d = min(t, (double)w.rideLen - t);
    if (d < 1900) return false;
    if (d < kRideOut) {
        bool near_ = d < 2450;
        const Cell& c = C(near_ ? "BIKE_M" : "BIKE_S");
        int up = (int)((d - 1900) / 1200 * 9);
        Blit(f, c, 0, 0, c.w, c.h, x0 + 72 - c.w / 2, w.top + (near_ ? 14 : 13) - up, t > d, {0, true});
    }
    return true;
}
static void Steam(Fb& f, int x, int y, int frame, int n) {
    for (int i = 0; i < n; i++) {
        int k = (frame / 2 + i * 4) % 10;
        f.put(x + i * 2 + (k / 2 + i) % 2, y - k, Alpha(0xFFE6ECFF, 150 - k * 13));
    }
}
static void DrawExtras(Fb& f, World& w, int ri, const string& n, int x0, int X, int Y) {  // bewegliche Teile der neueren Räume
    RoomState& s = w.st[ri];
    const RoomDef& r = kRooms[(size_t)ri];
    int frame = w.frame, top = w.top;
    if (n == "GDOOR") {
        const int W = 58, H = 22;
        int shut = (int)lround((1 - s.curtain) * H);
        if (shut < H) {
            Skyline(f, X + 2, Y + 2, W, H, 4711, r.neon, frame, CurrentSky(), true);
            f.clip(x0, x0 + r.w);
        }
        for (int j = 0; j < shut; j++) {
            u32 c = (H - shut + j) % 5 == 0 ? 0xFF20243C : (H - shut + j) % 5 == 1 ? 0xFF7C86AC : 0xFF545E86;
            f.rect(X + 2, Y + 2 + j, W, 1, Dim(j == shut - 1 ? 0xFFFFB13F : c, s.dark));
        }
        if (s.curtain > 0.02 && s.curtain < 0.98 && frame / 4 % 2) { f.glow(X + 2, Y + 2, 9, 7, 0xFFFFB13F, 200); f.glow(X + W + 1, Y + 2, 9, 7, 0xFFFFB13F, 200); }
    } else if (n == "STOVE") {
        Steam(f, X + 6, Y, frame, 4);
        if (UserOf(w, ri, n) || Fresh(w, ri, n, 4000))
            for (int i = 0; i < 13; i++) {  // Flammen am Wok
                int h = 2 + (int)((u32)(i * 7 + frame * 5) * 2654435761u >> 29);
                for (int k = 0; k < h; k++) f.put(X + 31 + i, Y + 2 - k, k < h / 3 + 1 ? 0xFFFFF0A0 : k < h * 2 / 3 + 1 ? 0xFFFFB13F : 0xD0FF5A3C);
            }
    } else if (n == "BAR") {  // wer sitzt, hat eine Schüssel vor sich
        for (size_t i = 0; i < r.spots.size(); i++)
            if (n == r.spots[i].use && Busy(w, ri, (int)i)) {
                const Cell& c = C("BOWL");
                Blit(f, c, 0, 0, c.w, c.h, x0 + r.spots[i].x + 3, Y - 5, false, {0, true});
                Steam(f, x0 + r.spots[i].x + 5, Y - 6, frame + (int)i * 3, 3);
            }
    } else if (n == "SPEAKER" && Fresh(w, ri, n, 1200)) {
        double t = (double)(w.now - s.t[n]) / 1200;
        for (int a = 0; a < 70; a++) f.put(X + 8 + (int)(cos(a * 0.09) * (8 + t * 40)), Y + 24 + (int)(sin(a * 0.09) * (8 + t * 40) * 0.6), Alpha(0xFFFF3FA4, (int)(230 * (1 - t))));
    } else if (n == "SCANARM") {
        if (Person* p = UserOf(w, ri, "CHAIR")) {
            int y = Y + 9 + (int)(11 + 10 * sin((double)(w.now - p->sinceMs) / 350));
            f.rect(X + 2, y, 26, 1, 0xC08CF6FF);
            for (int i = 2; i < 28; i++) for (int k = 1; k < 5; k++) f.add(X + i, y - k, 0xFF22E6FF, 70 - k * 13);
            for (int k = Y + 9; k < y; k++) { f.add(X + 2, k, 0xFF22E6FF, 60); f.add(X + 27, k, 0xFF22E6FF, 60); }
        }
    } else if (n == "MON") {  // Livebild eines anderen Raums
        int data = RoomIndex(L"datacenter");
        bool alarm = w.at.count(data) && w.st[data].v["ALARM"];
        vector<int> cams;
        for (int k : w.shown) if (k != ri) cams.push_back(k);
        int id = (X - x0) / 38, W = 32, H = 14;
        if (cams.empty() || w.prevH != f.h || w.prevW != f.w || w.prev.size() != f.p.size()) return;
        int cam = alarm ? data : cams[(size_t)(frame / 90 + id * max(1, (int)cams.size() / 3) + s.v["CAM"]) % cams.size()], rw = kRooms[(size_t)cam].w;
        int cx = rw / 2 + (alarm ? (id - 1) * 45 : 0);
        for (auto& p : w.people) if (!alarm && p.room == cam && p.inside) { cx = (int)p.x + 8 - w.at[cam]; break; }  // die Kamera folgt jemandem
        int sx = w.at[cam] + max(0, min(rw - W * 3, cx - W * 3 / 2)), sy = top + 1;
        for (int j = 0; j < H; j++)
            for (int i = 0; i < W; i++) {
                u32 sum[3] = {0, 0, 0}, cnt = 0;
                for (int b = 0; b < 3; b++)
                    for (int a = 0; a < 3; a++) {
                        int px = sx + i * 3 + a, py = sy + j * 3 + b;
                        if (px < w.at[cam] || px >= w.at[cam] + rw || py < 0 || py >= f.h) continue;
                        u32 c = w.prev[(size_t)(py * w.prevW + px)];
                        for (int q = 0; q < 3; q++) sum[q] += c >> (q * 8) & 255;
                        cnt++;
                    }
                if (!cnt) continue;
                u32 c = 0xFF000000;
                double g = (j % 2 ? 1.05 : 1.35);
                for (int q = 0; q < 3; q++) c |= min<u32>(255, (u32)(sum[q] / cnt * g + (q == 2 ? 4 : 10))) << (q * 8);
                f.put(X + 2 + i, Y + 2 + j, c);
            }
        if (frame / 8 % 2) f.rect(X + 31, Y + 3, 2, 2, 0xFFFF5468);
        if (alarm) Frame1(f, X, Y, 36, 18, frame / 6 % 2 ? 0xFFFF2A3C : 0xFF7A1424);
    } else if (n == "PAD") {  // Lieferdrohne und Paket
        ull t = s.t.count("DROP") ? w.now - s.t["DROP"] : 100000;
        const Cell &d = C("CARGODRONE"), &c = C("PARCEL");
        int px = X + 24, py = Y - 4;  // Paket auf der Plattform
        if (t < 5600) {
            double a = min(1.0, t / 2000.0), b = t > 3700 ? (t - 3700) / 1900.0 : 0, in = 1 - (1 - a) * (1 - a);
            int dx = X + 16 + (int)(-70 * (1 - in) + 80 * b * b), dy = top + 2 + (int)(-20 * (1 - in) - 30 * b * b) + frame / 4 % 2;
            int cy = t < 2000 ? dy + 9 : dy + 9 + (int)((py - dy - 9) * min(1.0, (t - 2000) / 1300.0));
            if (t < 3300) {
                f.rect(dx + 14, dy + 8, 1, max(0, cy - dy - 8), 0xFFC8D4FF);
                Blit(f, c, 0, 0, c.w, c.h, dx + 8, cy, false, {0, true});
            }
            Blit(f, d, frame % 2 * 28, 0, 28, d.h, dx, dy, false, {0, true});
            if (t < 3700) f.glow(X + 30, Y + 3, 30, 8, 0xFFFFD23F, 120);
        }
        if (s.v["PARCEL"]) Blit(f, c, 0, 0, c.w, c.h, px, py, false, {0, true});
    }
}
static void DrawItems(Fb& f, World& w, int ri, int x0, int layer) {
    RoomState& s = w.st[ri];
    int frame = w.frame, top = w.top;
    for (auto& it : kRooms[(size_t)ri].items) {
        if (it.layer != layer) continue;
        string n = it.sprite, show = n;
        int frames = it.frames, speed = it.speed;
        Fx fx;
        if (n == "@PC") {  // Bildschirm an, wenn dort jemand sitzt oder nach einem Klick
            bool on = Busy(w, ri, it.spot) != (s.v["PC" + std::to_string(it.spot)] != 0);
            show = on ? "PC_ON" : "PC_FRONT_OFF";
            if (!on) frames = 1;
            fx.lit = on;
        } else if (n == "CUSHIONED_BENCH") {
            if (Busy(w, ri, it.spot)) continue;
        } else if (it.spot >= 0) show += Busy(w, ri, it.spot) ? "_ON" : "_OFF";
        else if (n == "HOLOMAP") { static const char* const v[] = {"HOLOMAP", "HOLO_RADAR", "HOLO_CHART"}; show = v[s.v[n] % 3]; fx.dim = -1; }
        else if (n == "RACE") {
            static const char* const v[] = {"RACE", "GAME_SPACE", "GAME_BLOCKS"};
            show = UserOf(w, ri, n) || Fresh(w, ri, n, 8000) ? v[s.v[n] % 3] : "GAME_IDLE";
            if (show == "GAME_BLOCKS" || show == "GAME_IDLE") speed = 5;
            fx.dim = -1;
        } else if (n == "TREE") { static const char* const v[] = {"TREE", "TREE_B", "TREE_C"}; show = v[s.v[n] % 3]; fx.lit = true; }
        else if (n == "ARCADE_A" || n == "ARCADE_B") { if (UserOf(w, ri, n) || Fresh(w, ri, n, 6000)) fx.lit = true; else { fx.dim = 0.5; speed *= 3; } }
        else if (n == "WHITEBOARD") { if (s.v[n] || (frame % 90 < 3 && frame % 2)) fx.dim = 0.8; else fx.lit = true; }
        else if (n == "GROWRACK") { if (s.v[n]) fx.dim = 0.6; else fx.lit = true; }
        else if (n == "WARDROBE") { if (s.v[n]) show = "WARDROBE_OPEN"; }
        else if (n == "BIOTANK") { if (Fresh(w, ri, n, 4000)) { show = "BIOTANK_ANGRY"; speed = 2; } fx.lit = true; }
        else if (n == "EQ" || n == "DANCEFLOOR") { if (Party(w, ri)) fx.lit = true; else { fx.dim = 0.65; speed *= 6; } }
        else if (n == "SPEAKER") { if (!Party(w, ri) && !Fresh(w, ri, n, 1200)) speed = 1 << 20; }
        else if (n == "FRIDGE") { if (s.v[n] || UserOf(w, ri, n)) { show = "FRIDGE_OPEN"; fx.lit = true; } }
        else if (n == "LANTERN" || n == "KOI") { if (s.v[n]) fx.dim = 0.7; else fx.lit = true; }
        else if (n == "BIKE" && BikeAway(f, w, x0)) continue;
        else if (n == "HEART" || n == "BODY" || n == "BALL" || n == "CONSOLE" || n == "CROSS" || n == "BOWL" || n == "BIKE" || n == "ANTENNA") fx.lit = true;
        else if (n == "VENDING" || n == "KATANA" || n == "TARGET" || n == "GLOBE" || n == "POPCORN" || n.rfind("GLASS", 0) == 0) fx.lit = true;
        const Cell& c = g_cells[show];
        int cw = c.w / frames, X = x0 + it.x, Y = top + it.y - c.h, k = n == "FAN" && s.v[n] ? 0 : frame / speed % frames;
        if (n == "KATANA" && Fresh(w, ri, n, 900)) f.glow(X + 8, Y + 14, 22, 22, 0xFFFF3FA4, 200);
        if (n == "BIKE") Y -= BikeLift(w);
        Blit(f, c, k * cw, 0, cw, c.h, X, Y, false, fx);
        DrawExtras(f, w, ri, n, x0, X, Y);

        ull since = s.t.count(n) ? w.now - s.t[n] : 1u << 30;
        if (n == "SCREEN") DrawScreen(f, w, ri, X, Y);
        if (n == "VENDING" && since < 2600) {  // Dose fällt ins Fach
            Spr(f, "CAN", X + 6, Y + 14 + (int)min(16.0, pow(since / 130.0, 2)));
            f.glow(X + 8, Y + 28, 12, 8, 0xFF53FF9A, 90);
        }
        if (n == "GUNRACK" && since < 1500)  // Waffen laden auf
            for (int g = 0; g < 3; g++) f.glow(X + 6 + since / 1500.0 * 30, Y + 6 + g * 9, 9, 5, g == 0 ? 0xFF22E6FF : g == 1 ? 0xFFFF3FA4 : 0xFF53FF9A, 230);
        if (n == "TARGET" && since < 250) f.glow(X + 9, Y + 16, 16, 16, 0xFFFFFFFF, 190);
        if (n == "SINK" && since < 2500) {
            for (int y = 0; y < 3; y++) f.put(X + 14, Y + 17 + y, (frame + y) % 2 ? 0xFF8CE8FF : 0xFFE8FBFF);
            f.put(X + 12 + frame % 5, Y + 20, 0xFFB8F0FF);
        }
        if (n == "STALL") {
            if (show == "STALL_OFF" && Fresh(w, ri, "FLUSH", 1800))
                for (int i = 0; i < 8; i++) f.put(X + 11 + (i * 5 + frame * 2) % 11, Y + 22 + (i * 3 + frame) % 4, i % 2 ? 0xFF22E6FF : 0xFFE8FBFF);
            if (show == "STALL_ON" && Fresh(w, ri, "KNOCK", 1800)) Bubble(f, X + 9, Y + 11, '!');
        }
    }
}
static void Digits(Fb& f, int right, int y) {  // Digitaluhr
    static const char* const dig[] = {"####.##.##.####", ".#.##..#..#.###", "###..#####..###", "###..####..####", "#.##.####..#..#",
                                      "####..###..####", "####..####.####", "###..#..#..#..#", "####.#####.####", "####.####..####"};
    SYSTEMTIME t;
    GetLocalTime(&t);
    DWORD h24 = 1;
    GetLocaleInfoEx(LOCALE_NAME_USER_DEFAULT, LOCALE_ITIME | LOCALE_RETURN_NUMBER, (LPWSTR)&h24, sizeof h24 / sizeof(WCHAR));
    int h = h24 ? t.wHour : (t.wHour + 11) % 12 + 1, v[] = {h / 10, h % 10, t.wMinute / 10, t.wMinute % 10};
    int x = right - 21;
    f.rect(x, y, 21, 9, 0xFF0D0A1A);
    for (int i = 0, cx = x + 2; i < 4; i++, cx += 4) {
        if (i == 2) {
            if (t.wSecond % 2 == 0) { f.put(cx, y + 3, 0xFFFF4A5E); f.put(cx, y + 5, 0xFFFF4A5E); }
            cx += 2;
        }
        if (!i && !v[0] && !h24) continue;
        for (int k = 0; k < 15; k++)
            if (dig[v[i]][k] == '#') f.put(cx + k % 3, y + 2 + k / 3, 0xFFFF4A5E);
    }
    f.glow(x + 10.5, y + 4.5, 15, 9, 0xFFFF4A5E, 45);
}
static void Outside(Fb& f, World& w, int x, int y, int W, int H, bool open) {  // Blitz und vorbeifliegendes Motorrad
    ull fl = w.flashMs ? w.now - w.flashMs : 1000;
    if (fl < 420)
        for (int j = 0; j < H; j++)
            for (int i = 0; i < W; i++) f.add(x + i, y + j, 0xFFB8C8FF, (int)(95 * (1 - fl / 420.0) * (1 - 0.5 * j / H)));
    if (open && fl < 260)
        for (int j = 0, bx = x + W * 3 / 4; j < H - 4; j++) { bx += (j * 7 + 3) % 5 - 2; f.put(bx, y + j, 0xFFFFFFFF); f.add(bx + 1, y + j, 0xFF8FB8FF, 160); f.add(bx - 1, y + j, 0xFF8FB8FF, 160); }
    if (!Riding(w)) return;
    double t = (double)(w.now - w.rideMs) - (double)kRideOut, len = (double)w.rideLen - 2.0 * kRideOut;
    if (t < 0 || t > len) return;
    const Cell& c = C(open ? "BIKE_M" : "BIKE_S");
    int gx = (int)(-30 + t / len * (f.w + 60)), gy = y + (open ? 6 : H / 2 - 4) + (int)(1.5 * sin(t / 300));
    if (gx + c.w < x || gx - 24 > x + W) return;
    f.clip(x, x + W);
    for (int i = 1; i < 24; i++) f.put(gx - i, gy + c.h * 2 / 3, Alpha(i % 5 ? 0xFF22E6FF : 0xFFFFFFFF, 200 - i * 8));
    for (int j = 0; j < c.h; j++)  // ohne Raumdunkelheit: draußen ist es immer gleich hell
        for (int i = 0; i < c.w; i++) f.put(gx + i, gy + j, g_atlas[(size_t)((c.y + j) * g_atlasW + c.x + i)]);
}
static void DrawWindows(Fb& f, World& w, int ri, const Opts& o, int x0) {  // Aussicht, Jalousie und das Licht, das hereinfällt
    const RoomDef& r = kRooms[(size_t)ri];
    RoomState& s = w.st[ri];
    bool first = true;
    double sun = o.day.sun, open = 1 - s.blind;
    for (auto& e : r.fx) {
        if (e.kind != FxKind::Sky || (!o.sky && !e.power)) continue;
        int x = x0 + e.x, y = w.top + e.y;
        if (e.power) {  // unter freiem Himmel
            Skyline(f, x, 0, e.w, y + e.h, Hash(r.key), r.neon, w.frame, o.day, true);
            f.clip(x0, x0 + r.w);
            Outside(f, w, x, 0, e.w, y + e.h, true);
            f.clip(x0, x0 + r.w);
            for (int k = e.y + e.h; sun > 0.05 && k < 44; k++)
                for (int i = 0; i < e.w; i++) f.add(x + i, w.top + k, o.day.light, (int)(40 * sqrt(sun)));
            continue;
        }
        Skyline(f, x, y, e.w, e.h, Hash(r.key) + (u32)e.x, r.neon, w.frame, o.day, first);
        Outside(f, w, x, y, e.w, e.h, false);
        f.clip(x0, x0 + r.w);
        first = false;
        Frame1(f, x - 1, y - 1, e.w + 2, e.h + 2, 0xFF0D0A1A);
        f.rect(x - 1, y + e.h, e.w + 2, 1, Dim(Mix(0xFF5A6494, o.day.light, 0.5 * sun * open), s.dark * 0.7));
        for (int i = 22; i < e.w - 6; i += 22) f.rect(x + i, y, 1, e.h, 0xFF0D0A1A);
        for (int i = 0; i < e.h; i++)  // Spiegelung im Glas
            if (e.h - i + 4 < e.w) f.add(x + 4 + e.h - i, y + i, 0xFFB8D0FF, 26);
        int rows = (int)lround(s.blind * e.h);
        f.rect(x, y, e.w, 1, Dim(0xFF5F6A9C, s.dark));  // eingerollte Jalousie
        for (int j = 0; j < rows; j++) {
            u32 c = j == rows - 1 ? 0xFFA8B4E0 : j % 3 == 0 ? Mix(0xFF323860, o.day.light, 0.75 * sun) : j % 3 == 1 ? 0xFF7C88BC : 0xFF5F6A9C;
            f.rect(x, y + j, e.w, 1, Dim(c, s.dark * (j % 3 ? 1 : 1 - sun)));
        }
        for (int i = 6; rows && i < e.w; i += max(12, e.w - 13)) f.rect(x + i, y, 1, rows, Dim(0xFF3C4470, s.dark));
        // Lichtstreifen auf Wand und Boden, nachts schwach von der Stadt
        double power = open * (sqrt(sun) * 66 + (1 - sun) * s.dark * 46);
        u32 c = sun > 0.05 ? o.day.light : Mix(0xFF8FB8FF, r.neon, 0.45);
        for (int k = e.y + e.h + 2; power > 1 && k < 44; k++)
            for (int i = 0; i < e.w; i++)
                if (i % 22 != 21) f.add(x + i + (k - e.y - e.h) / 2, w.top + k, c, (int)(power * (k < 24 ? 0.45 : 1.0 - (k - 24) * 0.02)));
    }
}
static void DrawFx(Fb& f, World& w, int ri, const Opts& o, int x0) {
    const RoomDef& r = kRooms[(size_t)ri];
    RoomState& s = w.st[ri];
    int frame = w.frame;
    bool alarm = s.v["ALARM"];
    u32 seed = Hash(r.key);
    auto power = [&](const string& src) -> double {
        if (src.empty()) return 1 - s.dark;
        if (src == "*") return 1;
        if (src == "SCREEN") return s.curtain;
        if (src == "PARTY") return Party(w, ri);
        if (src == "CHAIR") return UserOf(w, ri, src) != nullptr;
        if (src == "WC") return Busy(w, ri, 0);
        if (src == "WHITEBOARD" || src == "GROWRACK" || src == "LANTERN" || src == "KOI") return !s.v[src];
        if (src.rfind("PC", 0) == 0) return Busy(w, ri, src[2] - '0') != (s.v[src] != 0);
        return UserOf(w, ri, src) || Fresh(w, ri, src, 6000) ? 1 : 0.2;
    };
    for (auto& e : r.fx) {
        int x = x0 + e.x, y = w.top + e.y;
        if (e.kind == FxKind::Glow) {
            double p = e.pulse ? 0.75 + 0.25 * sin(frame / 7.0 + seed % 7) : 1;
            p *= power(e.src);
            if (alarm) p = 2.2 + 1.2 * sin(frame / 1.6);
            if (p > 0.01) f.glow(x, y, e.w, e.h, alarm ? 0xFFFF2A3C : e.col, (int)min(255.0, e.power * p * o.glow / 100 * (1 - 0.45 * w.sun)));
        } else if (e.kind == FxKind::Leds) {
            for (int j = 0; j < e.h; j += 4)
                for (int i = 0; i < e.w; i += 2) {
                    u32 q = (u32)(e.x * 31 + j * 7 + i) * 2654435761u >> 12, on = (((u32)frame / (alarm ? 1 : 3 + q % 9) + q) * 2654435761u) >> 30;
                    u32 c = alarm || q % 13 == 0 ? 0xFFFF5468 : q % 5 == 0 ? 0xFFFFD23F : q % 3 ? 0xFF22E6FF : 0xFF53FF9A;
                    f.put(x + i, y + j - 2, on ? c : Shade(c, 0.25));
                }
        } else if (e.kind == FxKind::Clock) Digits(f, x, y);
    }
    if (alarm) f.glow(x0 + r.w / 2.0, w.top + 20, r.w * 0.75, 44, 0xFFFF2A3C, (int)(120 + 70 * sin(frame / 1.6)));  // der ganze Raum pulsiert rot
    if (RoomIndex(L"roof") == ri && w.sun < 0.5)  // Regen auf dem Dach
        for (int i = 0; i < 26; i++) {
            int X = x0 + (i * 53 + 17) % r.w, Y = (int)((i * 29 + (u32)frame * 3) % (u32)f.h);
            f.add(X, Y, 0xFF8FB8FF, 90);
            f.add(X, Y + 1, 0xFF8FB8FF, 60);
        }
    if (RoomIndex(L"club") == ri && Party(w, ri)) {  // langsam schwenkende Laser und Lichtpunkte, kein Stroboskop
        static const u32 col[] = {0xFFFF3FA4, 0xFF22E6FF, 0xFF53FF9A, 0xFFA46BFF, 0xFFFFD23F};
        int bx = x0 + 104, by = w.top + 9;
        for (int i = 0; i < 5; i++) {
            double a = 0.5 + i * 0.53 + 0.35 * sin(frame / 14.0 + i * 1.7);
            for (int k = 8; k < 110; k++) {
                int X = bx + (int)lround(cos(a) * k), Y = by + (int)lround(sin(a) * k);
                if (Y > w.top + 43) break;
                f.add(X, Y, col[i], 120);
                f.add(X + 1, Y, col[i], 50);
            }
        }
        for (int i = 0; i < 16; i++) f.glow(x0 + (i * 41 + frame) % r.w, w.top + 4 + (i * 17) % 22, 2.5, 2, col[i % 5], 150);
    }
    if (Fresh(w, ri, "WATERTANK", 4000) && RoomIndex(L"plants") == ri)  // Beregnung
        for (int i = 0; i < 34; i++) {
            int X = x0 + 3 + (i * 37 + 11) % 108, Y = w.top + (i * 13 + frame * 3) % 40;
            f.put(X, Y, 0xB08CE8FF);
            f.put(X, Y + 1, 0x7022B6FF);
        }
}
static void DrawPerson(Fb& f, World& w, const Person& p, int idx, int x0) {
    const Cell& c = g_cells["CHAR" + std::to_string(idx)];
    int H = f.h, frame = w.frame;
    auto show = [&](int col, int row, int x, int y, u32 visor, bool flip = false) {
        Blit(f, c, col * 16, row * 32, 16, 32, x, y, flip, {visor});
        if (p.emote && w.now - p.emoteMs < 2200) Bubble(f, min(f.w - 12, x + 9), y - 3, p.emote);
    };
    if (p.walking) {
        static const int walk[] = {0, 1, 2, 1};
        show(walk[(frame / (p.hurry ? 1 : 2) + idx) % 4], 2, (int)lround(p.x), H - 33, p.visor, p.left);
        return;
    }
    const SpotDef& s = SpotOf(p);
    int x = x0 + s.x;
    switch (s.pose) {
        case Pose::Desk: show(3 + (frame / 3 + idx) % 2, 1, x, H - 26, p.visor); break;
        case Pose::Watch: show(1, 1, x, H - 26, p.visor); break;
        case Pose::Bench: show(3 + frame / 5 % 2, 0, x, H - 41, p.visor); break;
        case Pose::Sofa: show(3, 0, x, H - 38, p.visor); break;
        case Pose::Stand: show(1, 0, x, H - 33, (frame / 40 + idx) % 5 ? p.visor : Mix(p.visor, 0xFFFFFFFF, 0.5)); break;
        case Pose::Back: show(1, 1, x, H - 35, p.visor); break;
        case Pose::Read: show(5 + frame / 12 % 2, 2, x, H - 35, p.visor, s.flip); break;
        case Pose::Aim: {  // schießt auf das Ziel
            show(3, 2, x, H - 33, 0xFFFF5468);
            int y = H - 15;
            f.rect(x + 11, y, 7, 2, 0xFF0D0A1A);
            f.rect(x + 12, y, 5, 1, 0xFF8A96C8);
            if (Fresh(w, p.room, "TARGET", 170)) {
                for (int i = x + 18; i < x + 55; i++) { f.put(i, y, 0xFFFFFFFF); f.put(i, y + 1, 0xFFFF3FA4); }
                f.glow(x + 19, y, 9, 9, 0xFFFF3FA4, 220);
            }
            break;
        }
        case Pose::Sleep: {
            BlitLying(f, c, x, H - 23, 0xFF3E4C78);
            int z = frame / 7 % 8;
            if (p.emote && w.now - p.emoteMs < 1500) Bubble(f, x + 6, H - 34, p.emote);
            else if (z < 6) Pattern(f, x + 4 + z / 2, H - 25 - z, 0xFFBFD4FF, {"###", " # ", "###"});
            break;
        }
        case Pose::Dance: {
            int b = frame / 4 + idx * 3, k = b % 8, hop = b % 2 ? 2 : 0;
            if (k == 2) show(1, 2, x, H - 33 - hop, p.visor);
            else if (k == 4) show(1, 1, x, H - 33 - hop, p.visor);
            else if (k == 6) show(1, 2, x, H - 33 - hop, p.visor, true);
            else show(k % 4 == 1 ? 0 : 2, 0, x + (k % 4 == 3) - (k % 4 == 1), H - 33 - hop, p.visor);
            break;
        }
        case Pose::Ride: {
            ull t = w.now - w.rideMs;
            if (Riding(w) && (t < 1900 || t + 1400 > w.rideLen)) show(3, 2, x, H - 40 - BikeLift(w), p.visor);
            break;
        }
        case Pose::Hidden: break;
    }
}

static int RenderWorld(World& w, int H, const Opts& o, ull now, double dt) {  // liefert die Breite in Kunstpixeln
    w.hits.clear();
    w.at.clear();
    w.shown = o.rooms;
    int total = 0;
    for (int r : o.rooms) {
        w.at[r] = total;
        total += kRooms[(size_t)r].w + o.gap;
    }
    total = max(0, total - o.gap);
    if (w.at.count(RoomIndex(L"security"))) {
        w.prevW = w.fb.w; w.prevH = w.fb.h;
        w.prev.swap(w.fb.p);
    }
    w.fb.init(total, H);
    if (!total) return 0;
    w.acc += dt;
    if (w.acc >= 1 / 14.0 || !w.frame) { w.frame++; w.acc = 0; }
    w.now = now;
    w.top = H - 44;  // Räume sind am Boden ausgerichtet
    w.sun = o.day.sun;
    w.pet = o.pet;
    MovePeople(w, o.residents, dt);
    Live(w, o, dt);

    Fb& f = w.fb;
    int frame = w.frame;
    for (int ri : o.rooms) {
        const RoomDef& r = kRooms[(size_t)ri];
        int x = w.at[ri];
        f.clip(x, x + r.w);
        std::fill(f.dk.begin() + x, f.dk.begin() + x + r.w, (float)w.st[ri].dark);
        const Cell& bg = g_cells[r.bg];
        for (int y = 0; y < H; y++) Blit(f, bg, 0, max(0, y - w.top + kUp), r.w, 1, x, y);  // oberhalb wiederholt sich die erste Zeile
        DrawWindows(f, w, ri, o, x);
        DrawItems(f, w, ri, x, 0);
        DrawFx(f, w, ri, o, x);
        for (size_t i = 0; i < w.people.size(); i++)
            if (w.people[i].room == ri && !w.people[i].walking) DrawPerson(f, w, w.people[i], (int)i, x);
        DrawItems(f, w, ri, x, 1);
        for (auto& b : w.bits) {
            if (b.room != ri) continue;
            int X = x + (int)lround(b.x), Y = w.top + (int)lround(b.y);
            if (b.size == 3) Pattern(f, X - 2, Y, b.col, {"# #", "###", " # "});
            else f.rect(X, Y, b.size, b.size, b.size == 2 ? Alpha(b.col, (int)min<ull>(220, (b.until - now) / 4)) : b.col);
        }
        bool windows = std::any_of(r.fx.begin(), r.fx.end(), [](const Effect& e) { return e.kind == FxKind::Sky; });
        if (double a = windows && (o.sky || !HasBlinds(r)) ? 0.28 * w.sun * (1 - w.st[ri].blind) : 0; a > 0.01)  // Tageslicht hellt den ganzen Raum auf, Schwarz bleibt schwarz
            for (int y = 0; y < H; y++)
                for (int i = x; i < x + r.w; i++) {
                    u32& c = f.p[(size_t)(y * f.w + i)];
                    c = Shade(c, 1 + a);
                }
        w.hits.push_back({x, x + r.w, ri});
    }
    f.clip(0, f.w);
    for (size_t i = 0; i < w.people.size(); i++)
        if (w.people[i].walking) DrawPerson(f, w, w.people[i], (int)i, 0);
    for (int i = 0; i < (int)std::size(kPets); i++) {
        if (o.pet != L"all" && o.pet != kPets[i].first) continue;
        Pet& p = w.pets[i];
        if (!p.placed) { p.x = p.target = 20 + i * total / 6; p.placed = true; }
        const Cell& c = C(kPets[i].second);
        bool moves = PetStep(p, 2, total - 34, now, dt);
        int hover = i == 2 ? 2 + frame / 6 % 2 : 0;
        if (now - p.loveMs < 600) hover += (int)(4 * sin((double)(now - p.loveMs) / 600 * 3.14));
        if (moves) Blit(f, c, frame / 2 % 3 * 32, 64, 32, 32, (int)p.x, H - 32 - hover, p.left);
        else Blit(f, c, 48 + frame / 8 % 3 * 16, 0, 16, 32, (int)p.x + 8, H - 32 - hover);
    }
    for (auto& h : w.hits) {
        const RoomDef& r = kRooms[(size_t)h.room];
        if (o.border) Frame1(f, h.x0, 0, r.w, H, o.borderCol);
        if (!o.labels) continue;
        PCWSTR n = T(r.de, r.en);
        int tw = min(r.w - 8, MaskText(n).w);
        f.rect(h.x0 + 2, 2, tw + 4, 11, 0xFF0D0A1A);
        f.rect(h.x0 + 2, 12, tw + 4, 1, r.neon);
        Text(f, h.x0 + 4, 1, n, Mix(r.neon, 0xFFFFFFFF, 0.4), r.w - 8);
    }
    return total;
}

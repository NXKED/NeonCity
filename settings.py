"""Einzige Quelle der Einstellungen: (Schlüssel, Standard, deutsch, englisch)."""
import rooms
KEYS = [r["key"] for r in rooms.ROOMS]
ANCHORS = "both | after_left | left_edge | before_start | after_apps | before_tray"
PETS = "none | cat | dog | drone | wheel | spider | all"
SETTINGS = [
    ("language", "auto", "Sprache [auto | de | en]", "Language [auto | de | en]"),
    ("rooms", ",".join(KEYS), f"Gezeigte Räume in dieser Reihenfolge [{', '.join(KEYS)}]", f"Rooms to show, in this order [{', '.join(KEYS)}]"),
    ("roomGap", 2, "Lücke zwischen Räumen (Kunstpixel)", "Gap between rooms (art pixels)"),
    ("labels", False, "Raumnamen anzeigen", "Show room names"),
    ("residents", 6, "Bewohner (0-12)", "Residents (0-12)"),
    ("pet", "cat", f"Haustier [{PETS}]", f"Pet [{PETS}]"),
    ("anchor", "after_apps", f"Position [{ANCHORS}]", f"Position [{ANCHORS}]"),
    ("offsetX", 0, "Versatz waagerecht (px), auch mit Strg + Ziehen", "Horizontal offset (px), Ctrl + drag works too"),
    ("offsetY", 0, "Versatz senkrecht (px)", "Vertical offset (px)"),
    ("monitor", 1, "Monitor (1 = Hauptmonitor)", "Monitor (1 = main monitor)"),
    ("margin", 2, "Abstand oben und unten (px)", "Margin top and bottom (px)"),
    ("spacing", 8, "Abstand zu den Nachbarn (px)", "Distance to neighbours (px)"),
    ("maxWidth", 0, "Maximale Breite (px, 0 = freier Platz)", "Maximum width (px, 0 = free space)"),
    ("pixelScale", 0, "Pixelgröße (0 = automatisch)", "Pixel size (0 = automatic)"),
    ("skyline", True, "Fenster mit Skyline", "Skyline windows"),
    ("daytime", "auto", "Tageszeit in den Fenstern [night | auto | morning | day | evening], auto = Uhrzeit", "Time of day in the windows [night | auto | morning | day | evening], auto = clock"),
    ("sunrise", 7, "Sonnenaufgang (Stunde, für auto)", "Sunrise (hour, for auto)"),
    ("sunset", 19, "Sonnenuntergang (Stunde, für auto)", "Sunset (hour, for auto)"),
    ("blinds", "", "Räume mit geschlossener Jalousie, mit Komma getrennt", "Rooms with closed blinds, separated by commas"),
    ("lightning", True, "Ab und zu Wetterleuchten in der Nacht", "Occasional lightning at night"),
    ("emptyDark", False, "Licht aus in leeren Räumen", "Lights off in empty rooms"),
    ("glow", 100, "Stärke des Neonlichts (%, 0-200)", "Neon light strength (%, 0-200)"),
    ("corner", 4, "Eckenradius (px)", "Corner radius (px)"),
    ("border", True, "Rahmen um Räume", "Border around rooms"),
    ("borderColor", "0D0A1A", "Rahmenfarbe (Hex)", "Border color (hex)"),
    ("hideFullscreen", True, "Bei Vollbild ausblenden", "Hide in fullscreen"),
    ("popOpen", False, "Großes Fenster beim Start öffnen", "Open the big window at start"),
    ("popRect", "", "Intern: Lage des großen Fensters (x,y,Breite,Höhe,maximiert)", "Internal: big window placement (x,y,width,height,maximized)"),
    ("popTop", False, "Großes Fenster immer im Vordergrund", "Big window always on top"),
    ("popHideBar", False, "Taskleisten-Ansicht ausblenden, solange das große Fenster offen ist", "Hide the taskbar view while the big window is open"),
    ("knownRooms", ",".join(KEYS), "Intern: Räume, die diese Datei schon kennt", "Internal: rooms this file already knows"),
    ("fps", 12, "Bilder pro Sekunde (2-30)", "Frames per second (2-30)"),
]


def cpp():
    q = lambda s: 'L"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'
    rows = []
    for key, default, de, en in SETTINGS:
        is_int = isinstance(default, int)
        rows.append(f"    {{{q(key)}, {str(is_int).lower()}, {int(default) if is_int else 0}, {q('' if is_int else default)}, {q(de)}, {q(en)}}},")
    return "\n".join(rows)

<h1 align="center">Neon Base</h1>

<p align="center">
  <b>A tiny cyberpunk base that lives in your Windows 11 taskbar.</b>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/Windows-11-22E6FF" alt="Windows 11">
  <img src="https://img.shields.io/badge/rooms-16-FF3FA4" alt="16 rooms">
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-53FF9A" alt="MIT license"></a>
</p>

<p align="center">
  <a href="#getting-started">Getting started</a> • <a href="#rooms">Rooms</a> • <a href="#controls">Controls</a> • <a href="#settings">Settings</a> • <a href="#troubleshooting">Troubleshooting</a>
</p>

<p align="center">
  <img src="docs/popout.gif" alt="The pop-out window with all 16 rooms: residents work, cook, dance and fix a hover bike">
</p>

Sixteen pixel-art rooms, up to twelve residents and a few pets. They work, cook, sleep, watch films and go dancing on their own, and almost everything reacts when you click it. Keep the base in the free space of your taskbar, or pop it out into a window of any size.

Neon Base is all about the visuals for now. Game mechanics are planned.

I have a version that works with Claude Code to visualize the agents [HERE](https://github.com/NXKED/NeonOffice)

And to visualize the Claude Usage / Limits [HERE](https://github.com/NXKED/NeonLimit)

## Features

- **16 rooms:** show all of them or only your favorites, in any order
- **Pop-out window:** resize it freely, and the rooms rearrange themselves to fill it
- **Interactive:** switch lights, close blinds, start films, trigger alarms and more
- **Alive:** up to 12 residents walk between the rooms and use them
- **Day and night:** the windows follow your clock, from sunrise to city lights
- **Pets:** a cat, a dog or one of three mini bots
- **Light:** a single EXE, no installer, no admin rights, English and German

<p align="center">
  <img src="docs/cast.gif" alt="All twelve residents and the five pets">
</p>

## In the taskbar

<img src="docs/taskbar.gif" alt="Three rooms as they appear in the taskbar">

The base uses the free space next to your icons. All 16 rooms are about 2,240 pixels wide on a standard taskbar at 100% scaling. On a wide monitor, choose **Position → On both sides of the icons** to spread them over the left and right side. If they don't all fit, scroll with the mouse wheel or hide some rooms.

## Pop-out window

Right-click the base and choose **Pop-out window**. It shows the same base as the taskbar at the same moment, only bigger.

- **Any shape:** wide, square or tall, the rooms are arranged in rows to fit.
- **One room:** double-click an empty bit of wall to show only that room. Double-click again or press `Esc` to go back.
- **Remembers its place:** size and position are saved, and the window reopens if it was open when you quit.

Under **Show** you can keep the window always on top or hide the taskbar view while it is open.

## It reacts

<p align="center">
  <img src="docs/interactions.gif" alt="A light is switched off, the WC sign lights up, a film starts, a hover bike leaves the garage and an alarm goes off">
</p>

- **Lights:** click a lamp or an empty bit of wall. The light comes back on when someone walks in, unless somebody is asleep there.
- **Blinds:** click a window to open or close them.
- **Sleep:** the lights go out when a resident goes to bed. Switch them on and you wake them up.
- **Residents and pets:** click them for a reaction.

## Rooms

| Room              | Happens by itself                                                 | Try clicking                           |
| ----------------- | ----------------------------------------------------------------- | -------------------------------------- |
| **PC room**       | Screens switch on when someone sits down                          | Hologram, screens                      |
| **Break room**    | Residents chat on the sofas, the wall clock shows the real time   | Drinks machine, neon sign              |
| **Bedroom**       | Lights out when someone sleeps                                    | Wardrobe, plush toy                    |
| **Toilet**        | The WC sign lights up when occupied                               | Stall door, sink                       |
| **Gaming room**   | The big screen waits for a player                                 | Screen, arcade machines                |
| **Cinema**        | Curtain opens, lights dim, the film starts                        | Screen, popcorn                        |
| **Ramen kitchen** | The cook works the wok, guests get a bowl                         | Fridge, lanterns, bar                  |
| **Plant room**    | Sprinklers water the plants                                       | Glowing tree, grow lights              |
| **Chemistry lab** | Experiments puff colored smoke                                    | Flasks, creature in the tank           |
| **Cyber clinic**  | Patients leave with a new visor color                             | Chair                                  |
| **Armory**        | Target practice with a laser                                      | Rifles, blade, target                  |
| **Data center**   | Servers blink, the fan spins                                      | Globe, for an alarm someone has to fix |
| **Security room** | Monitors show your other rooms live                               | Monitors, to switch cameras            |
| **Club**          | Lights dim and lasers sweep when there is a party                 | Disco ball, speakers                   |
| **Garage**        | Someone takes the hover bike past the windows of your other rooms | Hover bike                             |
| **Roof**          | A drone delivers packages, and it rains at night                  | Landing pad, antenna                   |

## Day and night

<img src="docs/time-of-day.png" alt="Break room, ramen kitchen and roof at night, in the morning, by day and in the evening">

The windows follow your clock. Under **Time of day** you can also choose always night, morning, day or evening.

## Requirements

- Windows 11, 64-bit

## Getting started

1. Download `NeonBase.exe` from the **Releases** section of this repository.
2. Put it in a permanent folder you can write to, for example `C:\Tools\NeonBase`. Settings are stored next to it.
3. Start it. The base appears to the right of your app icons.
4. Right-click it to choose rooms, position, residents and a pet.

The EXE is not signed, so Windows may show a warning on first start. You can also [build it yourself](#build-from-source).

To start it with Windows, press `Win + R`, enter `shell:startup` and put a shortcut to the EXE there.

**To update**, quit Neon Base, replace the EXE and start it again. Your settings stay, and new rooms are added at the end.

**To remove it**, quit it and delete the EXE and `NeonBase.ini`.

## Controls

| Action      | Result                                                       |
| ----------- | ------------------------------------------------------------ |
| Left click  | Use what is under the pointer                                |
| Right click | Menu                                                         |
| Ctrl + drag | Move the base along the taskbar, except in **On both sides** |
| Mouse wheel | Scroll when not all rooms fit                                |

In the pop-out window:

| Action               | Result                                        |
| -------------------- | --------------------------------------------- |
| Double-click a wall  | Show only this room, or all rooms again       |
| Mouse wheel, `←` `→` | Previous or next room in the single-room view |
| `Esc`                | Back to all rooms                             |

| Setting             | Values                                                                                                                                                                                    |
| ------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `rooms`             | Rooms to show, in this order: `pc`, `lounge`, `bedroom`, `toilet`, `gaming`, `cinema`, `kitchen`, `plants`, `lab`, `clinic`, `armory`, `datacenter`, `security`, `club`, `garage`, `roof` |
| `anchor`            | `both`, `after_left`, `left_edge`, `before_start`, `after_apps`, `before_tray`                                                                                                            |
| `residents`         | `0` to `12`                                                                                                                                                                               |
| `pet`               | `none`, `cat`, `dog`, `drone`, `wheel`, `spider`, `all`                                                                                                                                   |
| `daytime`           | `auto`, `night`, `morning`, `day`, `evening`                                                                                                                                              |
| `sunrise`, `sunset` | Hours for `auto`, default `7` and `19`                                                                                                                                                    |
| `lightning`         | `1` or `0`: occasional lightning at night                                                                                                                                                 |
| `emptyDark`         | `1` turns the lights off in empty rooms                                                                                                                                                   |
| `labels`            | `1` shows room names                                                                                                                                                                      |
| `glow`              | Strength of the neon light in percent, `0` to `200`                                                                                                                                       |
| `pixelScale`        | Pixel size in the taskbar, `0` = automatic                                                                                                                                                |
| `fps`               | Frames per second, `2` to `30`, default `12`                                                                                                                                              |
| `language`          | `auto`, `de`, `en`                                                                                                                                                                        |

## How it works

- **Taskbar:** the base is a separate window above the taskbar. It does not modify Explorer, and it uses free space instead of pushing icons aside.
- **One world:** the taskbar and the pop-out window draw the same rooms and residents, so they always match.
- **Artwork:** every sprite is drawn by Python code when the program is built. There are no image files to install.

## Privacy

- Neon Base does not connect to the internet and collects nothing.
- It only writes its own settings file, `NeonBase.ini`.
- To find free space, it reads the position of the buttons in your taskbar.

## Build from source

You only need this if you want to change the program. You need [Python 3](https://www.python.org) and [llvm-mingw](https://github.com/mstorsjo/llvm-mingw), a free C++ compiler:

```powershell
winget install MartinStorsjo.LLVM-MinGW.UCRT
```

Open a new terminal in the project folder, then run:

```powershell
pip install pillow
python build.py
```

The result is `dist\NeonBase.exe`.

| Path                  | Content                                                           |
| --------------------- | ----------------------------------------------------------------- |
| `src/`                | C++ source, comments in German                                    |
| `rooms.py`            | The rooms: furniture, animations, lights and places for residents |
| `art.py`              | Residents, pets and shared furniture                              |
| `settings.py`         | All settings                                                      |
| `docs/make_images.py` | Renders the images on this page, except the cast                  |

## Troubleshooting

- **The base does not appear:** there may be no free space. Choose another **Position** in the menu or show fewer rooms. It also hides while an app is in fullscreen.
- **Some rooms are missing:** scroll with the mouse wheel, or choose **Position → On both sides of the icons**.
- **It is in the wrong place:** choose **Position → Reset offset**.
- **The new version does not start:** quit the old one first. Only one can run at a time.
- **It uses too much power:** lower `fps`, or close the pop-out window when you don't need it.

## License

[MIT](LICENSE) © 2026 NXKED

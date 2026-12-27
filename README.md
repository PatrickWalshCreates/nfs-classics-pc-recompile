# Need for Speed Classics PC

Five classic *Need for Speed* PC games (1996-2000), rebuilt to run natively on **Apple Silicon Macs** and **modern Windows
PCs** (64-bit Windows 10 and 11).

The original games were made for Windows 95 and 98, and today's computers struggle with them or won't run them at all. Here
each game is translated from your own disc into a new program for your computer: no emulator, no virtual machine, no old
Windows. Bring your own disc; nothing of the games is included.

| Your computer | State |
|---|---|
| **Apple Silicon Mac** (M1 or newer), macOS 15 or newer | All five games are playable |
| **Modern Windows PC**, 64-bit Windows 10 or 11 | All five games built and raced on a real PC (2026-12-26) |
| Intel Macs, 32-bit Windows, Windows 95 to 8.1 | Not supported |

**Latest version: 0.2.2** (December 27, 2026)

**Download: [for Mac](https://github.com/PatrickWalshCreates/nfs-classics-pc-recompile/releases/latest/download/Need-for-Speed-Classics-Mac.dmg) · [for Windows](https://github.com/PatrickWalshCreates/nfs-classics-pc-recompile/releases/latest/download/Need-for-Speed-Classics-Windows-Setup.exe)**
([all versions and what's new](https://github.com/PatrickWalshCreates/nfs-classics-pc-recompile/releases), [how to install](#install-and-play), [the website](https://patrickwalshcreates.github.io/nfs-classics-pc-recompile/))

![Need for Speed III, chase view](docs/screenshots/nfs3-race-2.webp)

> **This is a fork of [sanyokkua/nfs-classics-pc-recompile](https://github.com/sanyokkua/nfs-classics-pc-recompile).** The
> recompiler, the runtime and all five Mac ports are that project's work. This fork's goal is to polish the games one by
> one, bring them to modern Windows, and make installing them easy.

## What this fork adds

Version 0.2.2 (2026-12-27; 0.2.1 was the first release of this fork, [changelog](CHANGELOG.md)).

| | State (2026-12-27) |
|---|---|
| **NFS III mouse:** one pointer, exactly where your mouse is, that stays put when a click opens a new screen | Done |
| **NFS III widescreen:** the 3-2-1 countdown, big messages and the light bar under the mirror are centred | Done |
| **Disc images:** `.mdf` images can be read directly | Done |
| **Lighter installs:** translating NFS III takes about 650 MB of memory; before, it ran out on an 8 GB machine | Done |
| **Modern Windows (10 and 11):** all five games run as native 64-bit programs ([how it is built](windows/README.md)) | Done; raced on one real PC so far |
| **One pointer** in the other four games' menus too | Done |
| **Porsche Unleashed** with Verok's patch 1.06 | Done |
| **Cheats page** in every game's settings menu (F1): all cars, all tracks, career money, the games' own fun codes | Done |
| **New launcher, Mac and Windows:** one window for all five games; drop in a disc image (and the patch, for High Stakes and Porsche Unleashed) and it builds the game | Done |
| **NFS SE:** no more freeze at the finish line, nor at random in a race | Done; every track raced without a freeze |
| **High Stakes:** chase cameras that don't shake with the car's body (the 1999 camera is still in the menu) | Done, new in 0.2.2 |
| **NFS II SE:** no more choppy races on Windows PCs with NVIDIA graphics | Done, new in 0.2.2; seen and checked on one PC |
| **NFS SE on Windows:** no more black window at some starts with NVIDIA graphics | Done, new in 0.2.2; checked on one PC |
| **NFS III:** smooth 60/120 fps, an unstretched widescreen cockpit, the HUD at the screen's edges | Planned |

## What it is

The game's own program, translated from its 1990s Windows code into C and compiled for your computer, a Mac or a modern
Windows PC. It is not an emulator: there is no virtual PC, the game runs as a normal app, with the disc's own tracks, cars, voices, music and movies. A runtime
stands in for the old Windows and the old PC (DirectDraw, DirectSound, 3Dfx Glide, joystick), with a settings menu over the game. On
top of that it adds what makes the games play well on a Mac: a sharper picture (1-4x the original resolution), 16:9 and
16:10 races without black bars, effects (bloom, sharpening, FXAA and more), a controller from the first run, and an
experimental 60 and 120 fps mode.

| Game | Edition this port needs | App |
|---|---|---|
| **The Need for Speed: Special Edition** | PC CD-ROM, 1996: the Windows build `NFS_WIN.EXE` | The Need for Speed SE (PC) |
| **Need for Speed II: Special Edition** | PC CD-ROM, 1997: the 3Dfx build `NFS2SEA.EXE`, or another known build of `nfs2sea.exe` | Need for Speed II SE (PC) |
| **Need for Speed III: Hot Pursuit** | PC CD-ROM, 1998: `NFS3.EXE` (3Dfx Voodoo 2 renderer), or an installed game with VEG's Modern Patch (`nfs3.exe`) | Need for Speed III Hot Pursuit (PC) |
| **Need for Speed: High Stakes** | PC CD-ROM, 1999 (USA), installed and updated with VEG's Modern Patch (`nfs4.exe`) | Need for Speed: High Stakes (PC) |
| **Need for Speed: Porsche Unleashed** | PC CD-ROM, 2000 (USA), installed and updated to 3.5 with a `Porsche.exe` without copy protection | Need for Speed Porsche Unleashed (PC) |

One installer builds any of them; the copy you choose says which.

Built on:
- [Capstone](https://github.com/capstone-engine/capstone) by Nguyen Anh Quynh: the x86 decoder of the lifter;
- [SDL3](https://github.com/libsdl-org/SDL) and [MoltenVK](https://github.com/KhronosGroup/MoltenVK): window, input, sound, Vulkan on Metal;
- [Dear ImGui](https://github.com/ocornut/imgui) by Omar Cornut and the design of [SpeedBreaker](https://github.com/SpeedBreakerProject): the settings menu;
- [NFSU2Deadware](https://github.com/LeoDeadware/NFSU2Deadware) by LeoDeadware: the installer model.

The PlayStation versions of these games are in a separate project:
[nfs-classics-ps1-recompile](https://github.com/sanyokkua/nfs-classics-ps1-recompile). This repository is made with the
[porting kit](https://github.com/sanyokkua/porting-kit).

## Status

This section describes the original project's Mac version, which this fork builds on.

**Version 0.1.2** (2026-12-10, Porsche Unleashed fixes: race start, sound, intro movies, gamepad; 0.1.0 was the first public release; [Releases](https://github.com/sanyokkua/nfs-classics-pc-recompile/releases)).
Tested on an M1 Pro with a controller and the keyboard. All five games are playable at the **Original** frame rate.

| Game | Status |
|---|---|
| The Need for Speed SE | Playable. The freezes in a race are fixed in 0.2.1. In the cockpit at 16:9 and 16:10 the dash strip right of the map is stretched (streaky) |
| Need for Speed II SE | Fine |
| Need for Speed III Hot Pursuit | Fine |
| Need for Speed: High Stakes | Fine |
| Need for Speed Porsche Unleashed | Playable (play-tested 2026-12-10). A few of the game's steps a second are not shown (measured), see Known issues |

- **60 and 120 fps are experimental in every game.** Pacing can be uneven and pictures can be dropped. **Original** is the
  tested mode and the default in every game. The in-game labels say "(experimental)".
- Not checked: whole championships, every track and car, network and split-screen play.
- It is an experiment, worked on when time allows; it is **not actively supported**.
- The Mac version needs Apple Silicon and **macOS 15 or newer**. Only the PC editions in the table above work (not the PlayStation discs).

How it was made, step by step: [NFS SE](docs/PORTING-nfs1.md), [NFS II SE](docs/PORTING-nfs2.md), [NFS III](docs/PORTING-nfs3.md), [NFS High Stakes](docs/PORTING-nfs4.md), [NFS Porsche Unleashed](docs/PORTING-nfs5.md). Changes per version: [CHANGELOG.md](CHANGELOG.md).

## Install and play

You need your own copy of each game (see "Supported copies" below) and about 1 GB of free disk space per game. Nothing of the
games is included: each one is built on your computer from your copy. High Stakes and Porsche Unleashed also need a free fan
patch, because copy protection locks the program on their discs; the launcher links to it.

**Mac** (Apple Silicon, macOS 15 or newer)

1. Download [Need-for-Speed-Classics-Mac.dmg](https://github.com/PatrickWalshCreates/nfs-classics-pc-recompile/releases/latest/download/Need-for-Speed-Classics-Mac.dmg), open it and drag **Need for Speed Classics** to Applications.
2. Open it. It isn't notarized by Apple, so the first time macOS refuses. Close that message (don't move it to the Trash), go to
   **System Settings > Privacy & Security**, scroll to the message about it, click **Open Anyway** and confirm.
3. If it asks for Apple's Command Line Tools, click Install. The games are compiled with them.

**Windows** (64-bit Windows 10 or 11)

1. Download [Need-for-Speed-Classics-Windows-Setup.exe](https://github.com/PatrickWalshCreates/nfs-classics-pc-recompile/releases/latest/download/Need-for-Speed-Classics-Windows-Setup.exe) and run it. It isn't signed, so Windows may warn
   about it: choose **More info**, then **Run anyway**. It needs no administrator rights.
2. Open **Need for Speed Classics** from the desktop or the Start menu.

**Then, on both:** drop your disc image on the window, or click **Add your disc** (for the two games that need a patch, add the
downloaded patch file as it is). It finds out which game it is and builds it, once; on an M1 Pro that takes 30 seconds to 2
minutes. Then click **Race**. The disc image isn't needed afterwards.

**Updating:** install the new version over the old one and open it. When a game was built by an earlier version, it shows an
Update button. Saves and settings stay.

### Supported copies

A disc image is an `.iso`, or the `.cue` of a data track (from this fork's 0.2.0 on, also an `.mdf`). A game folder is an installed or copied game with the executable
from the table in it (or in a folder inside it, such as `Game Files`). The installer identifies each executable by its
SHA-1; any other build is refused with a message that lists what it takes.

Copy-protected executables (the original High Stakes and Porsche Unleashed CD executables, `NFSHS.ICD` and
`PORSCHE.ICD`) can't be recompiled, and the installer refuses a copy that has only those. Unpacked copies, or copies
updated with a patch whose executable has no copy protection, should work.

| Game | Disc image | Game folder |
|---|---|---|
| NFS SE | the CD with `NFS_WIN.EXE` | `NFS_WIN.EXE`. A folder with only the DOS build (`NFS.EXE`, `NFS_DOS.EXE`), such as many unpacked copies, is not supported |
| NFS II SE | the CD with `NFS2SEA.EXE` | `NFS2SEA.EXE`, or another known build of `nfs2sea.exe` (no intro movie). A folder with only the software build `NFS2SEN.EXE` is not supported |
| NFS III | the CD with `NFS3.EXE` | `NFS3.EXE`, or VEG's Modern Patch (`nfs3.exe`; the patch's own resolution menu has no effect: use the Resolution row) |
| High Stakes | not supported (the CD's executable is copy-protected) | VEG's Modern Patch (`nfs4.exe`) |
| Porsche Unleashed | not as the game itself (the CD's executable is copy-protected); as the source of the movies, music and Chronicle pictures, yes (below) | 3.5: `Porsche.exe` without copy protection, or (from this fork's 0.2.0 on) the CD's files with Verok's patch 1.06: `nfs5.exe`, with the CD's `SETUP/THRASH/VOODOO2Z.DLL` as `Drivers/voodoo2z.dll` |

An installed Porsche Unleashed leaves its movies, music and Porsche Chronicle pictures on the CD: with only its folder the
installer says which are missing and asks for the disc image as well. Without it the game plays with no movies, no music
and empty Chronicle pictures.

### Controls

A controller works from the first run: left stick steers, **RT** gas, **LT** brake, **RB/LB** shift up/down, **Y**
camera, **X** look behind; in NFS II SE and NFS III **A** is the handbrake and a left stick press the horn; in NFS III
**Back** resets the car and a right stick press drops a spike strip (pursuit); in High Stakes **A** is the handbrake, a
left stick press the horn, a right stick press the lights and **Back** resets the car. In menus **A** is Enter, **B** and
**Start** are Esc, the d-pad moves. The keyboard and mouse work as in the original games, and each game's own Options
screen can change the controls. The settings menu's Controls page remaps the pad and the keys of the game you play, and has
Vibration and Reset Controls. In Porsche Unleashed the menus (and a race's pause menu) are worked with a pointer: the left
stick or d-pad moves it and **A** clicks. In races (RT gas, LT brake, A handbrake): with a pad connected, a player whose controls are on the
keyboard is switched to the pad once, as the game's Options > Controllers does with **default controller** > **Gamepad**
and **reset defaults**; the game saves it with the player. The port notes each switched player in its own file
(`pad_switched.txt` beside `settings.ini`); once the game has saved that player, it never switches the player again, so
controls set back to the keyboard in the game's Options stay. (Closed before the game saved it, the switch is done again
at the next start.)

### The settings menu

| | Controller | Keyboard and mouse |
|---|---|---|
| Open and close | **Back + Start** together | **F1** (on a MacBook **fn+F1**) or **Cmd+,** |
| Choose a setting | D-pad or left stick up/down | arrows up/down, or the mouse |
| Change it | D-pad or left stick left/right, **A** | arrows left/right, Return, or click the arrows |
| Change page | **LB / RB** | Q / E |
| Close | **B** | Esc |

While the menu is open the game gets no input. Under the list, the chosen setting says what it does and when it applies.
At the bottom: **Reset page**, **Close** and **Quit Game**.

Every row was proven in a race of that game: [NFS SE](docs/settings-audit.md), [NFS II SE](docs/settings-audit-nfs2.md),
[NFS III](docs/settings-audit-nfs3.md), [NFS High Stakes](docs/settings-audit-nfs4.md), [NFS Porsche Unleashed](docs/settings-audit-nfs5.md).

| Page | Setting | Choices | What it does |
|---|---|---|---|
| Display | Display | Window, Full Screen | Cmd+F or Alt+Enter also switch it for this run |
| Display | Aspect Ratio | Keep Shape, Stretch, Integer Scale | how the picture fills the window: at its own shape with bars, stretched to the window, or at a whole-number multiple of its size |
| Display | Scaling Filter | Nearest, Bilinear, Sharp Bilinear | how the picture is scaled to the window |
| Display | VSync, Show FPS | Off, On | wait for the display; the game's frame counter beside or under the picture |
| Display | Graphics Card | Automatic, or one of the PC's cards | Windows, on a PC with more than one: which one draws the game; next start. Automatic takes the dedicated one |
| Display | Skip Intro Movies | Off, On | the logo and intro movies at the start are not played; next start (NFS II SE: only with the CD's `NFS2SEA.EXE`) |
| Graphics | Resolution | 1-4 x 640 x 480 | the race drawn sharper (NFS SE: the 3D only, dashboard and texts stay 1x) |
| Graphics | Aspect | 4:3, 16:10, 16:9 | wide races show more at the sides (same height of view); 16:10 fills a MacBook screen. In High Stakes it is the game's own Wide Screen option, split screen included; in Porsche Unleashed it replaces the game's own wide screen (a letterbox), which then has no effect. NFS SE calls the rows Race resolution and Race aspect and has a third, Race drawing (GPU or CPU) |
| Graphics | Race frame rate | Original (the game's own rate), 60 fps (experimental), 120 fps (experimental) | pictures at the screen's rate, with the cars and the camera placed between the game's last two steps; the race itself is unchanged, and a camera cut shows the game's own picture. NFS SE and NFS II SE: between the game's ~33 steps a second (NFS SE 60 and 120 are 66.7 and 133.3 pictures a second, 2 or 4 per step). NFS III: between its 64 steps a second. High Stakes and Porsche Unleashed: between their 32 steps a second. Original is the tested mode; the pause menu works at every rate |
| Graphics | Chase camera | Steady (default), Original | High Stakes only: the chase and far chase cameras no longer shake with the car's body. Original: as in 1999. The race itself is unchanged |
| Graphics | Race resolution, Race aspect, Race drawing | as Resolution and Aspect; GPU, CPU | NFS SE only: the 3D picture of a race at 1-4 x 640 x 480, its aspect, and whether the GPU or the CPU draws it |
| Race | Automatic drives off | Original, On (default) | NFS SE only: with the automatic gearbox, pressing the gas puts the car in drive at the start and after a crash. Original: it waits in neutral until you shift up once, as in 1996 |
| Graphics | View distance | Original, Long | NFS SE only: Long draws the track and scenery 44 slices ahead instead of 28, at the game's far view (F3) |
| Graphics | Fast loading | Off, On (default On) | NFS III only: the menu music no longer fades out for about a second before a race or movie loads |
| Graphics | Anisotropic Filtering, Anti-Aliasing (MSAA), Cut-out Edges | Off-16x, Off-4x, Original or Smooth | NFS II SE, NFS III, High Stakes and Porsche Unleashed (the games drawn through Glide): sharper road and walls at a low angle, smoother polygon edges, smoother tree and fence outlines |
| Graphics | Post Anti-Aliasing (FXAA), Sharpening, Bloom, Vignette, Debanding, Lens Flare, Chromatic Aberration, Film Grain | Off, On (FXAA); Off, Low, Medium, High | effects over the finished picture |
| Graphics | Color Style, CRT Effect | Original, Vivid, Warm, Cool, Cinematic; Off, Scanlines, CRT | the picture's colours; scanlines, or scanlines with a shadow mask and darker corners |
| Graphics | Brightness, Contrast, Saturation, Gamma | -3 to +3, 0 is Original | the finished picture |
| Graphics | Remaster Preset, Original Look | Apply buttons | Remaster Preset sets Sharpening, Bloom and Debanding to Low and, in the Glide games, Anisotropic Filtering 8x, MSAA 4x and smooth cut-out edges (colours, vignette, grain and lens effects stay off); Original Look turns every picture effect off again (resolution and aspect stay) |
| Race | Rain, Car Detail, View Distance, Horizon, HUD, Rear-View Mirror, Music, Sound Effects, Game Brightness | the game's own values (F1-F10) | NFS II SE only: the game's race keys as rows; outside a race the choice waits for the next race |
| Audio | Master Volume, Mute | 0-100 %, Off or On | the game's sound |
| Controls | Pad rows, Key for ... rows | any pad control or key | remap the pad (the sticks, the triggers, the buttons the game uses) and the keys; the control it had goes to the one you took. Saved in `controls.ini` in the player folder |
| Controls | Vibration | Off, On | the pad's rumble when the game asks for force feedback |
| Controls | Reset Controls | Reset button | every pad control, the sticks and the keys back to the default layout |
| Controls | Full Screen, Settings | information | the keys that switch full screen and open this menu |
| Cheats | Unlock All Cars and Tracks, Unlock The Extra Modes | Unlock buttons | NFS SE: the Warrior, Lost Vegas, and the Rally and Mirror versions of the tracks |
| Cheats | Cars, tracks and tours | Unlock buttons | NFS II SE, NFS III and High Stakes: the games' own cheat codes, one row each; the fun ones (heavier traffic, odd gravity and so on) are rows of their own |
| Cheats | Add $5,000,000 | button | High Stakes: for the career you have open |
| Cheats | All Cars, All Tracks | Off, On | Porsche Unleashed: every car and track outside Evolution; your save is not changed |
| Cheats | Evolution Money | button | Porsche Unleashed: 50,000 more for the Evolution you have open |
| About | Saves, Logs | Open buttons | the game's `save/` folder and its log, in Finder (File Explorer on Windows) |

### Saving and quitting

Each game saves as on the PC (settings, records, championships), into its player folder's `save/` folder; the files
from your copy are never changed. Quit with the game's own Quit, **Quit Game** in the settings menu, Cmd+Q or by
closing the window.

### Your files

| Folder | What |
|---|---|
| `~/Library/Application Support/<game>/game/` | the game's files (the disc's, or your folder's) |
| `.../save/` | the game's saves and its own settings |
| `.../player/settings.ini` | the settings menu's choices |
| `.../logs/` | the game's logs |
| `~/Library/Application Support/Need for Speed Classics PC Installer/` | the installer's `logs/install.log` and work folder |

`<game>` is the app's name, which ends in "(PC)" (for example `Need for Speed Porsche Unleashed (PC)`), so the PS1
ports of the same games get their own apps and folders.

To remove a game, delete its app from Applications and its folder.

## Screenshots

| Game | Race | Race | Settings menu |
|---|---|---|---|
| NFS SE | ![NFS SE, cockpit view in the Lamborghini Diablo](docs/screenshots/nfs1-race.webp) | ![NFS SE, chase view at the start](docs/screenshots/nfs1-race-2.webp) | ![NFS SE, settings menu](docs/screenshots/nfs1-settings.webp) |
| NFS II SE | ![NFS II SE, a race](docs/screenshots/nfs2-race.webp) | ![NFS II SE, a race](docs/screenshots/nfs2-race-2.webp) | ![NFS II SE, settings menu](docs/screenshots/nfs2-settings.webp) |
| NFS III | ![NFS III, Corvette cockpit view](docs/screenshots/nfs3-race.webp) | ![NFS III, chase view](docs/screenshots/nfs3-race-2.webp) | ![NFS III, settings menu](docs/screenshots/nfs3-settings.webp) |
| High Stakes | ![High Stakes, a race](docs/screenshots/nfs4-race.webp) | ![High Stakes, a race](docs/screenshots/nfs4-race-2.webp) | ![High Stakes, settings menu](docs/screenshots/nfs4-settings.webp) |
| Porsche Unleashed | ![Porsche Unleashed, cockpit view](docs/screenshots/nfs5-race.webp) | ![Porsche Unleashed, chase view](docs/screenshots/nfs5-race-2.webp) | ![Porsche Unleashed, settings menu](docs/screenshots/nfs5-settings.webp) |

## Known issues

- **60 and 120 fps are experimental** in every game: pacing can be uneven and pictures can be dropped. Use Original for
  the tested experience.
- **NFS SE:** it hung once in a play-test (cause not found yet). After a camera switch (4x 16:10, desert track) orange
  streaks showed over the sky for about half a second in a play-test; not reproduced yet. In the cockpit at 16:9 and
  16:10 the strip right of the map is the dash's edge stretched (streaky). The intro (about 80 s in a window) cannot be skipped:
  Escape, Space and Return do nothing and the port has no skip-intro setting. 60 and 120 are 66.7 and 133.3 pictures a
  second by design; at 120 the FPS counter shows 133 while about 95 are shown. At Original it shows 34 a second with a
  few hitches over 50 ms (14 to 19 in 15 s). With Race drawing set to CPU, 3x and 4x drop frames (measured 2026-12-07).
- **Porsche Unleashed:** the race's motion is not fully even: the game moves the cars 64 times a second and draws about
  100 pictures a second, so on a 120 Hz screen a few steps a second are never shown. A short sound glitch can be heard
  while the game loads (its own sound thread pauses). After "continue" at the start there are about 3 s without a
  picture: the game's own speed test of the computer.  The game's own
  "create player" fails in a copy of an installed game folder that already holds players.
- **NFS III in 16:9 and 16:10:** the in-car cockpit is stretched to the screen's width (1.2x at 16:10, 1.33x at 16:9);
  the top panels, mirror and standings stay in the 4:3 middle. In 0.1.2 the 3-2-1 countdown and the start-light bar under
  the mirror sit to the left of the centre (fixed for 0.2.0). Track shapes changing a short way ahead (pop-in) come from the game's View Distance at Far: Options >
  Graphics > Advanced > View Distance Full keeps full detail. High Stakes also defaults to Far: View Distance Full there
  keeps full detail too.
- **NFS III menus in 0.1.2:** the Mac's pointer shows beside the game's own, at another place (fixed for 0.2.0).
- **Windowed pacing at 60 and 120 fps** (measured 2026-12-09 on an M1 Pro, 120 Hz screen, other work running on the Mac):
  the picture follows the game's clock, not the screen's refresh, so some pictures made are never shown. NFS III at 120
  makes about 120 a second and shows 82; at 60 it shows 58.5. NFS II SE at 120 shows 85 to 88. High Stakes "60" shows 75
  to 101 a second; at 120 it shows 99 to 108.
- **"Settings..." in the app menu is greyed out.** Cmd+, and F1 open the settings menu.
- **Install log:** it does not record which executable variant the installer found. In a bug report, say which copy you used.
- **Not supported:** the PlayStation versions (see the sibling project above), the NFS SE DOS build, the NFS II SE software
  build, NFS III's software and Direct3D renderers (and High Stakes'), network/modem/serial play.
- **Not checked one by one:** every track, car and mode (whole championships, the Hot Pursuit modes, split screen), every
  movie, external displays.
- In the settings menu, a long help text can run over the Reset page / Close / Quit Game buttons (the help box has a fixed height).

## How it works

These games are 32-bit x86 Windows programs (DirectDraw, DirectSound, 3Dfx Glide, DirectInput/WinMM joystick). A Mac
has neither the x86 CPU nor Windows. The port's own lifter (`recomp/`, with Capstone) translates the game's executable
once into C; clang compiles it for arm64. The runtime (`runtime/`) supplies what the program expects: x86 state and
memory (`x86/`), the Windows calls (`win32/`), 3Dfx Glide (`glide/`, drawn on the CPU or on the GPU), and the host
(`host/`: window, Vulkan picture with the effects, SDL3 input and sound). Each game's own fixes (resolution, 16:9, frame
blending, pad defaults) are in `games/<id>/`, explained in the porting logs.

## Architecture

### From your disc to the app (once, when you install)

```mermaid
flowchart LR
    ISO["your disc image<br/>or game folder (PC)"] -->|"import, check every file"| GAME["the disc's files<br/>Application Support"]
    GAME -->|"main executable"| RC["recompiler<br/>(in the kit, arm64)"]
    RC --> SRC["the game's code as C/C++"]
    SRC --> CLANG["clang<br/>(Command Line Tools)"]
    KIT["installer kit: the runtime as compiled objects,<br/>libraries"] --> CLANG
    GAME -->|"title image"| ICON["the app's icon"]
    CLANG --> APP["the game's .app"]
    ICON --> APP
```

### While you play

```mermaid
flowchart TB
    subgraph host["host (runtime/host, overlay)"]
        EV["window, keyboard, controllers (SDL3)"]
        MENU["settings menu (Dear ImGui)"]
        PLAYER["player folder, settings.ini"]
    end
    subgraph game["the game (translated to C)"]
        CODE["the game's functions<br/>+ per-game hooks (games/id)"]
    end
    subgraph runtime["PC runtime"]
        X86["x86 state and memory"]
        WIN["Windows calls: files, threads, DirectDraw,<br/>DirectSound, joystick"]
        GLIDE["3Dfx Glide"]
    end
    EV --> WIN --> CODE
    EV -->|"Back+Start, F1"| MENU
    CODE --> X86
    CODE --> WIN --> SND["SDL3 sound"]
    CODE --> GLIDE --> VK["Vulkan on Metal (MoltenVK)<br/>+ effects"]
    MENU -->|"drawn over the frame"| VK
    VK --> SCREEN["your screen"]
```

### The repository

| Folder | What |
|---|---|
| `recomp/` | the x86 lifter (Python, Capstone) |
| `runtime/` | the x86 runtime, Windows layer, Glide and host |
| `games/` | each game's `game.json` (title, executable hashes) and its own code |
| `overlay/` | the settings menu (Dear ImGui; Metal or Vulkan backend), its options table and font |
| `launcher/` | the app players open ([its README](https://github.com/PatrickWalshCreates/nfs-classics-pc-recompile/blob/windows-and-fixes/launcher/README.md)) |
| `installer/`, `mac/` | the scripts it runs on the player's Mac (disc import and check, build, icon, app) |
| `tools/` | the installer kit and DMG, the publish check |
| `tests/` | unit tests and `dmg_no_game_code.sh`: the DMG holds no game code or data |
| `docs/` | how the port was made, the settings audit, where the vendored upstream came from (`upstream-patches/`) |

Everything the port is built from is in this repository; nothing is cloned at build time. The repository and the DMG hold no
game files and no translated code.

### Build from source (macOS, Apple Silicon)

```sh
tools/build_here.sh      # all of it, with Homebrew: fetches what is missing, then the two below
tools/build_deps.sh      # SDL3 for macOS 15, MoltenVK, Capstone -> build/deps
tools/make_dmg.sh        # the DMG with the launcher, checked by tests/dmg_no_game_code.sh
tools/publish_check.sh   # before a push: no game files, nothing large, no secrets
```

Modern Windows: see [windows/README.md](https://github.com/PatrickWalshCreates/nfs-classics-pc-recompile/blob/windows-and-fixes/windows/README.md) on the `windows-and-fixes` branch.

**Diagnostics.** The installer: `NFSPC_IMPORT_ISO=<iso, cue, bin or game folder>`, `NFSPC_INSTALL_DIR=<folder>`,
`NFSPC_REBUILD=<game id>`, `NFSPC_NO_UI=1`, `NFSPC_BUILD_JOBS=<n>`, `NFSPC_IMPORT_CD=<disc image>` (with a game folder: the
movies, music and pictures an installed game leaves on its CD, taken from that disc). `tools/make_dmg.sh` makes the DMG
(`NFSPC_DEV_DMG=1` for a local test DMG, `NFSPC_BUILD_DIR=<folder>`). The overlay:
`NFSPC_OVERLAY_SCRIPT="<seconds>:<action>,..."` and `NFSPC_OVERLAY_SHOT=<prefix>`.

## Thanks

To everyone whose work this is built on:

| Project | Author | What it gives this port | License |
|---|---|---|---|
| [nfs-classics-pc-recompile](https://github.com/sanyokkua/nfs-classics-pc-recompile) | sanyokkua | the project this is a fork of: the recompiler, the runtime and the five ports | GPL-3.0-or-later |
| [NFSU2Deadware](https://github.com/LeoDeadware/NFSU2Deadware) | LeoDeadware | the installer model, kit and icon scripts the series adapts | MIT |
| [Dear ImGui](https://github.com/ocornut/imgui) | Omar Cornut | the settings menu's drawing | MIT |
| [SpeedBreaker](https://github.com/SpeedBreakerProject) | project(u) and contributors | the settings menu's design | GPL-3.0-or-later |
| [Capstone](https://github.com/capstone-engine/capstone) | Nguyen Anh Quynh | the lifter's x86 decoder | BSD-3-Clause |
| [SDL3](https://github.com/libsdl-org/SDL) | SDL contributors | window, input, gamepads, sound | Zlib |
| [MoltenVK](https://github.com/KhronosGroup/MoltenVK) | the Khronos Group | Vulkan on Metal | Apache-2.0 |

The license texts are in [LICENSES/](LICENSES/) and in the installer (`Contents/Resources/kit/licenses/`); details in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## License

GPL-3.0-or-later ([COPYING](COPYING), [NOTICE](NOTICE)). The vendored files keep their authorship; where they came from is in
[docs/upstream-patches/](docs/upstream-patches/). The development history was squashed into the 0.1.0 commit. This port patches
no vendored upstream, so there is nothing to list. **If you reuse this code,
keep the credit to those projects and their links.**

## Legal notice

Unofficial fan project, not affiliated with or endorsed by the games' developers or publishers (Electronic Arts) or by Microsoft.
Need for Speed is a trademark of Electronic Arts Inc. Windows is a trademark of Microsoft. This repository and its releases
contain no game code and no game data: you need your own legally obtained copy of the game, and the game is built from it
on your own computer.

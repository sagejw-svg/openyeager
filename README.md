# Open Yeager

An unofficial, clean-room flight sandbox aimed at Chuck Yeager's Air Combat
(Electronic Arts, 1991, DOS). Version 0.6.22 flies one historic mission from
your DOS v1.0 libraries: guns that hit, one bandit, and an aircraft sized
from that install's flight files. It does not ship any of that install.
With no libraries, the built-in Arrow still flies, and M starts a range drill.
The default view is original art: a heightmapped field, a day and night sky,
a gauge panel in the nose camera, and combat sparks. L switches back to the
flat classic field.

This is not affiliated with Electronic Arts or the estate of Chuck Yeager.
The names are used only to say which game this is a remake of. Nothing in
this repository is taken from the original game.

![Arrow over the field, no original data loaded](docs/flight.png)

![Daytime field, runway, and hangars](docs/terrain-day.png)

![Sunset](docs/terrain-dusk.png)

![Night](docs/terrain-night.png)

![Nose camera, World War II gauge panel](docs/cockpit.png)

![Range drill, guns firing](docs/combat.png)

![Classic flat field, L](docs/classic.png)

## What works

- Chase view draws a solid shaded airplane for you and the bandit. It is
  original geometry for this program, with dark and tan camouflage blotches
  on the fuselage and wings. A `.PNT` from the libraries is still a
  prop, not the airplane body.
- A window you can resize, at the display's real pixel size. Chase, close,
  and nose cameras. Keyboard and gamepad. Stick back raises the nose. Hold
  A or D, or the stick to the side, to bank. The nose comes around. Let go
  and the wings level off. Pull back a little in the turn. A Mustang or an
  Fw 190 can hold a steeper bank than an F-4, so it comes around faster.
  A jet's fuel needle falls faster than a prop's, and its throttle comes up
  more slowly when you hold the key, the trigger, or move a throttle lever.
  Climb a prop and the thrust fades after a few thousand meters. A jet keeps
  pulling higher up. In the modern view a jet past half throttle draws an
  exhaust plume, and past about 82 percent the plume lengthens and shows
  shock diamonds. V switches the era. Classic (L) leaves the plume off.
  The low-fuel lamp still comes on near empty, and an empty tank shuts the
  throttle.
- A heightmapped field with a blended surface, a runway, hangars, a tower,
  and trees. Modern hangars have a pitched roof, a door facing the runway,
  and windows, and the tower has a roof and an antenna. Modern trees have a
  trunk and two foliage tiers, with a row just off each side of the field.
  The modern runway has edge lines,
  threshold bars, and aiming marks. After dusk, amber edge lights and
  threshold lamps come on. The sky has a round sun with a soft glare, round
  clustered clouds, and haze that thickens with altitude. T steps the clock
  three hours. Night
  darkens the ground with the sun. Classic (L) stays the flat field.
- Nose camera (C until it says NOSE): a widescreen panel with round gauges,
  tick marks, an attitude ball, canopy bars, and a reflector sight. World War
  II faces are cream and brass, Korea is a light panel, Vietnam is dark with
  green marks. The needles follow airspeed, altitude, heading, attitude,
  turn, vertical speed, throttle, G, fuel, and ammo. Warning lamps light for
  stall, G, fuel, and ammo. L returns to the flat classic field. V cycles the
  era. K hides the text HUD. The sky in the modern view is a gradient with a
  sun and round clustered clouds.
- Sound is synthesized in the program: a prop pulse or a jet whine, wind,
  guns, hits, an explosion, a stall horn, and a warning tone. A jet past
  about 82 percent throttle adds a low afterburner rumble. Machine guns
  crack, and cannon rounds thump. F6 and F7 change master volume. F8 mutes.
  The DOS libraries' `.DRV` files are driver code and are not played. See
  [docs/SOUND.md](docs/SOUND.md).
- Korea and Vietnam: G fires up to two steering missiles. World War II has guns only.
- Mission list: `[` and `]` set a foe count from 1 to 3, comma and period set
  the era, N swaps which plane of that pair you fly, and B starts the fight.
  With no mission list, those same keys work from free flight and N shows the
  pair on screen.
  The era picks a pair with its own
  weight, stall speed, and top speed: P-51D against Fw 190A-8, F-86E against
  MiG-15, or F-4E against MiG-21MF. These are published public figures, not
  the 1991 tables. Two foes add a wingman who banks with you in a turn.
  Three add another bandit, who stays on the lead's wing until that lead
  goes down. See
  [docs/PARITY_REPORT.md](docs/PARITY_REPORT.md).
- After a fight, a win adds 100 plus the hit points you have left. A loss
  counts a loss and no points. The total stays in `campaign.txt` next to the
  log. That tally is ours, not the 1991 campaign table.
- F5 replays about the last minute and a half of the current fight. F5 again
  returns to live flight. R clears the tape. It is not saved, and it is not
  a 1991 replay.
- A historic mission can add up to two more hostiles when the module's object
  opener is an aircraft class id (6–24). They use the featured opponent's
  flight model. The class table that would name them is still not read.
- The same mission can add up to three targets that stay on the ground, when
  the module gives them a ground position and a hit-point byte. Shoot them
  too. Their real types are not identified.
- Hits throw sparks, a small smoke puff, a damage mark, and a floating damage number.
  They also cut thrust and controls and add drag, so a hit airplane is slower
  even with the throttle open.
  A burning aircraft leaves a fire trail. Destroying one leaves a burst.
  Modern gunfire draws a hot core with an orange glow and a short star
  flash at each wing gun. A hit throws round sparks with a hot core and a
  round smoke puff. A damaged bandit leaves a round fire trail with a hot
  core. A kill adds a round fireball with a hot core, and the wreck leaves
  the modern view.
  L, or `--classic`, returns to the flat checker, the old sky gradient,
  the thin tracers, the small square muzzle spark, the square hit sparks,
  the square smoke, the square flame, and the square burst.
- No install: the Arrow from `data/aircraft/arrow.json`. M or `--drill`
  starts a one-bandit fight. Guns hit. The bandit shoots back.
- With a DOS folder saved, launch opens the mission list from `scenario.bin`:
  era, airplane, and title. Up and down move, Enter flies that mission, M
  starts the Arrow drill, and F3 returns to the list. The Start menu shortcut
  is that same launch.
- An install: `.FMD` and `.FME` (LZSS, in `2B.LIB`) size the six flyable
  aircraft, and the earliest easy fight in `scenario.bin` starts in the
  player's aircraft. See [docs/FLIGHT_FILES.md](docs/FLIGHT_FILES.md) and
  [docs/MISSIONS.md](docs/MISSIONS.md).
- EALIB flags 0, 1, and 3. `open-yeager-unlib` lists, extracts, or scans.
  `YEAGER.EXE` is hashed and never run. A `.PNT` named by a mission object
  is drawn as a wire. See [docs/LIB_FORMAT.md](docs/LIB_FORMAT.md) and
  [docs/POINTS.md](docs/POINTS.md).

These inner formats were checked with synthetic fixtures, not with a real
DOS disc. A real file of the wrong size or a bad LZSS stream is reported,
and the Arrow still flies.

## What is stubbed

- The flight model is the sandbox, sized from the install's weight, speeds,
  G limit, and control rate. It is not the 1991 integrator. See
  [docs/FLIGHT_MODEL.md](docs/FLIGHT_MODEL.md).
- The bandit uses the other flyable aircraft of the same era. The mission's
  opponent class id indexes a table in `YEAGER.EXE`, which is not parsed.
- The mission module's win bytecode is not executed. Winning means the bandit
  is shot down. One mission loads. There is no mission menu and no campaign.
- Pictures and sound from the libraries are not decoded. The gauge panel,
  terrain, and sky are original drawing, not the 1991 bitmaps. The ground
  heights are procedural. A mission can still place a point-file prop.

The rest of the road to the real game is [docs/ROADMAP.md](docs/ROADMAP.md).

## Why this stack

C++20, CMake, SDL 3.4, OpenGL 3.3 Core.

This had to be its own engine. The other remake under comparison already
builds on an existing port. Godot would have been a faster picture and the
wrong kind of project. Rust would have been a good language for the same
design; it lost on the practical point that the person playing this on
Windows can open the folder in Visual Studio and build it, and milestone 1
does not need a borrow checker to keep a flight loop honest.

SDL 3 is the window, the OpenGL context, the keyboard, and the gamepad, in
one library that still ships. OpenGL 3.3 Core is the renderer because every
Windows GPU that can run a widescreen remake already speaks it, and the
drawing path is small enough to grow a second backend later. Vulkan's setup
would have been the whole milestone and would not have made the flight model
more true. Aircraft performance is JSON so a mod is an edited file. The
original libraries are opened at runtime from a folder you choose. SDL itself
is fetched by CMake (zlib license); it is the one third-party dependency.

## Install on Windows

The player build is the GitHub Release installer,
`OpenYeager-Setup-0.6.22.exe`. It does not contain the original game.

1. Run the installer. The first page is the GPL-3.0 license.
2. Choose an install for all users (the default, `C:\Program Files\OpenYeager`)
   or only for you.
3. Check the desktop shortcut if you want one. A Start menu shortcut is
   always created. Add/Remove Programs gets an uninstaller.
4. On the data-folder page, choose the folder that holds your DOS v1.0 files,
   or leave it blank. The installer stores that path and does not copy the
   files. If you already saved a folder, the box is filled in; Browse changes
   it. Installing again rewrites only the `data=` line, so pitch invert and
   any other lines stay. Leave the box empty and an existing file is not
   touched. A blank page on a first install means the first launch will ask
   once.
5. Start **Open Yeager** from the Start menu or the desktop. The shortcut
   does not need a command line; the program reads the saved path.

The same Release also has `open-yeager-windows.zip` if you would rather not
use an installer. Unzip it and run `open-yeager.exe`. The first launch asks
for the DOS folder with a folder picker. Cancel that dialog to fly the
built-in Arrow.

## Point it at your game

You need the DOS release, version 1.0, on your own machine:

`YEAGER.EXE`, `1A.LIB`, `1B.LIB`, `2A.LIB`, `2B.LIB`, `3A.LIB`, `4A.LIB`.

Put them in a folder that is **not** this git tree, or in `./game/`, which
is gitignored. The saved path lives in a text file:

```
%LOCALAPPDATA%\OpenYeager\open-yeager.cfg
```

```
data=C:\Games\Yeager
```

Leave `data` empty to keep flying the Arrow. Edit the file, or delete it and
start the program again to pick a folder. `--data` still overrides the file
for that one run and does not change it:

```
open-yeager --data "C:\Games\Yeager"
```

Letter case does not matter. If you pass the parent of the folder that holds
the files, the program looks one directory down and stops. It prints a short
report and writes the same text, including every archived name, to
`%LOCALAPPDATA%\OpenYeager\open-yeager.log`. The campaign tally is
`campaign.txt` in that same folder. Program Files is not writable, so neither
file is placed next to the installed executable. On Linux the same files are
under `$XDG_STATE_HOME/openyeager` or `~/.local/state/openyeager`.

With no `--data` argument and no saved folder, the Arrow still flies. That is
intentional, so the program can be built and tried before an install is
available.

```
open-yeager-unlib scan "C:\Games\Yeager"
open-yeager-unlib list "C:\Games\Yeager\1A.LIB"
```

Do not commit what `extract` writes.

## Controls

| Action | Keyboard | Xbox pad (no setup) |
| --- | --- | --- |
| Stick back / forward | S or Down / W or Up | Left stick, back is nose up |
| Invert pitch | I toggles keyboard, pad, and stick together | F2 rows set each one |
| Roll | A D or Left Right | Left stick |
| Rudder | Q E | Bumpers, or the right stick |
| Throttle | Z down, X up (also Shift, Ctrl, Page Up/Down, - =) | Right trigger up, left trigger down |
| Guns | Space | A |
| Range drill (no install) | M | |
| Camera | C | Y |
| Classic field | L | D-pad down |
| Time of day | T | D-pad right forward, left back |
| Clean HUD | K | D-pad up |
| Cockpit era | V | X |
| Mission list | F3, then Up Down and Enter | |
| Stick setup | F2 | Flight sticks only |
| Help | H, F1, or ? | View / Back |
| Pause | P | Start |
| Reset | R | B |
| Quit | Esc | |

An Xbox pad is picked up when it is plugged in, including after the game is
already running. The HUD shows `Controller connected` for a few seconds. Nothing
has to be written in `stick.cfg` for that pad. F2 and `stick.cfg` still remap a
flight stick, and while that stick is connected its axes override the pad.

Stick back raises the nose. That is the flight-sim direction, not the
"up arrow climbs" direction. I flips that for the keyboard, the gamepad, and
the flight stick together and saves it. F2 has a row for each device. The
file is `open-yeager.cfg` with `invert_pitch=1`, or the three
`invert_pitch_keyboard`, `invert_pitch_gamepad`, and `invert_pitch_stick`
lines. Default is 0, stick back still raises the nose. The I key inside F2
still inverts the selected hardware axis, which is calibration, not this preference.

## Flight sticks

A joystick is read through SDL's joystick API, separate from an Xbox-style
gamepad. Plugging one in or unplugging it is picked up while the game is
running. The throttle axis sets engine power directly. Pitch, roll, and yaw
use a center dead zone and a power curve.

Defaults match the usual DirectInput order for a Logitech Extreme 3D Pro and
a Thrustmaster T.16000M: axis 0 roll, 1 pitch, 2 twist, 3 throttle with the
throttle inverted so full forward is full power. Buttons in `stick.cfg` are
zero-based, so the trigger is `fire 0` (the button labeled 1 on most sticks),
then view 1, pause 2, reset 3, and mission 4. Anything else uses that same
Default profile.

F2 opens the mapper. It pauses the flight and shows the live axis values.
Arrow keys change the selected binding, I inverts the selected axis, `[` and
`]` change its dead zone, and comma and period change the curve. F2 again
writes `stick.cfg` next to the log, in `%LOCALAPPDATA%\OpenYeager` on Windows.
Edit it by hand if you would rather not use the screen. A profile's `match`
line is a case-insensitive piece of the device name. `match *` is the fallback.

## Build on Windows

Install Visual Studio 2022 with the Desktop development with C++ workload,
including CMake and Git. In a Developer PowerShell, from this directory:

```
cmake -S . -B build
cmake --build build --config Release
.\build\Release\open-yeager.exe --data "C:\Games\Yeager"
```

The executable is statically linked against SDL. You do not install a runtime.
The first configure downloads the SDL 3.4.20 source tarball. The Windows
GitHub Actions job uploads `open-yeager.exe`, `open-yeager-unlib.exe`, and
the `data` folder as the artifact `open-yeager-windows`.

A tag named `v*` (for example `v0.6.22`) builds that same Release and publishes
a GitHub Release. The attached `open-yeager-windows.zip` contains the two
programs, `data/`, this README, and `LICENSE`. `OpenYeager-Setup-<version>.exe`
is an Inno Setup installer built from that same folder. The pack step refuses
to continue if a DOS library, picture, sound, or `YEAGER.EXE` is in that folder.

## Build on Linux

A C++20 compiler, CMake 3.24 or newer, Ninja, and the X11 and OpenGL headers:

```
sudo apt-get install build-essential cmake ninja-build pkg-config \
  libgl1-mesa-dev libx11-dev libxext-dev libxrandr-dev \
  libxcursor-dev libxi-dev libxfixes-dev libxrender-dev
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
./build/open-yeager --headless --seconds 3
./build/open-yeager
```

`--headless` runs the flight model and prints a line. It does not open a
window, which is how CI checks the simulation. `--screenshot out.ppm --frames 90`
writes a frame and quits. Tests do not need a GPU or a copy of the game.
They use synthetic EALIB fixtures and the Arrow JSON.

## Tests and honesty

`yeager_tests` covers the archive round-trip, LZSS literals and a
back-reference, a synthetic `.FMD` through a flag-1 member, a one-record
`scenario.bin`, a tiny `.S` module, a gun hit that also spends a round and
leaves an effect, the bandit turning toward the player, the Arrow's hands-off
flight, terrain height on the field and on a hill, day versus night sky, and
the HUD strokes. Where a real v1.0 file would be the right fixture, the test
builds one in memory instead.

## What to try with your DOS v1.0 files

1. Install `OpenYeager-Setup-0.6.22.exe`, or build the Release executable as
   above, and point it at the folder that holds the seven files.
2. The console and `%LOCALAPPDATA%\OpenYeager\open-yeager.log` should name a
   historic mission, the
   aircraft weight and ceiling, and the opponent class id. If a flight file
   or `scenario.bin` fails, the reason is in that log and the Arrow still
   flies.
3. Fly the mission. Space (or the gamepad A button) fires. The bandit's hit
   points drop when the tracers meet it, with sparks and a floating number.
   Shooting it down should say `BANDIT DOWN`. R restarts that mission.
4. C until the camera reads NOSE. The gauges should move with speed, altitude,
   heading, and throttle. V cycles the panel era. T steps morning, afternoon,
   dusk, and night. L returns to the flat classic field. K hides the text HUD.
5. If you and the bandit start on top of each other, or the log says the
   spawn separation was rejected, the coordinate scale needs another look.
   That line is the one to send back.
6. `open-yeager-unlib list 2B.LIB` should show `P51.FMD`, `P51.FME`, and the
   other five pairs. Do not commit an extract.

## License

The code in this repository is [GPL-3.0-or-later](LICENSE): the GNU General
Public License, version 3, or any later version published by the Free
Software Foundation.

The original Chuck Yeager's Air Combat game files belong to Electronic Arts.
They are not covered by this license, they are not included here, and a
build or release of this project never ships them. Use a copy you already
own, from a folder outside this tree.

SDL, which CMake downloads when you build, is under the zlib license.

The application icon is original art made for this project. It is covered by
the same GPL-3.0-or-later terms as the code. It is not taken from the 1991 game.

## Status

Version 0.6.22. One historic mission, guns, one bandit, flight numbers from
the install when you have one, and the Arrow drill when you do not. The
default picture is original terrain, sky, gauges, and combat effects, with
L for the flat classic field. Not a campaign, and not the 1991 bitmap
cockpit. The remaining size of the work is in
[docs/ROADMAP.md](docs/ROADMAP.md).

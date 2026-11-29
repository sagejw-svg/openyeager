# Open Yeager

An unofficial, clean-room flight sandbox aimed at Chuck Yeager's Air Combat
(Electronic Arts, 1991, DOS). Milestone 1 flies one original test aircraft
over a flat field, reads the game's `.LIB` archives when you point it at
your own install, and does not ship any of that install.

This is not affiliated with Electronic Arts or the estate of Chuck Yeager.
The names are used only to say which game this is a remake of. Nothing in
this repository is taken from the original game.

![Arrow over the field, no original data loaded](docs/flight.png)

## What works

- A window you can resize, at the display's real pixel size, with a chase
  camera, a closer chase, and a nose view.
- Keyboard and gamepad on the same controls. The Arrow stalls, pulls, rolls,
  and sits on the ground instead of falling through it.
- An EALIB reader for `1A.LIB` … `4A.LIB`, with a list/extract tool. The
  format is written up in [docs/LIB_FORMAT.md](docs/LIB_FORMAT.md). It was
  checked with synthetic archives, not with a real DOS disc, because those
  files are not in this environment and must not be added to the repo.
- A folder check that compares your files to the published DOS v1.0 sizes and
  SHA-256 values and tells you what matched. `YEAGER.EXE` is never run.

## What is stubbed

- The airplane is the Arrow, defined in `data/aircraft/arrow.json`. It is not
  a P-51, an F-86, or anything else from the game. See
  [docs/FLIGHT_MODEL.md](docs/FLIGHT_MODEL.md).
- Guns draw a tracer and do nothing else. There is no opponent, no mission,
  no cockpit, no sound, and no use yet of the files inside the libraries.
- The ground is an original checkerboard with a strip, a tower, and a hangar
  so the eye has a scale. It is not a historic map.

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

## Point it at your game

You need the DOS release, version 1.0, on your own machine:

`YEAGER.EXE`, `1A.LIB`, `1B.LIB`, `2A.LIB`, `2B.LIB`, `3A.LIB`, `4A.LIB`.

Put them in a folder that is **not** this git tree, or in `./game/`, which
is gitignored. Then:

```
open-yeager --data "C:\Games\Yeager"
```

Letter case does not matter. If you pass the parent of the folder that holds
the files, the program looks one directory down and stops. It prints a short
report and writes the same text, including every archived name, to
`open-yeager.log` in the current directory.

With no `--data` argument the Arrow still flies. That is intentional, so the
program can be built and tried before an install is available.

```
open-yeager-unlib scan "C:\Games\Yeager"
open-yeager-unlib list "C:\Games\Yeager\1A.LIB"
```

Do not commit what `extract` writes.

## Controls

| Action | Keyboard | Gamepad |
| --- | --- | --- |
| Stick back / forward | S or Down / W or Up | Left stick |
| Roll | A D or Left Right | Left stick |
| Rudder | Q E | Right stick |
| Throttle | Z down, X up (also Shift, Ctrl, Page Up/Down, - =) | Triggers or bumpers |
| Guns (visual only) | Space | A / south |
| Camera | C | Y / north |
| Help | H or F1 | X / west |
| Pause | P | Start |
| Reset | R | B / east |
| Quit | Esc | Back |

Stick back raises the nose. That is the flight-sim direction, not the
"up arrow climbs" direction.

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

`yeager_tests` covers the SHA-256 used for identification, the quaternion and
look-at math, round-trip of a synthetic archive, rejection of a bad signature
and of a path-like name, loading `arrow.json`, twenty seconds of hands-off
flight, a pull, a roll, the ground clamp, the install scanner on a fake
folder, and the HUD strokes. Where a real v1.0 file would be the right
fixture, the test says so by using a fixture built in memory instead.

## Status

Version 0.1.0, milestone 1. Flyable sandbox, archive reader, Windows build
instructions, Linux and Windows CI. Not a playable campaign. The honest size
of the remaining work is in the roadmap: one historic mission with guns and
one opponent is the meaningful next peak, and full parity with the original
campaigns is a large project.

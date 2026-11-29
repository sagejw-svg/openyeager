# Agent notes

Rules for anyone, human or model, changing this repository. The shape follows
OpenYAMM's agent guide: a short core, and the detail in the doc for that
topic. The game is different. This is a clean-room remake of Chuck Yeager's
Air Combat (Electronic Arts, 1991, DOS).

## Clean room

- Write new code. cyac.net, other ports, disassemblies, manuals, and wiki
  pages may be read to learn behavior and file layouts. Do not copy their
  source, their decompilations, or their assets into this tree.
- Never commit original game data. That includes the DOS install, a zip of it,
  an extract, and any PNG, WAV, JSON, or model produced by converting those
  files. The player points the program at their own DOS v1.0 folder at
  runtime. `./game/` and `*.lib` are gitignored. Leave them that way.
- Never execute `YEAGER.EXE`, and do not add an emulator of it. Published
  sizes and SHA-256 values may be used to identify a folder. The bytes may not
  be stored here.
- If a format has not been checked against a real archive here, say so in the
  doc and test it with a synthetic fixture. Do not invent a second
  interpretation to make a bad file load. Report the error.
- Do not claim that flight, weapons, AI, or missions match the 1991 game until
  a test shows the comparison. The Arrow in `data/aircraft/arrow.json` is
  original sandbox data.

## Code

- C++20. Braces on their own lines. Aim for 120 columns.
- Types `CamelCase`, functions and locals `camelCase`, members `m_`.
- Const where it helps. Prefer a named type over `auto` unless the type is
  noise. No raw `new` / `delete`. Mark overrides.
- The flight model, the archive reader, and the install scanner must build
  and test with no window. Rendering and input stay in the `open-yeager`
  executable.
- Keep player-facing strings as whole sentences. The HUD labels are data, not
  sentences.

## Docs worth opening first

- Archive container: [docs/LIB_FORMAT.md](docs/LIB_FORMAT.md)
- Flight files: [docs/FLIGHT_FILES.md](docs/FLIGHT_FILES.md)
- Missions: [docs/MISSIONS.md](docs/MISSIONS.md)
- Point files: [docs/POINTS.md](docs/POINTS.md)
- What the sandbox airplane actually does: [docs/FLIGHT_MODEL.md](docs/FLIGHT_MODEL.md)
- What is left: [docs/ROADMAP.md](docs/ROADMAP.md)

## Build

Linux, from a clean tree, with a C++20 compiler, CMake, and the X11 and OpenGL
development packages listed in the README:

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
./build/open-yeager --headless --seconds 3
```

Windows is the platform the player uses. The GitHub Actions workflow builds
it and uploads `open-yeager.exe`. Do not drop a local copy of the game into
the workflow or the tree to make that job pass.

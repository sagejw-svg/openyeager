# Roadmap

Milestone 1 is a flight sandbox and an archive reader. It is not the game.
The original is a 1991 combat sim: test flight, a mission builder, about fifty
historic missions across World War II Europe, Korea, and Vietnam, and a
campaign started with the `CAMPAIGN` command. Six aircraft are flyable (P-51D,
Fw 190A-8, F-86E, MiG-15, F-4E, MiG-21MF) and a larger set appears as allies
or targets. That structure is the target. None of it is pretended here.

What has to be learned from a real DOS v1.0 install, and is deliberately not
guessed:

- Which names inside `1A.LIB` … `4A.LIB` are models, palettes, pictures,
  speech, flight tables, and missions.
- How a mission states its aircraft, its targets, and its success test. Public
  commentary on the game notes that some of that logic was stored as code in
  the data files. A clean-room port has to re-express that as data, after
  watching what the missions require, not by copying a disassembly.
- Per-aircraft thrust, lift, limits, and weapons, read from the tables rather
  than from the Arrow's made-up JSON.

## Milestone 2 — see the archives

Run `open-yeager-unlib` against a local v1.0 folder. Group every entry by
name and size. Document each family in `docs/` the same way `LIB_FORMAT.md`
documents the container: layout, what was verified, what is still a guess.
Add synthetic fixtures for any layout we implement. Still no extracted bytes
in git.

## Milestone 3 — pictures

Decode the paletted images far enough to show a loading screen and a menu
plate at the window's real resolution. Keep the original pixels available.
An optional HD/upscale path may sit beside them, never instead of them, and
only if the player turns it on. Widescreen and free resolution are already
in milestone 1; the menus have to use them.

## Milestone 4 — the six flyable aircraft

Replace the Arrow's coefficients with values read from the game's tables, one
aircraft at a time, each with a test that the numbers came from the parser
and a note that the feel is not yet matched to the original. External models
replace the box Arrow once their vertex format is known. The Arrow JSON stays
as the mod example and the fallback when no install is present.

## Milestone 5 — guns, then missiles

Guns first: a stream, a hit test against one target, and a damage flag.
Missiles after that, because they need seekers and counters. The tracer in
milestone 1 is only a drawing.

## Milestone 6 — one opponent

A single bandit with a pursuit steering law, guns, and a way to die or to
leave. No claim of matching the original AI until a mission can be compared.
Wingmen, bombers, and ground fire come after one opponent is honest.

## Milestone 7 — one historic mission

The smallest mission whose victory condition we can state in data: aircraft,
start state, objective, failure. Then the mission list, difficulty, and the
builder (era, side, opposition). Campaign mode, which the original gates
behind a command-line switch and a safe landing, is this milestone's end, not
its start.

## Milestone 8 — cockpit, sound, film

Cockpit bitmaps in the 3D view, the original speech as audio rather than as
subtitle placeholders, and a record/replay buffer. The original's "film"
view, including the outside cube, is part of replay rather than a separate
product.

## Already in place, and meant to stay

- The window is resizable and uses the display's real pixel size, so HD and
  widescreen are the default rather than a patch.
- Keyboard and gamepad both drive the same pilot axes.
- Aircraft performance is a JSON file. Later missions and liveries should be
  files too, so a mod is a folder, not a fork.
- Original game bytes are read from a folder the player chooses and are never
  part of the build.

## Optional modern track

These are welcome only when they do not block the milestones above, and only
as options:

- Higher-detail terrain in place of the flat checker, with the flat field
  kept as the authentic look.
- AI-upscaled menu and cockpit art, off unless asked, with the decoded pixels
  still on disk in the runtime cache (and that cache gitignored).
- A second graphics backend behind the current OpenGL 3.3 path if a machine
  needs it. Vulkan is not a milestone.

## How far this is from playable

A person can fly, pause, reset, and look around. They cannot fight, they
cannot finish a mission, and the airplane is not one from the game.

The gap is mostly format research and then the systems that sit on those
formats: six flight models, weapons, AI, about fifty missions, the builder,
the campaign rule, cockpits, and speech. cyac.net, which had the advantage of
checking a port against the original program instruction by instruction, is
still described by its author as an early release at 0.2.0. Doing the same
job clean-room, without that code and without shipping the original bytes, is
a larger project than milestone 1. A fair intermediate target is "one historic
mission, with guns, against one opponent, in an aircraft whose numbers came
from the install." Full campaign parity is a long project on the scale of a
small flight game, not a follow-up patch.

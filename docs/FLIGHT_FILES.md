# Flight files

`2B.LIB` holds one `.FMD` and one `.FME` for each of the six flyable aircraft.
The basenames, in the order the game indexes them, are `p51`, `fw190`, `f86`,
`mig15`, `f4`, and `mig21`. The display names used here (P-51D Mustang,
Fw 190A-8, F-86E Sabre, MiG-15, F-4E Phantom II, MiG-21MF) are the public
roster, not strings pulled out of the executable.

Both files are LZSS members (encoding flag 1). After decompression a `.FMD`
is 298 bytes and a `.FME` is 504 bytes. This was taken from the published
layout of those members and has not been checked against a real DOS v1.0
archive in this environment. A file of the wrong length is an error.

## .FMD

The file is the initial image of the original aircraft state block.

| Range | Contents |
| --- | --- |
| `0x00`–`0x8F` | Nine 16-byte integrator blocks |
| `0x90`–`0x129` | 154-byte tail |

Each integrator block is:

| Offset | Type | Meaning |
| --- | --- | --- |
| `+0x00` | i32 | Accumulator. Zero on disk |
| `+0x04` | i32 | Scratch. Zero on disk |
| `+0x08` | i16 | Positive limit |
| `+0x0A` | i16 | Negative limit |
| `+0x0C` | i16 | Base step |
| `+0x0E` | i16 | Decay step |

Block 0's positive limit is the forward-speed cap in feet per second. The
other blocks are read and kept, and only that speed limit is used.

Tail fields this build reads:

| Offset | Type | Use |
| --- | --- | --- |
| `0xBC` | u16 | Gross weight, pounds |
| `0xC8` | u16 | Initial fuel units |
| `0xCC` | u16 | Armament count. Scales gun damage, clamped to 6–16 |
| `0xDE` | i16 | Maximum G |
| `0xE0` | i16 | Minimum G |
| `0xEC` | u16 | Control rate. Scales stick authority around a value of 18 |
| `0xFA` | u16 | Non-zero means a jet |
| `0x112` | i32 | Service ceiling in feet, stored shifted left by 8 |

## .FME

Fourteen records of 36 bytes. Record `i` is the V-n curve for load factor
`i - 4` (so the curves run from -4 G to +9 G).

| Offset | Type | Meaning |
| --- | --- | --- |
| `+0x00` | i8 | Load factor in G |
| `+0x01` | u8 | How many of the eight points are real |
| `+0x02` | u8 | Index of the peak-altitude point |
| `+0x03` | u8 | Index of the high-speed end |
| `+0x04` | 8 × (i16, i16) | Airspeed in feet per second, altitude in feet/8 |

The 1 G curve's first point is treated as the stall speed. Its fastest point
can raise the top speed taken from the `.FMD`.

## What the sandbox does with those numbers

The 1991 integrator is not reproduced. Weight becomes mass. Stall speed and
top speed size the wing and the thrust of the same lift/drag model the Arrow
uses, so a heavier or faster aircraft from the install actually flies
differently. The G limit trims a pull that would exceed it. The derivation is
in `readFlightCard`, and a card with a zero stall speed says so in its note.

Without an install, free flight and the range drill still use the Arrow. The
mission-list builder (comma and period for the era, then B) uses six sandbox
stand-ins: P-51D, Fw 190A-8, F-86E, MiG-15, F-4E, and MiG-21MF. Their weight,
stall speed, and top speed are rounded published public figures, run through
the same derivation as a flight card. They are not the 1991 tables. An
airborne aircraft whose indicated speed is below that stall speed sets the
stall flag, so the horn can sound. A jet in that list burns fuel 2.4 times
faster than a prop, and its throttle follows a key, trigger, or lever at
about a third of a prop's rate. A prop's thrust falls off by a few thousand
meters. A jet holds its thrust much higher. A real `.FMD` still replaces the player's
numbers on a historic mission, and a jet flag in that file uses the same
faster burn and slower spool.

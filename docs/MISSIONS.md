# Missions

Two layers. `scenario.bin` is the catalog. Each historic mission then has a
`.S` module named by that catalog. Both were described from the public layout
notes for this game. Neither has been checked against a real DOS v1.0 archive
here. Tests use synthetic records.

## scenario.bin

Usually a flag-1 member of `2A.LIB`. After LZSS the body is 50 records of 164
bytes and nothing else (`50 * 164 = 8200`). A different multiple of 164 is
accepted; anything else is an error.

| Offset | Size | Meaning |
| --- | --- | --- |
| `0x00` | 1 | Record index, 0–49 |
| `0x01` | 1 | Era. 0 World War II, 1 Korea, 2 Vietnam |
| `0x02` | 1 | Insignia index |
| `0x03` | 1 | Player aircraft, 0–5, into the flyable list in `FLIGHT_FILES.md` |
| `0x04` | 1 | Opponent class id. Zero means no featured opponent |
| `0x05` | 1 | Mission rating, 1–3 |
| `0x06` | 9 | Date, `M-D-YY`, null padded |
| `0x0F` | 30 | Title |
| `0x2D` | 14 | `.S` filename |
| `0x3B` | 105 | Description |

The game lists every record: era, flyable airplane, and title. Enter launches
one whose opponent class is non-zero and whose player slot is 0–5. F3 returns
to the list. A record with no opponent stays on the list and is marked
`NO FIGHT`. `loadHistoricSkirmish` still selects the earliest rating-1 fight
for callers that do not pass an index.

The opponent class id is an index into a table stored in `YEAGER.EXE`, which
this program does not execute and does not parse. The bandit therefore flies
the other flyable aircraft of the same era (Mustang against Fw 190, Sabre
against MiG-15, Phantom against MiG-21, and the reverse). The HUD says which
class id was in the record and which aircraft supplied the numbers.

## .S modules

Magic `19 63 20 06`, then:

1. A `uint16` the original tag parser discards, and a `uint16` section-1 count.
2. Section 1, records until `0xFF`. Types 0 and 8 are two 24-bit coordinates.
   Types 1–7 add a subtype byte.
3. A name table: count, byte length, that many C strings, then `0xFF`.
4. A tag stream until `0xFF`. Directives carry a byte, a word, four
   coordinates, or nothing. `0x95` is the player aircraft index. An object
   opener (`0x02` with no operand, `0x03` and `0x04` with a label) is followed
   by attributes and closed by a position tag `0`–`7`.
5. A trailer. `0x00` plus a `uint16` length introduces the mission module.
   `0xFF` ends the file.

Position tag 0 is three 24-bit coordinates. They are stored as a 16.8 fixed
value with the fraction byte in the low placed byte, and that fraction is zero
in the layout notes, so the integer is `value >> 16`. This build treats that
integer as feet. If the two spawn points are closer than 80 m or farther than
12 km, the numbers are reported and the fight is placed 800 m apart instead.

An object opener from 6 to 24 is an aircraft class id. Public notes call
that range the aircraft prototypes in the class table. This build does not
read that table, so it does not know the type's name. On a historic mission
those objects, when they have a position that is not the player or the
featured bandit, become up to two extra hostiles using the featured
opponent's flight model.

A ground position (tag 1) that also carries a hit-point byte, and is not one
of those aircraft ids, becomes a stationary target. Up to three are placed.
Guns hit them, and they have to be destroyed with the bandits. They do not
fly. This build does not know whether one is a truck, a gun, or a bomber.

The trailer block begins with five `uint16` offsets into x86 code. That code
is not executed. The briefing text is recovered only when the first export
matches the copy pattern `mov si`, `mov cx`, `rep movsb`. The win check inside
that block is ignored.

## The fight this build runs

One bandit. Guns are hits on a 16 m sphere, not a ballistics table. The
player's damage per hit scales a little with the `.FMD` armament count. The
bandit is a pure-pursuit steer: it points at you, speeds up when far, and
shoots when its nose is on you inside 850 m. Shooting the bandit down wins.
Being shot down loses. Press R to restart the same mission.

That is a stand-in for the original win bytecode, which stays in the module
and is not run. After the fight a sandbox tally is shown: a win is 100 plus
the hit points you have left, and a loss counts a loss. The running total is
`campaign.txt` next to the log. It is not the 1991 campaign point table.
F5 plays back about the last minute and a half of the fight you are in.
F5 again returns to the live aircraft. R clears that tape. It is not a
1991 replay file.

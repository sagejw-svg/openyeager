# Parity report

Compared in this tree on 29 November 2026. The original is Chuck Yeager's Air
Combat, DOS 1.0 (Electronic Arts, 1991). The behavioral reference is public
writing about that game and the MIT project
[cyac.net](https://github.com/VasilijP/cyac.net). cyac.net was cloned and read.
It was not copied into this repository. It refuses to fly without the player's
own DOS v1.0 files, so no comparable scripted flight was run from it, and no
browser or online DOS copy of the original was used.

`open-yeager --playtest` runs the scripted passes below with the built-in
Arrow and no game data. CI runs that command. The pictures are renders from
this program.

![Level chase](playtest-level.png)

![Nose instruments](playtest-cockpit.png)

![Gun pass](playtest-guns.png)

## Scripted playtest

| Pass | Result here |
| --- | --- |
| Level flight, throttle held | Stays near 150 m/s and a few hundred feet. |
| Climb, stick back, high throttle | Altitude rises (about 220 ft to about 410 ft in three seconds in the harness). |
| Rudder turn | Heading changes. |
| Banked turn, roll held, a little back stick | Heading changes by a right angle or more in eight seconds. The roll stick sets a bank. |
| Stall pull, throttle closed | Speed bleeds (about 150 m/s toward 50 m/s). The stall flag does not always set. |
| Gun pass on the drill bandit | Ammo is spent and bandit hit points fall. A jet-era missile leaves the rail. |
| Builder, World War II, three slots | One wingman, one extra foe, no missiles. Player is the P-51D, bandit the Fw 190A-8. |

## Feature table

| Topic | 1991 game, from public notes | Open Yeager 0.6.22 | Gap |
| --- | --- | --- | --- |
| Flight model | Its own integrator, per-aircraft tables in the install | Sandbox forces. The six types differ by weight, stall, top speed, bank, fuel, spool, and altitude lapse. Hits cut thrust and controls and add drag, so a damaged plane is slower. `.FMD`/`.FME` still replace a historic mission | Feel is not matched. The six stand-ins are not the 1991 tables |
| Stall | Warns and departs | An airborne flyable below its stall speed sets the flag, and the horn plays. The Arrow drill has no stall speed, so that flag can stay clear | Departure is still the same lift model |
| Turn | Sustained rates differ by airplane | The roll stick holds a bank. A Mustang is allowed a steeper bank than a Phantom, and in the same eight seconds it changes heading more | Still not the 1991 turn-rate table, and not an aileron-rate model |
| Guns | Era ranges and ballistics | Hits on a 16 m sphere. WWII about 420 m, Korea about 750 m, Vietnam about 1200 m | Not ballistics. Ranges are sandbox choices |
| Missiles | Era weapons with seekers | Korea and Vietnam: G fires up to two steering missiles | No counters, no lock tone from the original instruments |
| AI | Mission AI, energy, formations | One bandit adds power when slow or far, and unloads inside gun range | Not the mission AI |
| Wingmen and extra foes | Missions field them | Builder `[` `]` and B can add one wingman and one extra foe. Your wingman banks with you. The extra bandit holds the lead's wing until the lead is down. A historic mission also places up to two hostiles whose opener is class id 6–24 | Those extras are not named from the class table. Bombers are not identified |
| Bombers and ground targets | Present in many missions | Up to three stationary targets from a ground position plus a hit-point byte. Guns hit them | Not named as trucks, guns, or bombers. Aircraft class ids still fly |
| HUD | Period text and lamps | Text tape plus live lamps for stall, G, fuel, ammo | Not the original layout |
| Cockpit | Bitmap panels per era | Original round gauges: airspeed, two-hand altimeter, compass card, attitude, turn-and-slip, vertical speed, RPM, G, fuel, ammo. L hides them | Not the 1991 bitmaps |
| Missions | About fifty, own win tests | List of `scenario.bin`. Win is "hostiles destroyed" | Win bytecode is x86 and is not run |
| Opponent names | Class table in `YEAGER.EXE` | Class id in the log. Bandit uses the other flyable type of the era | Table is not parsed. The exe is not run |
| Sound | `.DRV` code synthesizes tones. `.SNG` is music | Original prop or jet synth, wind, guns, hits, explosion, stall horn, warning tone. A jet past about 82 percent throttle adds a low afterburner rumble. Machine guns crack; cannon rounds thump. F6/F7/F8 | Library drivers are not executed, so the user's original sounds are not played |
| Builder | In the original, a mission builder | Era, foe count, and which plane of the pair you fly (N) | Not the original builder |
| Campaign | A point table and saved progress | A win adds 100 plus HP left. The total is in `campaign.txt` | Not the 1991 table |
| Replay | Recorded flights | F5 plays the last minute and a half of this fight, then F5 returns to live | Not a 1991 film, and it is not saved to disk |

## Largest gaps

1. The flight model is still a sandbox. A held bank now turns, but the rate is not the 1991 per-type number.
2. Opponent class names and each mission's real win test are unread. One is a table in `YEAGER.EXE`. The other is x86 in the module.
3. Formations, bombers, and ground targets are not identified in the parsed mission objects.
4. Sound is our synth only. The DOS libraries hold driver code, not samples we will execute.

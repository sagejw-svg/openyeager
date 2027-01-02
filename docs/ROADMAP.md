# Roadmap

Milestone 2 flies one historic mission: guns that hit, one bandit, and
performance numbers read from `.FMD` / `.FME` when a DOS v1.0 folder is
present. It is still not the campaign.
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

## Done in milestone 2

- Encoding flag and LZSS, so real library members can be opened. See
  [LIB_FORMAT.md](LIB_FORMAT.md).
- `.FMD` / `.FME` for the six flyable aircraft, turned into sandbox mass,
  wing, thrust, G limit, and gun damage. See [FLIGHT_FILES.md](FLIGHT_FILES.md).
- `scenario.bin` plus enough of a `.S` module to read the title, the player
  aircraft, the briefing text, and spawn coordinates. See
  [MISSIONS.md](MISSIONS.md).
- One bandit, pure pursuit, and hits. Without an install, M or `--drill` runs
  the same fight in the Arrow.
- `.PNT` wires for a mesh whose name the mission mentions. See
  [POINTS.md](POINTS.md).

Not done, and not claimed: the 1991 flight integrator, the class table inside
`YEAGER.EXE`, the mission win bytecode, the other missions as their own rules,
or decoded cockpit bitmaps. Sandbox missiles, gauges, and synthesized sound
are in. See the checklist.

## Parity checklist

- [x] v0.3.4 Solid shaded player and bandit in chase view. Original geometry,
  not a converted model. `.PNT` wires remain props only.
- [x] v0.3.5 Mission picker. Every `scenario.bin` record is listed with its
  era, flyable airplane, and title. Enter launches a playable row. The
  Start-menu shortcut opens this list when a DOS folder is saved. Opponent
  class ids are shown in the log; their names are still not read from
  `YEAGER.EXE`.
- [ ] Opponent class names from `YEAGER.EXE` read as data, never executed.
  Public notes put that 46-entry table in the unpacked program image, as
  3-byte records. This build does not unpack the executable and does not run
  it. The id is shown; the bandit still uses the other flyable of the same era.
- [x] v0.4.0 Dogfight steering uses energy: a slow or distant bandit adds
  power, and a fast bandit inside gun range unloads and rolls away. Gun range
  is shorter in World War II than in Korea or Vietnam. This is sandbox
  steering, not a copy of the 1991 logic.
- [ ] Each mission's own win and lose test. The module's x86 trailer is not
  executed, and no second interpretation of that bytecode is invented here.
- [x] v0.5.0 Sandbox wingman and one extra bandit from the mission-list builder
  (`[` `]` foe count, comma/period era, B to start).
- [x] v0.5.14 The extra bandit holds a wing on the lead while the lead is up,
  and comes after you once the lead is down. This is not a 1991 formation.
- [x] v0.5.13 A wingman near your wing banks with you and matches your
  throttle. Farther out, they still steer toward the formation spot. This is
  not a 1991 formation.
- [x] v0.5.6 N swaps which airplane of the era you fly. World War II is the
  Mustang or the Fw 190, Korea the Sabre or the MiG-15, Vietnam the Phantom
  or the MiG-21. The other one is the bandit. With no mission list, N, comma,
  period, `[` `]`, and B do the same from free flight.
- [x] v0.5.4 A historic mission places up to two extra hostiles whose object
  opener is a class id from 6 to 24. Public notes call that range aircraft
  prototypes. They fly the featured opponent's numbers, because the class
  table that would name them is still unread. Scenery ids are not flown.
- [x] v0.5.5 A historic mission places up to three stationary targets when an
  object has a ground position and a hit-point byte, and is not an aircraft
  class id. Guns hit them, and they count toward the win. They do not fly.
  Their real types (truck, gun, bomber) are not identified.
- [x] v0.5.0 Korea and Vietnam: G fires up to two steering missiles. World War II
  has guns only.
- [x] v0.4.0 Hits reduce thrust and control authority. A debrief line shows
  HP and ammo remaining after the bandit goes down.
- [x] v0.6.22 Machine guns crack in a short burst, and cannon rounds thump
  lower and longer. Press M, hold Space, then V to switch era and hear the
  difference. F8 mutes.
- [x] v0.6.21 A jet past about 82 percent throttle adds a low afterburner
  rumble and crackle on top of the turbine roar. Press V until the era is a
  jet, hold X or the throttle past that point, and listen. F8 mutes.
- [x] v0.6.20 A modern jet at high throttle draws a longer exhaust with
  shock diamonds. Press V until the era is a jet, hold X or the throttle
  past about 82 percent, and press C for the close view. Classic (L) stays
  without the plume.
- [x] v0.6.19 A modern hit throws round sparks with a hot core, in place of
  the square orange patches. Press M, hold Space until a hit lands, and
  watch the sparks. Classic (L) keeps the square sparks.
- [x] v0.6.18 A modern hit throws a round smoke puff that grows and fades,
  in place of the square grey patch. Press M, hold Space until a hit lands,
  and watch the puff. Classic (L) keeps the square smoke.
- [x] v0.6.17 A damaged modern bandit leaves a round fire trail with a hot
  core, in place of the square orange patches. Press M, hold Space until
  BANDIT drops below 70, and watch the trail. Classic (L) keeps the square
  flame.
- [x] v0.6.16 Modern clouds are round clustered cumulus, with a thinner deck
  higher up. Press C to leave the cockpit and look up. Classic (L) stays
  the flat field with no clouds.
- [x] v0.6.15 Modern gunfire throws a short star flash at each wing gun, with
  a hot core. Press M, then hold Space. Classic (L) keeps the small square
  spark.
- [x] v0.6.14 Modern hangars have a pitched roof, a door facing the runway,
  and windows. The tower has a roof and an antenna. Press C to leave the
  cockpit and look beside the strip. Classic (L) keeps the plain boxes.
- [x] v0.6.13 A modern kill draws a round fireball with a hot core and an
  orange halo. The wreck drops out of the modern view so the core stays
  visible. Hit smoke stays a small puff, so a close hit no longer covers
  the view. Press M, hold Space until BANDIT DOWN, and watch the
  fireball. Classic (L) keeps the square burst and the wreck.
- [x] v0.6.12 The modern sun is a round disc with a soft glare, in place of
  the square patch. Press T until morning, then C for the nose view and look
  toward the sun. Classic (L) keeps the flat sky gradient.
- [x] v0.6.11 The chase airplane wears dark and tan camouflage blotches on
  the fuselage and wings, beside the roundels. Press C to leave the cockpit.
  Classic (L) uses the same airframe.
- [x] v0.6.10 Modern trees have a trunk and two foliage tiers, and a row of
  them stands just off each side of the field. Press C to leave the cockpit
  and look along the strip. Classic (L) stays the flat field.
- [x] v0.6.9 The modern runway has edge lines, threshold bars, and aiming
  marks. After dusk, amber edge lights and green and red threshold lamps
  come on. Press T until the sky darkens. Classic (L) stays the flat field.
- [x] v0.6.8 Modern gun tracers and flying rounds have a hot core and an
  orange glow. Press M, then hold Space. Classic (L) keeps the thin streaks.
- [x] v0.6.7 The modern ground shadow falls away from the sun and stretches
  when the sun is low. Press T to move the clock and C to see it beside the
  airplane. Classic (L) keeps the shadow directly underneath.
- [x] v0.6.6 Modern view shakes a little in a hard pull and more in a stall.
  Level flight stays steady. Classic (L) does not shake. Pull back on S or
  the stick, or slow down until the stall lamp lights.
- [x] v0.6.5 The chase airplane wears a roundel on each wing and a light band
  on the fin. Press C to leave the cockpit. Classic (L) still uses the same
  airframe; the marks are paint, not a new flight model.
- [x] v0.6.4 The modern field has a river to the right of the runway and a
  dashed access road along the left, with a spur toward the strip. Classic
  (L) is still the flat checker. Look right from the nose, or press C.
- [x] v0.6.3 Chase and close views draw a blurred spinning prop on a piston
  airplane, and an exhaust plume on a jet once the throttle is past half.
  Nose view leaves the player's own disc off the sight. Classic (L) stays
  without either. Press C to leave the cockpit, V to switch era, X to add power.
- [x] v0.6.2 Roll is a rate again, so full stick keeps rolling on the keyboard
  and on a stick. A stick file with every axis unbound is restored. The nose
  camera is rigid and chase smoothing uses frame time. A fast sink crashes.
  A dead lead stops fighting, and extra hostiles shoot. Sound is 48 kHz
  stereo with separate engine phases, a wind bed, and latched one-shots.
- [x] v0.6.1 The instrument rows no longer overlap, and the windscreen bow
  meets the glareshield. Gauges are labeled. The sight is a glass reticle.
  Clouds are stacked puffs, guns flash at the muzzle, and a damaged bandit
  smokes sooner. Prop and jet tones add a lower harmonic and a sharper gun.
- [x] v0.6.0 Modern nose view is one screen-space cockpit, not a second panel
  on the horizon. Gauges are round on a widescreen, with a glareshield, canopy
  bars, and a gunsight. The sky keeps its gradient, sun, and clouds instead of
  washing out to flat fog. Prop and jet sounds use more harmonics. L still
  switches to the flat classic view.
- [x] v0.5.15 Hits also add drag. A damaged airplane will not hold the speed
  it had when it was clean, even with the throttle wide open.
- [x] v0.5.0 Original synthesized sound (prop or jet, wind, guns, hits,
  explosion, stall horn, warning tone). F6/F7 volume, F8 mute. `.DRV` driver
  code in the libraries is documented and not executed. See
  [SOUND.md](SOUND.md) and [PARITY_REPORT.md](PARITY_REPORT.md).
- [x] v0.5.2 Sandbox campaign tally. A win adds 100 plus the hit points you have
  left. A loss adds a loss and no points. The total is kept in `campaign.txt`
  beside the log. This is not the 1991 point table.
- [x] v0.5.3 F5 replays about the last minute and a half of the fight you are
  in: your aircraft, the bandit, and up to two formation slots. F5 again
  returns to live flight. R starts a fresh tape. This is not a 1991 replay file.
- [x] v0.5.12 A prop loses thrust with altitude. By a few thousand meters a
  Mustang is down to about a third of sea-level thrust. A jet holds its
  thrust much higher. The Arrow has no extra lapse. This is not a 1991 chart.
- [x] v0.5.11 A jet's throttle spools at about a third of a prop's rate. Keys,
  gamepad triggers, and a throttle lever all follow that. The Arrow is
  unchanged. This is not a 1991 engine model.
- [x] v0.5.10 Jets burn fuel 2.4 times faster than props. The nose-camera fuel
  needle and the low-fuel lamp follow that. An empty tank still forces the
  throttle closed. The Arrow's burn is unchanged.
- [x] v0.5.8 Bank limit follows roll authority. A Mustang or Fw 190 can hold a
  steeper bank than an F-4, and it changes heading more in the same pull.
  The numbers are this program's stand-ins, not the 1991 turn-rate table.
- [x] v0.5.7 The roll stick holds a bank, up to about 70 degrees, and the tilted
  lift turns the flight path. Centered, the wings return to level. This is
  not an aileron-rate model and not a per-type turn rate from the 1991 tables.
- [x] v0.5.1 The six flyable types have distinct sandbox models (weight, stall
  speed, top speed, roll) from rounded published public figures. The
  mission-list builder flies the era pair. An install's `.FMD` still replaces
  those numbers on a historic mission. This is not the 1991 integrator.
- [x] v0.4.0 Nose-camera round gauges are live: airspeed, two-hand altimeter,
  compass card, attitude, turn-and-slip, vertical speed, RPM from throttle,
  G, fuel, ammo, and warning lamps. Faces are original and era-styled.
  Classic look (L) still removes them.

## Original-art view, beside the milestones

This is not a substitute for decoding the 1991 pictures. It is original
drawing, on by default, with L (or `--classic`) for the flat field:

- A heightmapped field, blended ground color, a runway, hangars, a tower,
  and trees. The heights are procedural. They are not a map from the libraries.
- A sky dome with a sun, round clustered clouds, and altitude haze. T steps the clock.
- A nose-camera panel of round, era-styled instruments driven by the flight
  model. Not the original cockpit bitmaps. K hides the text HUD.
- Hit sparks, smoke, fire trails, debris, an explosion, a damage mark, and a
  floating damage number. Modern guns add a star muzzle flash. A modern hit
  throws round sparks and a round smoke puff. A damaged modern bandit leaves
  a round fire trail. A modern kill adds a round fireball with a hot core.
  A modern jet at high throttle draws a longer exhaust with shock diamonds.

Screenshots: [terrain-day.png](terrain-day.png), [terrain-dusk.png](terrain-dusk.png),
[terrain-night.png](terrain-night.png), [cockpit.png](cockpit.png),
[combat.png](combat.png), [classic.png](classic.png).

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

## Milestone 7 — the rest of the missions

Milestone 2 flies one catalog mission and wins it by destroying the bandit.
What remains is the original win bytecode, the mission list as a menu, the
builder, and campaign mode, which the original gates behind a command-line
switch and a safe landing.

## Milestone 8 — cockpit, sound, film

Cockpit bitmaps in the 3D view, the original speech as audio rather than as
subtitle placeholders, and a record/replay buffer. The original's "film"
view, including the outside cube, is part of replay rather than a separate
product.

## Already in place, and meant to stay

- The window is resizable and uses the display's real pixel size, so HD and
  widescreen are the default rather than a patch.
- Keyboard and gamepad both drive the same pilot axes.
- Aircraft performance is a JSON file when no install is present, and a
  reading of `.FMD` / `.FME` when one is. Later missions and liveries should
  stay files, so a mod is a folder, not a fork.
- Original game bytes are read from a folder the player chooses and are never
  part of the build.

## Optional modern track

These are welcome only when they do not block the milestones above, and only
as options:

- Higher-detail terrain in place of the flat checker, with the flat field
  kept as the authentic look. The first of this is in: procedural hills,
  original gauges, and combat effects, with L for the checker. Decoded
  bitmaps are still the milestone, not this track.
- AI-upscaled menu and cockpit art, off unless asked, with the decoded pixels
  still on disk in the runtime cache (and that cache gitignored).
- A second graphics backend behind the current OpenGL 3.3 path if a machine
  needs it. Vulkan is not a milestone.

## How far this is from the campaign

With an install, one easy historic mission can be flown and won by shooting
down its bandit, in an aircraft sized from that install's flight files.
Without an install, the Arrow and the range drill still work.

Still ahead: every other mission's real win condition, the opponent class
table in `YEAGER.EXE`, missiles, damage that changes the way the aircraft
flies, wingmen, ground targets, cockpits, and speech. Full campaign parity
remains the size of a small flight game.

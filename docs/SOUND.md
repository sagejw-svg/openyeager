# Sound

Open Yeager synthesizes its own audio. Nothing in this repository is a
recording from Chuck Yeager's Air Combat.

## What you hear

SDL3 opens a stereo float stream at 48000 Hz. The device callback mixes
from the latest flight state. One-shot flags (gun, hit, explosion, missile,
click) stay latched until that callback consumes them, so a full queue does
not drop the shot. Samples pass a one-pole DC blocker and a tanh limiter.
Linux builds enable the ALSA, PulseAudio, and PipeWire backends.

Each tone has its own phase accumulator. A prop is a crank fundamental, a
V-12 firing rate (`rpm * 6`), a four-blade pass (`rpm * 4`), and an exhaust
crackle. Throttle and G change the load. Chopping the throttle pops. A jet
is a low-passed roar plus compressor and turbine whines on separate phases,
with spool lag. Above 82 percent throttle the afterburner adds a low rumble,
a crackle, and a heavier roar. Wind is
band-passed noise scaled with airspeed squared, plus angle-of-attack buffet
and a stall rumble. The nose cockpit low-passes that bed; chase view leaves
it brighter.

Guns are a transient per round: about 13 per second for the .50 cal battery,
with a short high crack, and about 8 per second for a cannon, with a lower
thump that lasts a little longer. A hit on the bandit is a short
ping. An explosion is a crack plus a low boom, quieter and later with
distance. Another airplane is panned and Doppler-shifted from its bearing
and closing speed. The warning tone is a fixed 880 Hz beep. A menu click is
a short 1.8 kHz tick. None of this is a sample from the 1991 game.

| Sound | What drives it |
| --- | --- |
| Engine | A prop is crank, firing, and blade-pass. A jet is roar plus two whines. Past about 82 percent throttle the jet adds an afterburner rumble. |
| Wind | Band-passed noise grows with airspeed squared, G, and angle of attack. |
| Guns | One transient per round. Machine guns crack about 13/s. Cannon rounds thump about 8/s. |
| Hit | A thud when you are hit, and a ping when your rounds hit the bandit. |
| Explosion | A crack plus a low boom, delayed and quieter with distance. |
| Stall | Extra rumble while the flight model reports a stall. |
| Warning tone | A fixed 880 Hz beep while G, fuel, or ammo is past its lamp. |
| Click | A short tick when the stick menu opens or closes. |

Fuel burns slowly with throttle. An empty tank forces throttle to zero, so the
engine note drops with it.

## Keys

| Key | Action |
| --- | --- |
| F6 | Master volume down |
| F7 | Master volume up |
| F8 | Mute and unmute |

Effects share the effects level, which starts at 0.8. Master starts at 0.8.
Mute zeros the stream without stopping the device. If the machine has no audio
device, the game keeps flying and says so.

## What is in the DOS libraries

Public descriptions of the 1991 DOS build, including the MIT cyac.net port's
format notes, say the library sound is not a pile of WAV or VOC samples.

- Members named `.DRV` (AdLib and PC-speaker drivers among them) are a 16-byte
  container around executable code. The header is a size word, an entry
  offset, a far-return offset, and reserved bytes. The body is a dispatcher
  and a 16-slot table of near pointers, one per even command code from 0x00
  through 0x1E. The game starts tones, ticks a sequencer, and plays `.SNG`
  music by calling that code. This program does not execute it.
- `.SNG` is sequenced music for that driver, not PCM.
- Continuous engine-like tones are parameters the driver updates while you
  fly. Stall, weapons, and a missile-lock tone are separate cues. The exact
  tone bytes live in the driver body.

Because playback would mean running that code, or shipping a reimplementation
of the AdLib instrument set taken from it, Open Yeager does not play the
user's library sounds. Pointing `--data` at a DOS folder still does not copy
those bytes into the build. A future decoder would have to be a clean
synthesis with its own instruments, checked against behavior, not a dump of
the driver.

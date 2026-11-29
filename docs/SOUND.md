# Sound

Open Yeager synthesizes its own audio. Nothing in this repository is a
recording from Chuck Yeager's Air Combat.

## What you hear

SDL3 opens one mono float stream at 22050 Hz. A software mixer fills it.

| Sound | What drives it |
| --- | --- |
| Engine | World War II is a prop pulse. Korea and Vietnam are a jet whine. Pitch follows throttle and airspeed. |
| Wind | Noise grows with indicated airspeed. |
| Guns | A short noise burst. Prop guns are longer and lower. Jet guns are shorter. |
| Hit | A thump when your airplane takes damage. |
| Explosion | Noise burst when a target is destroyed. |
| Stall horn | While the flight model reports a stall. |
| Warning tone | While G, fuel, or ammo is past its lamp threshold. |
| Click | Reserved for UI; the mixer accepts the flag. |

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

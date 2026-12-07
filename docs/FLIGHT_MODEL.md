# Flight model

The Arrow is a sandbox aircraft. Its numbers live in `data/aircraft/arrow.json`
and were chosen so a light fighter is flyable with a keyboard. They are not
measurements from Chuck Yeager's Air Combat, and they will be replaced when
the original aircraft tables can be read.

## State

World axes are X north, Y up, Z east. The body frame is X forward, Y up, Z right.
The orientation quaternion rotates body vectors into the world.

Angular velocity is right-handed in the body frame:

| Component | Positive direction |
| --- | --- |
| X | Right wing down |
| Y | Nose left |
| Z | Nose up |

The pilot's pitch and roll match that frame. Rudder is negated, so a positive
yaw command still means nose right. Keyboard `S` and a gamepad stick pulled
back are positive pitch.

## Forces

Standard sea-level density falls off as `exp(-altitude / 8500)`.

- Angle of attack is `atan2(-bodyVelocity.y, bodyVelocity.x)`.
- Sideslip is `atan2(bodyVelocity.z, hypot(bodyVelocity.x, bodyVelocity.y))`.
- Lift coefficient is `cl_per_rad * alpha` until `stall_alpha_deg`, then it
  fades toward a fraction of the stall value.
- Drag coefficient is `cd0 + induced_drag_k * CL^2`.
- Lift is perpendicular to the velocity, on the side of the body-up axis.
- Drag opposes velocity. Thrust is along the nose. Gravity is constant.
- Indicated airspeed is true airspeed times `sqrt(rho / 1.225)`.

There is no Mach model. Speed is hard-capped at 420 m/s so a bad edit cannot
run away. That cap is a safety rail, not a performance number from the game.

## Moments

Control accelerations scale with dynamic pressure, with a floor so the stick
still does something at low speed. Each axis has a damping term. Pitch also
springs toward `alpha_trim_deg`, which is what holds the hands-off attitude.
Yaw springs toward zero sideslip. Dihedral rolls against sideslip. The roll
stick sets a bank. Full deflection on the Arrow is about 67 degrees. A plane
with more roll authority may bank up to about 76 degrees, and a heavy one
with less authority is held nearer 45. The tilted lift turns the flight path.
Centered, the wings roll back to level. It is still not a turn-rate table
from 1991, and it is not an aileron-rate model.

The ground is the plane `y = 0`. The origin is held at `gear_height_m`,
downward speed is cancelled, and rolling resistance slows the horizontal
velocity. There is no runway friction model beyond that, and no gear animation.

## Integration

Semi-implicit Euler at 120 Hz in normal play, 60 Hz while a screenshot frame
is being stepped so a capture does not depend on the display refresh. If the
state ever becomes non-finite the flight is put back on the start condition.

## Start

The Arrow starts airborne, north of nothing in particular, headed north at
about 150 m/s and 220 m, with the throttle near the hands-off cruise. The
field under it (checker terrain, a straight strip, a tower, a hangar) is
original scenery so there is a scale reference. It is not a mission map.

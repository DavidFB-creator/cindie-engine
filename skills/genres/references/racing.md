# Racing

**The loop:** go faster than you should, and get away with it.

## Made with

- The track is a line of points: `curve_cubic()` for drawing it, and the nearest point to know how much is done.
- `camera_follow()`, looking ahead of the car, and further the faster it goes; with `zoom`, a bit further away.
- `draw_stroke()` for the marks of the wheels, `particles.h` for the smoke.

## First numbers

| | Start from |
|---|---|
| the speed sideways that is lost in a second | 90 % gripping, 40 % sliding |
| a lap | 25 to 40 s |
| the others | go as fast as the player, a bit more if they are behind and a bit less if they are ahead |

They are where to start: change them while you play.

## What goes wrong nearly always

- Turning when stopped: how much it turns depends on how fast it goes.
- Hitting a wall stops the car dead. Let it slide along it, and lose a third.
- Going fast does not look fast: lines that go by, the camera behind, and a sound that goes up.

## The smallest one that is already fun

A circuit, a car and the best time, with a ghost that does your best lap.

Also: `game-feel`.

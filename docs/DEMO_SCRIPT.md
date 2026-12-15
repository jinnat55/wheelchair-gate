# Demo video script (target under 3 minutes, with voiceover)

Generated from `tools/video_script.json`. Rebuild the video with `python3 tools/make_video.py out.mp4`.

## 1. intro (card)

> Power wheelchair controllers must never move the chair when the user has not asked it to. Wheelchair Gate is a small safety layer, built on QNX 8.0, that enforces that rule even when other software misbehaves.

## 2. problem (card)

> In 2025 the FDA classified a recall of wheelchair joystick controllers as Class I, its most serious level. Timing variations between software tasks could make the controller skip its power-up neutral check, so the chair could move on its own.

## 3. arch (card)

> The idea is separation. Safety logic lives in its own process. It sends the motor process a permit that expires after fifty milliseconds. Without a fresh permit, the motor output is zero. A supervisor restarts the safety process if it dies.

## 4. s1 (dashboard scenario S1)

> Scenario one. The stick is pushed forward at power-up. On the left, a conventional single process design with its neutral check skipped drives straight into the wall. On the right, the gate stays blocked until the stick returns to neutral and stays there for half a second.

## 5. s2 (dashboard scenario S2)

> Scenario two. The safety process is killed while driving. Its permit expires within fifty milliseconds and the motor output drops to zero. When the supervisor restarts it, the stick is still forward, so it stays blocked.

## 6. s3 (dashboard scenario S3)

> Scenario three. A buggy client sends garbage: a value out of range, and not a number. The gate rejects both, even though a permit is active.

## 7. s4 (dashboard scenario S4)

> Scenario four. The joystick service stops updating. The conventional design keeps the last command and drives into the wall. The gate sees stale data after one hundred milliseconds, goes to fault, and stops the motor.

## 8. qnx (card)

> Every part of this relies on QNX. Message passing keeps the processes isolated. Every send has a timeout. Timer pulses drive the control loop, a resource manager exposes the live state as a file, and fixed priorities keep the safety path ahead of everything else.

## 9. honest (card)

> To be clear: the joystick and motor are simulated, this is not a certified medical device, and we publish pass or fail results, not performance benchmarks. The code is open source, with a codelab so you can run it yourself.

## 10. outro (card)

> Wheelchair Gate. Safety that does not depend on every other process behaving.

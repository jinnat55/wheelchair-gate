# Devpost submission text

**Project name:** Wheelchair Gate
**Tagline:** A QNX safety gate that keeps a power wheelchair from moving unless its joystick input is checked, fresh and sane.
**Category:** Robotics & Medical
**Repo:** https://github.com/jinnat55/wheelchair-gate (MIT license)

## Inspiration
In 2025 the FDA classified a recall of power wheelchair joystick controllers as Class I. Devices with
firmware 2.3 or lower could skip the power-up neutral check because of timing variations between software
tasks, and the chair could move on its own. We wanted to show a design where one late or crashed task cannot do that.

## What it does
Wheelchair Gate separates the safety decision from the motor. `wc_safety` runs a state machine
(BOOT, CHECK, ARMED, BLOCKED, FAULT) and sends `wc_motor` a permit that expires after 50 ms. `wc_motor` outputs
zero without a fresh permit and rejects NaN or out-of-range commands. A supervisor restarts the safety process;
it restarts in BOOT, so the stick must be neutral again. Four scenarios are exercised: power-up with the stick
pushed, safety process killed, garbage commands, joystick service stopped.

## How we built it (where QNX is used)
Processes communicate with QNX message passing (`name_attach`, `MsgSend`, `MsgReceive`, `MsgReply`); every send is
bounded with `TimerTimeout`; the control loops run on `SIGEV_PULSE` timers; `wc_motor` is also a resource manager
exposing `/dev/wc/state`; priorities use `SCHED_FIFO`; `wc_super` uses `posix_spawn`. The decision logic is portable C
with unit tests and is linked unchanged into the QNX programs. A three.js dashboard replays the logged run.

## Challenges
Keeping the safety path simple and isolated, and being honest about what is simulated.

## Accomplishments
A complete, reproducible codelab; a gate whose failure mode is "motor off"; scenarios with pass/fail evidence.

## What we learned
Process isolation and bounded message waits make "fail to safe" a design property, not a hope.

## What's next
Real joystick and CAN hardware, a hardware watchdog as an independent second layer, formal review of the state machine.

## Built with
QNX 8.0, C, QNX message passing, resource managers, three.js.

## Notes for judges
Joystick and motor are simulated. Not a medical device. No performance benchmarks are published (QNX license).
AI coding assistants were used in development.

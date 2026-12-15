# Codelab: build a safety gate on QNX 8.0

You will build and run a small QNX system in which a safety process decides whether a (simulated)
wheelchair motor may move, and watch it handle four faults. Time: about 45 minutes once QNX is installed.

You need: QNX SDP 8.0 (free non-commercial license from https://qnx.com/getqnx), a QNX 8.0 target
(QEMU or VirtualBox image from the "QNX SDP 8.0 Quick Start Target Image"), and this repository.

## 1. Understand the split (5 min)

Open `core/wc_core.h`. Three small pieces, no OS calls:

- `wc_safety_*`: the state machine that decides *whether movement is allowed*.
- `wc_gate_*`: the only code that produces motor output; it needs a fresh permit.
- `wc_naive_*`: a modelled single-process design used for comparison.

**Checkpoint:** which state does the machine enter if the stick is out of neutral at power-up? (`WC_BLOCKED`)

## 2. Test the logic on your own computer (5 min)

```
make -C core test
```
Expected last line: `core tests: all passed`.

## 3. Read the QNX layer (10 min)

- `qnx/wc_proto.h`: message types start above `_IO_MAX`; `wc_send_timeout()` wraps `TimerTimeout` so no send blocks forever; `wc_start_tick()` creates a periodic pulse.
- `qnx/wc_safety.c`: each 10 ms pulse it reads the joystick, runs the state machine, and sends a permit.
- `qnx/wc_motor.c`: `MsgReceive` loop handling permits, drive commands and timer pulses; a second thread is a resource manager at `/dev/wc/state`.
- `qnx/wc_super.c`: `posix_spawn` + `waitpid` restart loop.

**Checkpoint:** why does the motor still stop if `wc_safety` is killed? (The permit lives 50 ms and the 10 ms pulse zeroes the output when it expires.)

## 4. Build for QNX (5 min)

Source the SDP environment, then `scripts/build_qnx.sh` (Linux/WSL) or `scripts\build.bat` (Windows).
You should get seven binaries in `qnx/bin`.

## 5. Run on the QNX target (10 min)

Copy `qnx/bin/*` and `scripts/run_scenarios.sh` to the target (for example with `scp`), then:

```
sh run_scenarios.sh
cat /dev/wc/state
```

Typical state output: `state=ARMED permit=1 out_fwd=0.00 ...`. The script writes `/tmp/wc_run.jsonl`.

## 6. Watch the result (5 min)

Copy `/tmp/wc_run.jsonl` back, then:

```
python3 tools/jsonl2js.py wc_run.jsonl web/data/qnx_run.js
cd web && python3 -m http.server
```
Open http://localhost:8000. The badge must say **REAL QNX 8.0 RUN**.

## 7. Try your own fault (optional)

Add a scenario to `scripts/run_scenarios.sh`, for example killing `wc_motor` and checking that `wc_drive` recovers
through `name_open` retries. Use only pass/fail observations; QNX's license forbids publishing performance comparisons.

## Troubleshooting

- `qcc: command not found`: you did not source `qnxsdp-env.sh` / `qnxsdp-env.bat` in this shell.
- `name_attach` fails: the name service (`/dev/name/local`) is not running on the target; start `nameserver` or use the standard image.
- `could not set SCHED_FIFO`: harmless unless you run as root; priorities then fall back to defaults.
- `/dev/wc/state` missing: run `wc_motor` as root so it can register the path.

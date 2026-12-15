#!/bin/sh
# Runs the four scenarios on the QNX 8.0 guest and writes /tmp/wc_run.jsonl.
# Usage (inside QNX, from the directory holding the binaries):  sh run_scenarios.sh
# Everything is simulated: the "joystick" and "motor" are processes, no hardware.
export WC_LOG=/tmp/wc_run.jsonl
rm -f $WC_LOG
B=${1:-.}
J="$B/wc_joy"; S="$B/wc_safety"; D="$B/wc_drive"; M="$B/wc_motor"; N="$B/wc_naive"; C="$B/wc_ctl"; U="$B/wc_super"

stopall() { slay -f wc_super wc_safety wc_drive wc_motor wc_naive wc_joy >/dev/null 2>&1; sleep 1; }

start_gated() {
  $J & sleep 1
  $C joy "$1" "$2"
  $M & sleep 1
  $U $S & sleep 1
  $D & sleep 1
}

echo "== uname"; uname -a | tee -a /tmp/wc_uname.txt

# ---- S1: power-up with the stick pushed forward --------------------------
stopall
$C mark S1 naive "Power-up with the stick pushed forward"
$J & sleep 1; $C joy 0 0.8
$N --skip-check & sleep 3
$C joy 0 0; sleep 1; $C joy 0 0.6; sleep 2
stopall

$C mark S1 gated "Power-up with the stick pushed forward"
start_gated 0 0.8
sleep 3                      # stick still forward: must stay blocked
$C joy 0 0; sleep 1.5        # neutral: needs 500 ms to arm
$C joy 0 0.6; sleep 2
stopall

# ---- S2: the safety process dies while driving -------------------------
$C mark S2 gated "The safety process dies while driving"
start_gated 0 0
sleep 1.5; $C joy 0 0.6; sleep 1.5
slay -f wc_super >/dev/null 2>&1; slay -f wc_safety >/dev/null 2>&1   # kill both: no restart yet
sleep 1.5
$U $S & sleep 2              # supervisor back: stick still forward -> BLOCKED
$C joy 0 0; sleep 1.5
stopall

# ---- S3: bad commands ------------------------------------------------------
$C mark S3 gated "Garbage commands from a buggy client"
start_gated 0 0
sleep 1.5; $C joy 0 0.5; sleep 1
$C rawdrive 5 0; $C rawdrive nan 0; $C rawdrive -3 2
sleep 1
stopall

# ---- S4: joystick service stops updating ------------------------------------
$C mark S4 naive "The joystick service stops updating"
$J & sleep 1; $C joy 0 0
$N & sleep 1; $C joy 0 0.5; sleep 1.5
slay -f wc_joy >/dev/null 2>&1
wc_log_fault() { echo "{\"t\":0,\"src\":\"ctl\",\"ev\":\"fault\",\"st\":\"-\",\"jy\":0.5,\"oy\":0.5,\"permit\":1,\"note\":\"joystick service killed\"}" >> $WC_LOG; }
wc_log_fault
sleep 3
stopall

$C mark S4 gated "The joystick service stops updating"
start_gated 0 0
sleep 1.5; $C joy 0 0.5; sleep 1.5
slay -f wc_joy >/dev/null 2>&1
wc_log_fault
sleep 3
stopall

echo "== state device (should show last state)"; cat /dev/wc/state 2>/dev/null
echo "== done: $(wc -l < $WC_LOG) log lines in $WC_LOG"

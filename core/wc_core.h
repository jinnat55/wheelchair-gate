/*
 * wc_core.h - portable decision logic of the Wheelchair Gate.
 *
 * Pure C, no OS calls. The same code is linked into the QNX 8.0 programs
 * (qnx/) and into the host-side unit tests and simulation (core/, sim/).
 */
#ifndef WC_CORE_H
#define WC_CORE_H

#include <stdint.h>

#define WC_NEUTRAL_BAND     0.08f          /* |x|,|y| below this = neutral        */
#define WC_NEUTRAL_HOLD_NS  500000000ULL   /* neutral must be held 500 ms to arm */
#define WC_STALE_NS         100000000ULL   /* joystick data older than 100 ms    */
#define WC_PERMIT_TTL_NS    50000000ULL    /* a permit lives 50 ms unless renewed*/

typedef enum { WC_BOOT = 0, WC_CHECK, WC_ARMED, WC_BLOCKED, WC_FAULT } wc_state_t;
const char *wc_state_name(wc_state_t s);

typedef struct {
    float    x, y;      /* x = turn, y = forward, both in [-1, 1]              */
    uint64_t ts_ns;     /* time of the last good sample                        */
    int      valid;     /* 0 until the first good sample has been seen         */
} wc_joy_t;

/* ---- safety state machine: decides whether movement is allowed ---------- */
typedef struct {
    wc_state_t st;
    uint64_t   neutral_since;
} wc_safety_t;

void wc_safety_init(wc_safety_t *s);
/* Returns 1 if movement may be permitted right now, 0 otherwise. */
int  wc_safety_step(wc_safety_t *s, uint64_t now_ns, const wc_joy_t *j);

/* ---- gate: the only path to the motor ----------------------------------- */
typedef enum { WC_OK = 0, WC_REJ_NOPERMIT, WC_REJ_RANGE, WC_REJ_NAN } wc_rej_t;
const char *wc_rej_name(wc_rej_t r);

typedef struct { uint64_t permit_until_ns; } wc_gate_t;
void     wc_gate_init(wc_gate_t *g);
void     wc_gate_permit(wc_gate_t *g, uint64_t now_ns, int permit);
int      wc_gate_permit_active(const wc_gate_t *g, uint64_t now_ns);
/* Fills out_f/out_t. Rejected commands produce 0/0. */
wc_rej_t wc_gate_filter(const wc_gate_t *g, uint64_t now_ns,
                        float cmd_f, float cmd_t, float *out_f, float *out_t);

/* ---- baseline used for comparison: single-process design ----------------
 * Joystick goes straight to the motor. The power-up neutral check is a
 * separate task; skip_check models the failure class in which task timing
 * causes that check to be skipped. There is no staleness check: if the
 * joystick stops updating, the last command is held.                        */
typedef struct {
    int   skip_check;
    int   checked;      /* 1 once a neutral sample was seen (or check skipped) */
    float last_f, last_t;
} wc_naive_t;

void wc_naive_init(wc_naive_t *n, int skip_check);
/* j may be NULL when the joystick could not be read. */
void wc_naive_step(wc_naive_t *n, const wc_joy_t *j, float *out_f, float *out_t);

int  wc_is_neutral(const wc_joy_t *j);

#endif

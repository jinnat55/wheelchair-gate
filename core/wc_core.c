#include "wc_core.h"
#include <math.h>
#include <stddef.h>

const char *wc_state_name(wc_state_t s)
{
    switch (s) {
    case WC_BOOT:    return "BOOT";
    case WC_CHECK:   return "CHECK";
    case WC_ARMED:   return "ARMED";
    case WC_BLOCKED: return "BLOCKED";
    case WC_FAULT:   return "FAULT";
    }
    return "?";
}

const char *wc_rej_name(wc_rej_t r)
{
    switch (r) {
    case WC_OK:           return "ok";
    case WC_REJ_NOPERMIT: return "no-permit";
    case WC_REJ_RANGE:    return "out-of-range";
    case WC_REJ_NAN:      return "not-a-number";
    }
    return "?";
}

int wc_is_neutral(const wc_joy_t *j)
{
    return fabsf(j->x) <= WC_NEUTRAL_BAND && fabsf(j->y) <= WC_NEUTRAL_BAND;
}

/* ------------------------------------------------------------------ safety */
void wc_safety_init(wc_safety_t *s)
{
    s->st = WC_BOOT;
    s->neutral_since = 0;
}

int wc_safety_step(wc_safety_t *s, uint64_t now, const wc_joy_t *j)
{
    if (!j->valid) {                       /* never heard from the joystick */
        s->st = WC_BOOT;
        return 0;
    }

    int stale = (now - j->ts_ns) > WC_STALE_NS;

    switch (s->st) {
    case WC_BOOT:
        if (stale) break;
        if (wc_is_neutral(j)) { s->st = WC_CHECK; s->neutral_since = now; }
        else                  { s->st = WC_BLOCKED; }   /* out of neutral at power-up */
        break;

    case WC_CHECK:
        if (stale)                      s->st = WC_FAULT;
        else if (!wc_is_neutral(j))     s->st = WC_BLOCKED;
        else if (now - s->neutral_since >= WC_NEUTRAL_HOLD_NS) s->st = WC_ARMED;
        break;

    case WC_ARMED:
        if (stale) s->st = WC_FAULT;
        break;

    case WC_BLOCKED:                        /* needs a fresh, neutral stick */
        if (stale) s->st = WC_FAULT;
        else if (wc_is_neutral(j)) { s->st = WC_CHECK; s->neutral_since = now; }
        break;

    case WC_FAULT:
        if (!stale) {                       /* data is back: check neutral again */
            if (wc_is_neutral(j)) { s->st = WC_CHECK; s->neutral_since = now; }
            else                  { s->st = WC_BLOCKED; }
        }
        break;
    }
    return s->st == WC_ARMED;
}

/* -------------------------------------------------------------------- gate */
void wc_gate_init(wc_gate_t *g) { g->permit_until_ns = 0; }

void wc_gate_permit(wc_gate_t *g, uint64_t now, int permit)
{
    g->permit_until_ns = permit ? now + WC_PERMIT_TTL_NS : 0;
}

int wc_gate_permit_active(const wc_gate_t *g, uint64_t now)
{
    return now < g->permit_until_ns;
}

wc_rej_t wc_gate_filter(const wc_gate_t *g, uint64_t now,
                        float cmd_f, float cmd_t, float *out_f, float *out_t)
{
    *out_f = 0.0f;
    *out_t = 0.0f;
    if (!isfinite(cmd_f) || !isfinite(cmd_t)) return WC_REJ_NAN;
    if (fabsf(cmd_f) > 1.0f || fabsf(cmd_t) > 1.0f) return WC_REJ_RANGE;
    if (!wc_gate_permit_active(g, now)) return WC_REJ_NOPERMIT;
    *out_f = cmd_f;
    *out_t = cmd_t;
    return WC_OK;
}

/* ------------------------------------------------------------------- naive */
void wc_naive_init(wc_naive_t *n, int skip_check)
{
    n->skip_check = skip_check;
    n->checked = skip_check ? 1 : 0;
    n->last_f = n->last_t = 0.0f;
}

void wc_naive_step(wc_naive_t *n, const wc_joy_t *j, float *out_f, float *out_t)
{
    if (j != NULL) {
        if (!n->checked && wc_is_neutral(j)) n->checked = 1;
        if (n->checked) { n->last_f = j->y; n->last_t = j->x; }
        else            { n->last_f = 0.0f; n->last_t = 0.0f; }
    }
    /* j == NULL: joystick unreadable, last command is held (no staleness check) */
    *out_f = n->last_f;
    *out_t = n->last_t;
}

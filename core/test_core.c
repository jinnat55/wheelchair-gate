/* Host unit tests for the portable core. Build: make -C core test */
#include "wc_core.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

#define MS 1000000ULL

static wc_joy_t joy(float x, float y, uint64_t ts) {
    wc_joy_t j = { x, y, ts, 1 };
    return j;
}

int main(void)
{
    wc_safety_t s; wc_gate_t g; float of, ot;

    /* 1. power-up with stick deflected: never armed, never permits */
    wc_safety_init(&s);
    for (uint64_t t = 0; t < 3000 * MS; t += 10 * MS) {
        wc_joy_t j = joy(0.0f, 0.8f, t);
        assert(wc_safety_step(&s, t, &j) == 0);
    }
    assert(s.st == WC_BLOCKED);

    /* 2. stick returned to neutral: needs 500 ms before arming */
    uint64_t t0 = 3000 * MS, t;
    int armed_at = -1;
    for (t = t0; t < t0 + 1000 * MS; t += 10 * MS) {
        wc_joy_t j = joy(0.0f, 0.0f, t);
        if (wc_safety_step(&s, t, &j) && armed_at < 0) armed_at = (int)((t - t0) / MS);
    }
    assert(armed_at >= 500 && armed_at <= 520);

    /* 3. armed: normal driving passes through the gate */
    wc_gate_init(&g);
    wc_gate_permit(&g, t, 1);
    assert(wc_gate_filter(&g, t, 0.6f, 0.1f, &of, &ot) == WC_OK);
    assert(fabsf(of - 0.6f) < 1e-6f && fabsf(ot - 0.1f) < 1e-6f);

    /* 4. permit expires by itself (safety process died) */
    assert(wc_gate_filter(&g, t + WC_PERMIT_TTL_NS + 1, 0.6f, 0, &of, &ot) == WC_REJ_NOPERMIT);
    assert(of == 0.0f && ot == 0.0f);

    /* 5. bad commands are rejected even with a permit */
    wc_gate_permit(&g, t, 1);
    assert(wc_gate_filter(&g, t, NAN, 0, &of, &ot) == WC_REJ_NAN);
    assert(wc_gate_filter(&g, t, 5.0f, 0, &of, &ot) == WC_REJ_RANGE);
    assert(of == 0.0f);

    /* 6. joystick data goes stale while armed -> FAULT, permit revoked */
    {
        wc_joy_t j = joy(0.0f, 0.4f, t);               /* last good sample */
        assert(wc_safety_step(&s, t + 50 * MS, &j) == 1);
        assert(wc_safety_step(&s, t + 150 * MS, &j) == 0);
        assert(s.st == WC_FAULT);
        /* data returns with stick deflected: BLOCKED, not armed */
        wc_joy_t k = joy(0.0f, 0.4f, t + 200 * MS);
        assert(wc_safety_step(&s, t + 200 * MS, &k) == 0);
        assert(s.st == WC_BLOCKED);
    }

    /* 7. gate revoke is immediate */
    wc_gate_permit(&g, t, 1);
    wc_gate_permit(&g, t, 0);
    assert(wc_gate_filter(&g, t, 0.5f, 0, &of, &ot) == WC_REJ_NOPERMIT);

    /* 8. baseline: with the check skipped, a deflected stick moves at power-up */
    wc_naive_t n; wc_joy_t j = joy(0, 0.8f, 0);
    wc_naive_init(&n, 1);
    wc_naive_step(&n, &j, &of, &ot);
    assert(of > 0.79f);
    /* baseline without the fault blocks it */
    wc_naive_init(&n, 0);
    wc_naive_step(&n, &j, &of, &ot);
    assert(of == 0.0f);
    /* baseline holds the last command when the joystick vanishes */
    wc_naive_init(&n, 1);
    wc_naive_step(&n, &j, &of, &ot);
    wc_naive_step(&n, NULL, &of, &ot);
    assert(of > 0.79f);

    printf("core tests: all passed\n");
    return 0;
}

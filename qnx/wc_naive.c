/*
 * wc_naive - baseline for comparison: ONE process that reads the joystick and
 * drives the (simulated) motor directly, with no separate safety process, no
 * permit and no staleness check.
 *
 *   wc_naive            correct power-up neutral check
 *   wc_naive --skip-check   models a timing fault in which the neutral check is
 *                           skipped (the failure class described in a 2025 FDA
 *                           Class I recall notice for wheelchair joysticks).
 *
 * This is a modelled conventional design, not a claim about any vendor's code.
 * It talks to wc_joy and writes its own motor output to the same JSONL log.
 */
#include "wc_proto.h"

int main(int argc, char **argv)
{
    int skip = (argc > 1 && strcmp(argv[1], "--skip-check") == 0);
    int chid = ChannelCreate(0);
    if (chid < 0) { perror("wc_naive: ChannelCreate"); return 1; }
    if (wc_start_tick(chid, 10) != 0) { perror("wc_naive: timer"); return 1; }

    wc_naive_t n; wc_naive_init(&n, skip);
    int joy_coid = -1, tick = 0;
    printf("wc_naive: running (skip_check=%d)\n", skip);

    for (;;) {
        struct _pulse pulse;
        if (MsgReceivePulse(chid, &pulse, sizeof pulse, NULL) < 0) continue;
        if (pulse.code != WC_PULSE_TICK) continue;

        wc_joy_t j = { 0, 0, 0, 0 };
        int have = 0;
        if (joy_coid < 0) joy_coid = name_open(WC_NAME_JOY, 0);
        if (joy_coid >= 0) {
            wc_joy_get_t req = { WC_M_JOY_GET };
            wc_joy_rep_t rep;
            if (wc_send_timeout(joy_coid, &req, sizeof req, &rep, sizeof rep, 20) >= 0) {
                j.x = rep.x; j.y = rep.y; j.ts_ns = wc_now_ns(); j.valid = 1; have = 1;
            } else { name_close(joy_coid); joy_coid = -1; }
        }
        float of, ot;
        wc_naive_step(&n, have ? &j : NULL, &of, &ot);
        if (++tick % 5 == 0)
            wc_log("naive", "sample", "RUN", have ? j.y : n.last_f, of, of != 0.0f, "");
    }
}

/*
 * wc_safety - reads the joystick every 10 ms, runs the safety state machine
 * and tells the motor gate whether movement is permitted. It never touches
 * the motor itself. If this process dies, permits stop and the gate closes.
 */
#include "wc_proto.h"

static int open_or_neg(const char *name)
{
    return name_open(name, 0);      /* -1 if the server is not there */
}

int main(void)
{
    int chid = ChannelCreate(0);
    if (chid < 0) { perror("wc_safety: ChannelCreate"); return 1; }
    wc_set_prio(40);
    if (wc_start_tick(chid, 10) != 0) { perror("wc_safety: timer"); return 1; }

    int joy_coid = -1, motor_coid = -1;
    wc_safety_t s; wc_safety_init(&s);
    wc_joy_t joy = { 0, 0, 0, 0 };
    wc_state_t last = (wc_state_t)-1;
    printf("wc_safety: running\n");

    for (;;) {
        struct _pulse pulse;
        if (MsgReceivePulse(chid, &pulse, sizeof pulse, NULL) < 0) continue;
        if (pulse.code != WC_PULSE_TICK) continue;

        uint64_t now = wc_now_ns();

        /* 1. read the joystick (bounded wait) */
        if (joy_coid < 0) joy_coid = open_or_neg(WC_NAME_JOY);
        if (joy_coid >= 0) {
            wc_joy_get_t req = { WC_M_JOY_GET };
            wc_joy_rep_t rep;
            if (wc_send_timeout(joy_coid, &req, sizeof req, &rep, sizeof rep, 20) >= 0) {
                joy.x = rep.x; joy.y = rep.y; joy.ts_ns = now; joy.valid = 1;
            } else {
                name_close(joy_coid);          /* keep last sample; it will go stale */
                joy_coid = -1;
            }
        }

        /* 2. decide */
        int permit = wc_safety_step(&s, now, &joy);
        if (s.st != last) {
            wc_log("safety", "state", wc_state_name(s.st), joy.y, 0, permit, "state change");
            last = s.st;
        }

        /* 3. tell the gate */
        if (motor_coid < 0) motor_coid = open_or_neg(WC_NAME_MOTOR);
        if (motor_coid >= 0) {
            wc_permit_t p = { WC_M_PERMIT, (uint16_t)s.st, (uint16_t)permit, joy.x, joy.y };
            if (wc_send_timeout(motor_coid, &p, sizeof p, NULL, 0, 20) < 0) {
                name_close(motor_coid);
                motor_coid = -1;
            }
        }
    }
}

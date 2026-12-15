/*
 * wc_drive - the "user side" controller: every 20 ms it reads the joystick and
 * forwards it to the motor gate as a drive command. It is deliberately simple:
 * if the joystick service disappears it keeps sending the last command, which
 * is the kind of fault the gate must defend against.
 */
#include "wc_proto.h"

int main(void)
{
    int chid = ChannelCreate(0);
    if (chid < 0) { perror("wc_drive: ChannelCreate"); return 1; }
    wc_set_prio(20);
    if (wc_start_tick(chid, 20) != 0) { perror("wc_drive: timer"); return 1; }

    int joy_coid = -1, motor_coid = -1;
    float fwd = 0.0f, turn = 0.0f;
    printf("wc_drive: running\n");

    for (;;) {
        struct _pulse pulse;
        if (MsgReceivePulse(chid, &pulse, sizeof pulse, NULL) < 0) continue;
        if (pulse.code != WC_PULSE_TICK) continue;

        if (joy_coid < 0) joy_coid = name_open(WC_NAME_JOY, 0);
        if (joy_coid >= 0) {
            wc_joy_get_t req = { WC_M_JOY_GET };
            wc_joy_rep_t rep;
            if (wc_send_timeout(joy_coid, &req, sizeof req, &rep, sizeof rep, 20) >= 0) {
                fwd = rep.y; turn = rep.x;
            } else {
                name_close(joy_coid);
                joy_coid = -1;                 /* hold the last command */
            }
        }

        if (motor_coid < 0) motor_coid = name_open(WC_NAME_MOTOR, 0);
        if (motor_coid >= 0) {
            wc_drive_t d = { WC_M_DRIVE, fwd, turn };
            wc_drive_rep_t r;
            if (wc_send_timeout(motor_coid, &d, sizeof d, &r, sizeof r, 20) < 0) {
                name_close(motor_coid);
                motor_coid = -1;
            }
        }
    }
}

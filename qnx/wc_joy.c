/* wc_joy - simulated joystick service. Holds the stick position. */
#include "wc_proto.h"

int main(void)
{
    name_attach_t *att = name_attach(NULL, WC_NAME_JOY, 0);
    if (!att) { perror("wc_joy: name_attach"); return 1; }

    wc_set_prio(30);
    float x = 0.0f, y = 0.0f;
    wc_msg_t msg;
    printf("wc_joy: ready\n");

    for (;;) {
        int rcvid = MsgReceive(att->chid, &msg, sizeof msg, NULL);
        if (rcvid < 0) { if (errno == EINTR) continue; perror("wc_joy: MsgReceive"); continue; }
        if (rcvid == 0) continue;                       /* pulse (disconnect etc.) */

        switch (msg.type) {
        case WC_M_JOY_SET:
            x = msg.joy_set.x;
            y = msg.joy_set.y;
            MsgReply(rcvid, EOK, NULL, 0);
            break;
        case WC_M_JOY_GET: {
            wc_joy_rep_t rep = { x, y, wc_now_ns() };
            MsgReply(rcvid, EOK, &rep, sizeof rep);
            break;
        }
        default:
            MsgError(rcvid, ENOSYS);
        }
    }
}

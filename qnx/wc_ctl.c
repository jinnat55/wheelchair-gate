/*
 * wc_ctl - test tool.
 *   wc_ctl joy <x> <y>                    move the simulated stick
 *   wc_ctl rawdrive <fwd> <turn>          send a raw command to the gate (tests rejection)
 *   wc_ctl mark <scenario> <variant> <title>   write a scenario marker into the log
 *   wc_ctl fault <note>                   write a timestamped fault marker into the log
 */
#include "wc_proto.h"

int main(int argc, char **argv)
{
    if (argc >= 5 && strcmp(argv[1], "mark") == 0) {
        const char *path = getenv("WC_LOG");
        FILE *f = fopen(path ? path : "/tmp/wc_run.jsonl", "a");
        if (!f) { perror("wc_ctl: log"); return 1; }
        fprintf(f, "{\"ev\":\"scenario\",\"sc\":\"%s\",\"v\":\"%s\",\"title\":\"%s\",\"t\":%llu}\n",
                argv[2], argv[3], argv[4], (unsigned long long)(wc_now_ns() / 1000000ULL));
        fclose(f);
        return 0;
    }
    if (argc >= 3 && strcmp(argv[1], "fault") == 0) {      /* wc_ctl fault <note> : timestamped fault marker */
        wc_log("ctl", "fault", "-", 0, 0, 0, argv[2]);
        return 0;
    }
    if (argc >= 4 && strcmp(argv[1], "joy") == 0) {
        int c = name_open(WC_NAME_JOY, 0);
        if (c < 0) { perror("wc_ctl: wc_joy not running"); return 1; }
        wc_joy_set_t m = { WC_M_JOY_SET, (float)atof(argv[2]), (float)atof(argv[3]) };
        if (MsgSend(c, &m, sizeof m, NULL, 0) < 0) { perror("wc_ctl: send"); return 1; }
        return 0;
    }
    if (argc >= 4 && strcmp(argv[1], "rawdrive") == 0) {
        int c = name_open(WC_NAME_MOTOR, 0);
        if (c < 0) { perror("wc_ctl: wc_motor not running"); return 1; }
        float f = (strcmp(argv[2], "nan") == 0) ? (float)(0.0 / 0.0 * 0.0 + __builtin_nanf("")) : (float)atof(argv[2]);
        wc_drive_t d = { WC_M_DRIVE, f, (float)atof(argv[3]) };
        wc_drive_rep_t r;
        if (MsgSend(c, &d, sizeof d, &r, sizeof r) < 0) { perror("wc_ctl: send"); return 1; }
        printf("gate answered: %s  out_fwd=%.2f out_turn=%.2f\n",
               wc_rej_name((wc_rej_t)r.result), (double)r.out_f, (double)r.out_t);
        return 0;
    }
    fprintf(stderr, "usage: wc_ctl joy X Y | rawdrive FWD TURN | mark SC VARIANT TITLE\n");
    return 2;
}

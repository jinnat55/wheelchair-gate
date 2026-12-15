/*
 * wc_proto.h - message formats and small helpers shared by the QNX 8.0
 * programs of the Wheelchair Gate.
 *
 *   wc_joy     simulated joystick service   (name_attach "wc_joy")
 *   wc_safety  safety state machine         (client of wc_joy and wc_motor)
 *   wc_drive   forwards the stick to motor  (client of wc_joy and wc_motor)
 *   wc_motor   gate + simulated motor       (name_attach "wc_motor", /dev/wc/state)
 *   wc_super   restarts wc_safety if it dies
 *   wc_naive   single-process baseline for comparison
 *   wc_ctl     test tool: move the stick, send raw commands, write markers
 */
#ifndef WC_PROTO_H
#define WC_PROTO_H

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/iofunc.h>
#include <sys/dispatch.h>
#include <sys/neutrino.h>
#include <sys/netmgr.h>
#include "../core/wc_core.h"

#define WC_NAME_JOY   "wc_joy"
#define WC_NAME_MOTOR "wc_motor"
#define WC_PULSE_TICK (_PULSE_CODE_MINAVAIL + 1)

/* custom message types must be above _IO_MAX */
enum {
    WC_M_JOY_GET = _IO_MAX + 1,
    WC_M_JOY_SET,
    WC_M_PERMIT,
    WC_M_DRIVE
};

typedef struct { uint16_t type; float x, y; }                         wc_joy_set_t;
typedef struct { uint16_t type; }                                     wc_joy_get_t;
typedef struct { float x, y; uint64_t ts_ns; }                        wc_joy_rep_t;
typedef struct { uint16_t type; uint16_t state; uint16_t permit;
                 float jx, jy; }                                      wc_permit_t;
typedef struct { uint16_t type; float fwd, turn; }                    wc_drive_t;
typedef struct { int32_t result; float out_f, out_t; }                wc_drive_rep_t;

typedef union {
    uint16_t     type;
    wc_joy_set_t joy_set;
    wc_joy_get_t joy_get;
    wc_permit_t  permit;
    wc_drive_t   drive;
    struct _pulse pulse;
} wc_msg_t;

static inline uint64_t wc_now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
}

/* One JSON line per call, appended to $WC_LOG (default /tmp/wc_run.jsonl).
 * 'note' must not contain quotes or backslashes. */
static inline void wc_log(const char *src, const char *ev, const char *st,
                          float jy, float oy, int permit, const char *note)
{
    const char *path = getenv("WC_LOG");
    FILE *f = fopen(path ? path : "/tmp/wc_run.jsonl", "a");
    if (!f) return;
    if (jy != jy || jy > 1e6f || jy < -1e6f) jy = 0.0f;   /* keep the JSON valid for NaN/inf */
    if (oy != oy || oy > 1e6f || oy < -1e6f) oy = 0.0f;
    fprintf(f, "{\"t\":%llu,\"src\":\"%s\",\"ev\":\"%s\",\"st\":\"%s\","
               "\"jy\":%.3f,\"oy\":%.3f,\"permit\":%d,\"note\":\"%s\"}\n",
            (unsigned long long)(wc_now_ns() / 1000000ULL),
            src, ev, st, (double)jy, (double)oy, permit, note);
    fclose(f);
}

/* Try to raise to SCHED_FIFO; harmless if not permitted. */
static inline void wc_set_prio(int prio)
{
    struct sched_param sp;
    memset(&sp, 0, sizeof sp);
    sp.sched_priority = prio;
    if (pthread_setschedparam(pthread_self(), SCHED_FIFO, &sp) != 0)
        fprintf(stderr, "note: could not set SCHED_FIFO %d (continuing)\n", prio);
}

/* Bounded send: gives up after 'ms' milliseconds instead of blocking forever. */
static inline int wc_send_timeout(int coid, const void *smsg, int sbytes,
                                  void *rmsg, int rbytes, unsigned ms)
{
    uint64_t to = (uint64_t)ms * 1000000ULL;
    TimerTimeout(CLOCK_MONOTONIC, _NTO_TIMEOUT_SEND | _NTO_TIMEOUT_REPLY, NULL, &to, NULL);
    return MsgSend(coid, smsg, sbytes, rmsg, rbytes);
}

/* Start a periodic pulse on channel 'chid' every 'period_ms'. */
static inline int wc_start_tick(int chid, unsigned period_ms)
{
    struct sigevent ev;
    timer_t tid;
    struct itimerspec its;
    int coid = ConnectAttach(0, 0, chid, _NTO_SIDE_CHANNEL, 0);
    if (coid < 0) return -1;
    SIGEV_PULSE_INIT(&ev, coid, SIGEV_PULSE_PRIO_INHERIT, WC_PULSE_TICK, 0);
    if (timer_create(CLOCK_MONOTONIC, &ev, &tid) != 0) return -1;
    its.it_value.tv_sec = 0;
    its.it_value.tv_nsec = (long)period_ms * 1000000L;
    its.it_interval = its.it_value;
    return timer_settime(tid, 0, &its, NULL);
}

#endif

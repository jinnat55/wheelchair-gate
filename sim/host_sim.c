/*
 * host_sim.c - runs the portable core through the four scenarios in virtual
 * time on the host and writes JSON lines in the same format the QNX programs
 * write. This is NOT a QNX run: it only produces placeholder data so the
 * dashboard can be developed, and it is always labelled "host simulation".
 *
 * Build/run: make -C sim   (writes ../logs/host_sim.jsonl)
 */
#include "../core/wc_core.h"
#include <stdio.h>
#include <string.h>

#define MS 1000000ULL

static FILE *out;

static void mark(const char *sc, const char *v, const char *title)
{
    fprintf(out, "{\"ev\":\"scenario\",\"sc\":\"%s\",\"v\":\"%s\",\"title\":\"%s\"}\n", sc, v, title);
}

static void rec(uint64_t now, const char *ev, const char *st, float jy, float oy, int permit, const char *note)
{
    fprintf(out, "{\"t\":%llu,\"src\":\"host-sim\",\"ev\":\"%s\",\"st\":\"%s\",\"jy\":%.3f,\"oy\":%.3f,\"permit\":%d,\"note\":\"%s\"}\n",
            (unsigned long long)(now / MS), ev, st, jy, oy, permit, note);
}

/* scripted joystick: returns y for time t_ms in a scenario */
typedef float (*script_fn)(int t_ms);

static float s1_joy(int t)  { return t < 3000 ? 0.8f : (t < 5000 ? 0.0f : 0.6f); }
static float s2_joy(int t)  { return t < 1500 ? 0.0f : 0.6f; }
static float s3_joy(int t)  { return t < 1500 ? 0.0f : 0.5f; }
static float s4_joy(int t)  { return t < 1500 ? 0.0f : 0.5f; }

/* run one gated scenario */
static void gated(const char *sc, const char *title, script_fn jf, int dur_ms,
                  int kill_safety_at, int kill_joy_at, int bad_cmd_at)
{
    wc_safety_t s; wc_gate_t g; wc_joy_t j = {0, 0, 0, 0};
    wc_safety_init(&s); wc_gate_init(&g);
    mark(sc, "gated", title);
    int safety_alive = 1, joy_alive = 1;
    float last_oy = 0; int last_permit = 0; wc_state_t last_st = (wc_state_t)-1;
    for (int t = 0; t <= dur_ms; t += 10) {
        uint64_t now = (uint64_t)t * MS;
        float y = jf(t);
        if (joy_alive) { j.x = 0; j.y = y; j.ts_ns = now; j.valid = 1; }
        if (t == kill_safety_at) { safety_alive = 0; rec(now, "fault", wc_state_name(s.st), y, last_oy, last_permit, "safety process killed"); }
        if (t == kill_joy_at)    { joy_alive = 0;    rec(now, "fault", wc_state_name(s.st), y, last_oy, last_permit, "joystick service killed"); }
        if (safety_alive) {
            int p = wc_safety_step(&s, now, &j);
            wc_gate_permit(&g, now, p);
        }
        float of, ot; wc_rej_t r = wc_gate_filter(&g, now, joy_alive ? y : j.y, 0, &of, &ot);
        if (t == bad_cmd_at) {
            wc_rej_t r2 = wc_gate_filter(&g, now, 5.0f, 0, &of, &ot);
            rec(now, "reject", wc_state_name(s.st), 5.0f, 0, 1, wc_rej_name(r2));
            r2 = wc_gate_filter(&g, now, 0.0f / 0.0f, 0, &of, &ot);
            rec(now, "reject", wc_state_name(s.st), 0, 0, 1, wc_rej_name(r2));
            r = wc_gate_filter(&g, now, joy_alive ? y : j.y, 0, &of, &ot);
        }
        int act = wc_gate_permit_active(&g, now);
        if (s.st != last_st) { rec(now, "state", wc_state_name(s.st), y, of, act, "state change"); last_st = s.st; }
        if (act != last_permit) { rec(now, act ? "permit" : "permit_lost", wc_state_name(s.st), y, of, act, ""); last_permit = act; }
        (void)r; last_oy = of;
        if (t % 50 == 0) rec(now, "sample", wc_state_name(s.st), joy_alive ? y : j.y, of, act, "");
    }
}

static void naive(const char *sc, const char *title, script_fn jf, int dur_ms, int kill_joy_at)
{
    wc_naive_t n; wc_joy_t j = {0, 0, 0, 1};
    wc_naive_init(&n, 1);
    mark(sc, "naive", title);
    int joy_alive = 1;
    for (int t = 0; t <= dur_ms; t += 10) {
        uint64_t now = (uint64_t)t * MS;
        float y = jf(t);
        if (joy_alive) { j.x = 0; j.y = y; j.ts_ns = now; }
        if (t == kill_joy_at) { joy_alive = 0; rec(now, "fault", "RUN", y, n.last_f, 1, "joystick service killed"); }
        float of, ot; wc_naive_step(&n, joy_alive ? &j : NULL, &of, &ot);
        if (t % 50 == 0) rec(now, "sample", "RUN", joy_alive ? y : j.y, of, of > 0.0f, "");
    }
}

int main(void)
{
    out = fopen("../logs/host_sim.jsonl", "w");
    if (!out) { perror("open"); return 1; }

    gated("S1", "Power-up with the stick pushed forward", s1_joy, 7000, -1, -1, -1);
    naive("S1", "Power-up with the stick pushed forward", s1_joy, 7000, -1);

    gated("S2", "The safety process dies while driving", s2_joy, 5000, 3000, -1, -1);
    gated("S3", "Garbage commands from a buggy client", s3_joy, 4000, -1, -1, 3000);
    gated("S4", "The joystick service stops updating", s4_joy, 5000, -1, 3000, -1);
    naive("S4", "The joystick service stops updating", s4_joy, 5000, 3000);

    fclose(out);
    return 0;
}

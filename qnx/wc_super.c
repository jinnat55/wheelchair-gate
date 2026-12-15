/*
 * wc_super - minimal supervisor: starts wc_safety and restarts it if it exits
 * or is killed. While wc_safety is down the gate's permit expires (50 ms) and
 * the motor stays at zero; after a restart wc_safety begins in BOOT, so it must
 * see the stick neutral again before it permits anything.
 */
#include "wc_proto.h"
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

extern char **environ;

int main(int argc, char **argv)
{
    const char *prog = (argc > 1) ? argv[1] : "./wc_safety";
    char *args[] = { (char *)prog, NULL };
    printf("wc_super: supervising %s\n", prog);

    for (;;) {
        pid_t pid;
        int rc = posix_spawn(&pid, prog, NULL, NULL, args, environ);
        if (rc != 0) { fprintf(stderr, "wc_super: spawn failed: %d\n", rc); sleep(1); continue; }
        wc_log("super", "spawn", "-", 0, 0, 0, "wc_safety started");

        int status = 0;
        while (waitpid(pid, &status, 0) < 0 && errno == EINTR) { }
        wc_log("super", "restart", "-", 0, 0, 0, "wc_safety exited - restarting");
        usleep(200 * 1000);
    }
}

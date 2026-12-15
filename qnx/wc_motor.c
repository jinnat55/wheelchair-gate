/*
 * wc_motor - the gate. The only process that produces motor output.
 *
 *  - WC_M_PERMIT from wc_safety renews a 50 ms permit (or revokes it).
 *  - WC_M_DRIVE commands are filtered: no permit, NaN or out-of-range -> 0.
 *  - A 10 ms timer pulse forces the output to 0 when the permit has expired,
 *    even if no command arrives (safety process dead).
 *  - A second thread serves /dev/wc/state, so `cat /dev/wc/state` shows it.
 */
#include "wc_proto.h"
#include <pthread.h>

static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static struct {
    wc_state_t state;
    int        permit;
    float      cmd_f, out_f, out_t;
    unsigned   rejects;
    char       last_rej[24];
} S;

/* ------------------------------------------------------------ /dev/wc/state */
static int io_read(resmgr_context_t *ctp, io_read_t *msg, RESMGR_OCB_T *ocb)
{
    int status = iofunc_read_verify(ctp, msg, ocb, NULL);
    if (status != EOK) return status;
    if ((msg->i.xtype & _IO_XTYPE_MASK) != _IO_XTYPE_NONE) return ENOSYS;

    char buf[160];
    pthread_mutex_lock(&mu);
    int len = snprintf(buf, sizeof buf,
        "state=%s permit=%d out_fwd=%.2f out_turn=%.2f rejects=%u last_reject=%s\n",
        wc_state_name(S.state), S.permit, (double)S.out_f, (double)S.out_t,
        S.rejects, S.last_rej[0] ? S.last_rej : "none");
    pthread_mutex_unlock(&mu);

    int off = (int)ocb->offset;
    int nbytes = 0;
    if (off < len) {
        nbytes = len - off;
        if (nbytes > (int)msg->i.nbytes) nbytes = (int)msg->i.nbytes;
        SETIOV(ctp->iov, buf + off, nbytes);
    }
    _IO_SET_READ_NBYTES(ctp, nbytes);
    ocb->offset += nbytes;
    if (nbytes > 0) ocb->attr->flags |= IOFUNC_ATTR_ATIME;
    return nbytes > 0 ? _RESMGR_NPARTS(1) : _RESMGR_NPARTS(0);
}

static void *state_thread(void *arg)
{
    (void)arg;
    dispatch_t *dpp = dispatch_create();
    resmgr_attr_t ra;
    resmgr_connect_funcs_t cf;
    resmgr_io_funcs_t iof;
    static iofunc_attr_t attr;

    if (!dpp) { perror("wc_motor: dispatch_create"); return NULL; }
    memset(&ra, 0, sizeof ra);
    ra.nparts_max = 1;
    ra.msg_max_size = 2048;
    iofunc_func_init(_RESMGR_CONNECT_NFUNCS, &cf, _RESMGR_IO_NFUNCS, &iof);
    iof.read = io_read;
    iofunc_attr_init(&attr, S_IFNAM | 0444, NULL, NULL);
    if (resmgr_attach(dpp, &ra, "/dev/wc/state", _FTYPE_ANY, 0, &cf, &iof, &attr) < 0) {
        perror("wc_motor: resmgr_attach /dev/wc/state");
        return NULL;
    }
    dispatch_context_t *ctp = dispatch_context_alloc(dpp);
    for (;;) {
        ctp = dispatch_block(ctp);
        if (ctp) dispatch_handler(ctp);
    }
    return NULL;
}

/* -------------------------------------------------------------------- main */
int main(void)
{
    name_attach_t *att = name_attach(NULL, WC_NAME_MOTOR, 0);
    if (!att) { perror("wc_motor: name_attach"); return 1; }
    wc_set_prio(50);
    if (wc_start_tick(att->chid, 10) != 0) { perror("wc_motor: timer"); return 1; }

    pthread_t th;
    pthread_create(&th, NULL, state_thread, NULL);

    wc_gate_t gate; wc_gate_init(&gate);
    S.state = WC_BOOT;
    int tick = 0, last_active = 0;
    float last_log_out = 0;
    wc_msg_t msg;
    printf("wc_motor: ready\n");

    for (;;) {
        int rcvid = MsgReceive(att->chid, &msg, sizeof msg, NULL);
        if (rcvid < 0) { if (errno == EINTR) continue; perror("wc_motor: MsgReceive"); continue; }
        uint64_t now = wc_now_ns();

        if (rcvid == 0) {                               /* pulse */
            if (msg.pulse.code != WC_PULSE_TICK) continue;

            pthread_mutex_lock(&mu);
            int active = wc_gate_permit_active(&gate, now);
            if (!active && (S.out_f != 0.0f || S.out_t != 0.0f)) {
                S.out_f = S.out_t = 0.0f;               /* closed: motor stops */
                wc_log("motor", "permit_expired", wc_state_name(S.state), S.cmd_f, 0, 0,
                       "no renewal from safety");
            }
            if (active != last_active) {
                wc_log("motor", active ? "permit" : "permit_lost", wc_state_name(S.state),
                       S.cmd_f, S.out_f, active, "");
                last_active = active;
            }
            S.permit = active;
            if (++tick % 5 == 0) {
                wc_log("motor", "sample", wc_state_name(S.state), S.cmd_f, S.out_f, active, "");
                last_log_out = S.out_f;
            }
            pthread_mutex_unlock(&mu);
            (void)last_log_out;
            continue;
        }

        switch (msg.type) {
        case WC_M_PERMIT:
            pthread_mutex_lock(&mu);
            wc_gate_permit(&gate, now, msg.permit.permit);
            S.state = (wc_state_t)msg.permit.state;
            if (!msg.permit.permit) { S.out_f = S.out_t = 0.0f; }
            pthread_mutex_unlock(&mu);
            MsgReply(rcvid, EOK, NULL, 0);
            break;

        case WC_M_DRIVE: {
            float of, ot;
            pthread_mutex_lock(&mu);
            wc_rej_t r = wc_gate_filter(&gate, now, msg.drive.fwd, msg.drive.turn, &of, &ot);
            S.cmd_f = msg.drive.fwd;
            S.out_f = of; S.out_t = ot;
            if (r != WC_OK && r != WC_REJ_NOPERMIT) {   /* log only real violations */
                S.rejects++;
                strncpy(S.last_rej, wc_rej_name(r), sizeof S.last_rej - 1);
                wc_log("motor", "reject", wc_state_name(S.state),
                       (msg.drive.fwd == msg.drive.fwd) ? msg.drive.fwd : 0.0f, 0, 1, wc_rej_name(r));
            }
            pthread_mutex_unlock(&mu);
            wc_drive_rep_t rep = { (int32_t)r, of, ot };
            MsgReply(rcvid, EOK, &rep, sizeof rep);
            break;
        }
        default:
            MsgError(rcvid, ENOSYS);
        }
    }
}

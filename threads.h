/* threads.h: real threads for libc-chamesle.so. included at the end of ld.c.
 * a thread is one mapping: a guard page, its stack, its copy of the static TLS blocks, and an 8 KiB TCB the thread
 * pointer (%fs) points at. the TCB starts the way glibc's and musl's do (self at 0, the stack guard at 0x28); this
 * libc's part, struct thr, is at 0x200. locks are futexes, _umtx_op on freebsd, where
 * threads come from thr_new and mutex/cond/rwlock/attr/barrier are pointers, allocated on first use. */

struct thr {
#ifdef __FreeBSD__
    volatile long tid;          /* thr_exit sets 1 and wakes */
#else
    volatile int tid;           /* the kernel writes it at clone and clears it (and wakes a futex on it) at exit */
#endif
    volatile int state;         /* 0 joinable, 1 detached, 2 finished */
    int err, cancel;
    void *result, *(*fn)(void *), *arg;
    void *map;
    size_t mapsz, stacksz;
    void *tsd[128];
    void **cleanup;             /* routine, arg, next */
    struct thr *next, *prev;    /* the living, but for the main one */
};
#define THR(tp) ((struct thr *)((char *)(tp) + 0x200))
static inline uintptr_t cur_tp(void) { uintptr_t t; __asm__ volatile("mov %%fs:0,%0" : "=r"(t)); return t; }

static int early_errno, c_threaded;

int *__errno_location(void) { return tp_addr ? &THR(cur_tp())->err : &early_errno; }
int *___errno_location(void) { return __errno_location(); }

#define FUTEX_WAIT_PRIV 128
#define FUTEX_WAKE_PRIV 129
#define FUTEX_WAIT_BITSET_PRIV (9 | 128)
#define FUTEX_CLOCK_REALTIME 256
#ifdef __FreeBSD__
static void thr_main_init(uintptr_t tp)
{
    long id = 0;
    sys1(SYS_thr_self, &id);
    THR(tp)->tid = id;
    THR(tp)->err = early_errno;
}

/* ---- futexes on _umtx_op ---- */

static long futex(volatile int *a, int op, int v, const struct timespec *t, int v3)
{
    struct { struct timespec ts; unsigned flags, clock; } ut;
    int priv = op & 128;
    (void)v3;
    if ((op & 127) == 1) return sys6(SYS__umtx_op, (long)a, priv ? 16 : 3, v, 0, 0, 0);
    if (!t) return sys6(SYS__umtx_op, (long)a, priv ? 15 : 11, (unsigned)v, 0, 0, 0);
    ut.ts = *t; ut.flags = 1; ut.clock = op & FUTEX_CLOCK_REALTIME ? CLOCK_REALTIME : CLOCK_MONOTONIC;
    return sys6(SYS__umtx_op, (long)a, priv ? 15 : 11, (unsigned)v, sizeof ut, (long)&ut, 0);
}
#else
static void thr_main_init(uintptr_t tp)
{
    THR(tp)->tid = sys0(186);           /* gettid */
    THR(tp)->err = early_errno;
}

/* ---- futexes ---- */

static long futex(volatile int *a, int op, int v, const struct timespec *t, int v3)
{
    return sys6(202, (long)a, op, v, (long)t, 0, v3);
}
#endif

/* the classic three-state lock: 0 free, 1 taken, 2 taken and someone waits */
static void flock_(volatile int *l)
{
    int c = 0;
    if (__atomic_compare_exchange_n(l, &c, 1, 0, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED)) return;
    if (c != 2) c = __atomic_exchange_n(l, 2, __ATOMIC_ACQUIRE);
    while (c) { futex(l, FUTEX_WAIT_PRIV, 2, 0, 0); c = __atomic_exchange_n(l, 2, __ATOMIC_ACQUIRE); }
}
static int ftrylock_(volatile int *l) { int c = 0; return __atomic_compare_exchange_n(l, &c, 1, 0, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED) ? 0 : 16; }
static void funlock_(volatile int *l) { if (__atomic_exchange_n(l, 0, __ATOMIC_RELEASE) == 2) futex(l, FUTEX_WAKE_PRIV, 1, 0, 0); }

/* the locks c.h's malloc and stdio take: recursive, owned by a thread pointer, nothing at all until a thread exists */
void c_rlock(volatile int *l)
{
    int me;
    if (!c_threaded) return;
    me = (int)(cur_tp() >> 4);
    if (l[1] == me && l[2]) { l[2]++; return; }
    flock_(&l[0]);
    l[1] = me; l[2] = 1;
}
void c_runlock(volatile int *l)
{
    if (!c_threaded || !l[2]) return;
    if (--l[2]) return;
    l[1] = 0;
    funlock_(&l[0]);
}

/* ---- attributes ---- */

typedef struct { int detach, scope; size_t stacksize, guardsize; void *stackaddr; } tattr;   /* fits in glibc's and musl's 56 bytes */
#ifdef __FreeBSD__
static void *obj_of_(void *p, size_t sz)
{
    void *o = __atomic_load_n((void **)p, __ATOMIC_ACQUIRE), *n;
    if ((uintptr_t)o > 16) return o;
    if (!(n = calloc(1, sz))) return 0;
    if (__atomic_compare_exchange_n((void **)p, &o, n, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)) return n;
    free(n);
    return o;
}
#define TA(a) ((tattr *)obj_of_((void *)(a), sizeof(tattr)))
int pthread_attr_init(void *a) { *(void **)a = calloc(1, sizeof(tattr)); return *(void **)a ? 0 : ENOMEM; }
int pthread_attr_destroy(void *a) { free(*(void **)a); *(void **)a = 0; return 0; }
#else
#define TA(a) ((tattr *)(a))
int pthread_attr_init(void *a) { memset(a, 0, sizeof(tattr)); return 0; }
int pthread_attr_destroy(void *a) { (void)a; return 0; }
#endif
int pthread_attr_setdetachstate(void *a, int d) { TA(a)->detach = d; return 0; }
int pthread_attr_getdetachstate(const void *a, int *d) { *d = TA(a)->detach; return 0; }
int pthread_attr_setstacksize(void *a, size_t s) { if (s < 16384) return EINVAL; TA(a)->stacksize = s; return 0; }
int pthread_attr_getstacksize(const void *a, size_t *s) { *s = TA(a)->stacksize ? TA(a)->stacksize : 8 << 20; return 0; }
int pthread_attr_setguardsize(void *a, size_t s) { TA(a)->guardsize = s; return 0; }
int pthread_attr_getguardsize(const void *a, size_t *s) { *s = TA(a)->guardsize ? TA(a)->guardsize : 4096; return 0; }
int pthread_attr_setstack(void *a, void *p, size_t s) { TA(a)->stackaddr = p; TA(a)->stacksize = s; return 0; }
int pthread_attr_getstack(const void *a, void **p, size_t *s) { *p = TA(a)->stackaddr; pthread_attr_getstacksize(a, s); return 0; }
int pthread_attr_setinheritsched(void *a, int i) { (void)a; (void)i; return 0; }
int pthread_attr_setschedpolicy(void *a, int p) { (void)a; (void)p; return 0; }
int pthread_attr_setschedparam(void *a, const void *p) { (void)a; (void)p; return 0; }
int pthread_attr_getschedparam(const void *a, void *p) { (void)a; memset(p, 0, 4); return 0; }

/* ---- making and ending threads ---- */

#ifndef __FreeBSD__
/* clone onto a new stack, fn(arg) there, then the exit system call for that thread only */
__attribute__((visibility("hidden"))) long c_clone(int (*fn)(void *), void *stack, unsigned long flags, void *arg, volatile int *ptid, void *tls, volatile int *ctid);
__asm__(".text\n.type c_clone,@function\nc_clone:\n"
        " and $-16,%rsi\n sub $16,%rsi\n mov %rcx,8(%rsi)\n mov %rdi,(%rsi)\n"
        " mov %rdx,%rdi\n mov %r8,%rdx\n mov 8(%rsp),%r10\n mov %r9,%r8\n mov $56,%eax\n syscall\n"
        " test %eax,%eax\n jnz 1f\n xor %ebp,%ebp\n pop %rax\n pop %rdi\n call *%rax\n mov %eax,%edi\n mov $60,%eax\n syscall\n hlt\n"
        "1: ret\n");
#endif

static struct { volatile int used; void (*dtor)(void *); } keys[128];

static void tsd_run(struct thr *t)
{
    int round, k, again = 1;
    for (round = 0; round < 4 && again; round++)
        for (again = 0, k = 0; k < 128; k++)
            if (t->tsd[k] && keys[k].used && keys[k].dtor) { void *v = t->tsd[k]; t->tsd[k] = 0; keys[k].dtor(v); again = 1; }
}

/* a detached thread takes its own mapping away: no stack is used between the munmap and the exit */
#ifdef __FreeBSD__
static __attribute__((noreturn)) void exit_unmap(void *map, size_t sz)
{
    __asm__ volatile("mov $73,%%eax\n syscall\n xor %%edi,%%edi\n mov $431,%%eax\n syscall\n hlt" :: "D"(map), "S"(sz) : "rax", "rcx", "rdx", "r11", "memory");
    __builtin_unreachable();
}
#define thr_gone(t) for (;;) sys1(431, &(t)->tid)    /* thr_exit */
#else
static __attribute__((noreturn)) void exit_unmap(void *map, size_t sz)
{
    __asm__ volatile("mov $11,%%eax\n syscall\n xor %%edi,%%edi\n mov $60,%%eax\n syscall\n hlt" :: "D"(map), "S"(sz) : "rax", "rcx", "r11", "memory");
    __builtin_unreachable();
}
#define thr_gone(t) for (;;) sys1(60, 0)
#endif

static struct thr *thrs;
static void thr_unlist(struct thr *t)
{
    C_LOCK(c_thr_lock);
    if (t->next) t->next->prev = t->prev;
    if (t->prev) t->prev->next = t->next; else thrs = t->next;
    C_UNLOCK(c_thr_lock);
}
/* what dlopen brought has TLS: its image in every thread. the room was never used, so the rest of it is zeros */
static void thr_tls_new(struct obj *o)
{
    struct thr *t;
    C_LOCK(c_thr_lock);
    memcpy((char *)tp_addr - o->tlsoff, o->tlsimg, o->tlsfsz);
    for (t = thrs; t; t = t->next) memcpy((char *)t - 0x200 - o->tlsoff, o->tlsimg, o->tlsfsz);
    C_UNLOCK(c_thr_lock);
}

static __attribute__((noreturn)) void thread_end(void *r)
{
    struct thr *t = THR(cur_tp());
    int was = 0;
    t->result = r;
    while (t->cleanup) { void **c = t->cleanup; t->cleanup = c[2]; ((void (*)(void *))c[0])(c[1]); }
    tsd_run(t);
    if (cur_tp() == tp_addr) thr_gone(t);   /* main thread waits for the rest */
    thr_unlist(t);
    if (!__atomic_compare_exchange_n(&t->state, &was, 2, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)) {
#ifndef __FreeBSD__
        sys1(218, 0);                   /* set_tid_address(NULL): nothing to clear in memory about to go */
#endif
        exit_unmap(t->map, t->mapsz);
    }
    thr_gone(t);
}
__attribute__((noreturn)) void pthread_exit(void *r) { thread_end(r); }

#ifdef __FreeBSD__
static void thread_start(void *tp) { struct thr *t = THR(tp); thread_end(t->fn(t->arg)); }
#else
static int thread_start(void *tp) { struct thr *t = THR(tp); thread_end(t->fn(t->arg)); }
#endif

int pthread_create(unsigned long *out, const void *attr, void *(*fn)(void *), void *arg)
{
#ifdef __FreeBSD__
    const tattr *a = attr ? *(tattr *const *)attr : 0;
#else
    const tattr *a = attr;
#endif
    size_t ss = a && a->stacksize ? (a->stacksize + 4095) & ~4095UL : 8 << 20, guard = 4096;
    size_t tlsz = (tls_cap + tls_maxalign + 15) & ~15UL, sz = (guard + ss + tlsz + TCB_SIZE + 4095) & ~4095UL;
#ifdef __FreeBSD__
    char *m = mmap(0, sz, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | 0x400 /* MAP_STACK */, -1, 0);
    struct { void (*fn)(void *); void *arg; char *stack; size_t stacksz; char *tls; size_t tlssz; volatile long *ctid, *ptid; int flags; void *rtp, *spare[3]; } tp_;
#else
    char *m = mmap(0, sz, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | 0x20000 /* MAP_STACK */, -1, 0);
#endif
    uintptr_t tp, *tcb;
    struct thr *t;
    struct obj *o;
    long r;
    if (m == MAP_FAILED) return EAGAIN;
    mprotect(m, guard, PROT_NONE);
    tp = ((uintptr_t)m + guard + ss + tls_cap + tls_maxalign - 1) & ~(tls_maxalign - 1);
    C_LOCK(c_thr_lock);         /* a dlopen gives its TLS to who is on the list, the rest is copied here */
    for (o = objs; o; o = o->next) if (o->tlssz && o->tlsoff) memcpy((char *)tp - o->tlsoff, o->tlsimg, o->tlsfsz);
    tcb = (uintptr_t *)tp;
    tcb[0] = tp; tcb[2] = tp;
    tcb[5] = ((uintptr_t *)tp_addr)[5]; tcb[6] = ((uintptr_t *)tp_addr)[6];     /* the same stack guard and pointer guard */
    t = THR(tp);
    t->fn = fn; t->arg = arg; t->map = m; t->mapsz = sz; t->stacksz = ss;
    t->state = a && a->detach ? 1 : 0;
    if ((t->next = thrs)) thrs->prev = t;
    thrs = t;
    C_UNLOCK(c_thr_lock);
    c_threaded = 1;
    __libc_single_threaded = 0;
#ifdef __FreeBSD__
    memset(&tp_, 0, sizeof tp_);
    tp_.fn = thread_start; tp_.arg = (void *)tp; tp_.stack = m + guard; tp_.stacksz = ss;
    tp_.tls = (char *)tp; tp_.tlssz = TCB_SIZE; tp_.ctid = tp_.ptid = &t->tid;
    r = sys2(SYS_thr_new, &tp_, sizeof tp_);
#else
    r = c_clone(thread_start, m + guard + ss, 0x3d0f00 /* VM FS FILES SIGHAND THREAD SYSVSEM SETTLS PARENT_SETTID CHILD_CLEARTID */,
                (void *)tp, &t->tid, (void *)tp, &t->tid);
#endif
    if (r < 0) { thr_unlist(t); munmap(m, sz); return -r; }
    *out = tp;
    return 0;
}

int pthread_join(unsigned long th, void **res)
{
    struct thr *t = THR(th);
    if (th == cur_tp()) return EDEADLK;
    if (t->state == 1) return EINVAL;
#ifdef __FreeBSD__
    {
        long tid;
        while ((tid = t->tid) != 1) sys6(SYS__umtx_op, (long)&t->tid, 2 /* UMTX_OP_WAIT */, tid, 0, 0, 0);
    }
#else
    {
        int tid;
        while ((tid = t->tid)) futex(&t->tid, FUTEX_WAIT_PRIV & ~128, tid, 0, 0);   /* kernel wakes the shared one */
    }
#endif
    if (res) *res = t->result;
    munmap(t->map, t->mapsz);
    return 0;
}

int pthread_detach(unsigned long th)
{
    struct thr *t = THR(th);
    int was = 0;
    if (__atomic_compare_exchange_n(&t->state, &was, 1, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)) return 0;
    if (was == 2) return pthread_join(th, 0);   /* it ended already: clean it up now */
    return EINVAL;
}

unsigned long pthread_self(void) { return cur_tp(); }
int pthread_equal(unsigned long a, unsigned long b) { return a == b; }
#ifdef __FreeBSD__
int pthread_kill(unsigned long th, int sig) { long r = sys2(SYS_thr_kill, THR(th)->tid, sig); return r < 0 ? -r : 0; }
#else
int pthread_kill(unsigned long th, int sig) { long r = sys3(234, sys0(39), THR(th)->tid, sig); return r < 0 ? -r : 0; }
#endif
int pthread_sigmask(int how, const sigset_t *s, sigset_t *o) { return sigprocmask(how, s, o) ? errno : 0; }
int pthread_setcancelstate(int s, int *o) { if (o) *o = 0; (void)s; return 0; }
int pthread_setcanceltype(int s, int *o) { if (o) *o = 0; (void)s; return 0; }
void pthread_testcancel(void) {}
int pthread_cancel(unsigned long th) { (void)th; return ENOSYS; }    /* XXX */
int pthread_atfork(void (*a)(void), void (*b)(void), void (*c)(void)) { (void)a; (void)b; (void)c; return 0; }
int pthread_yield(void) { return sched_yield(); }
int pthread_getconcurrency(void) { return 0; }
int pthread_setconcurrency(int n) { (void)n; return 0; }
#ifdef __FreeBSD__
int pthread_setaffinity_np(unsigned long th, size_t n, const void *m) { long r = sys6(488, 3, 1, THR(th)->tid, n, (long)m, 0); return r < 0 ? -r : 0; }
int pthread_getaffinity_np(unsigned long th, size_t n, void *m) { long r = sys6(487, 3, 1, THR(th)->tid, n, (long)m, 0); return r < 0 ? -r : 0; }
#else
int pthread_setaffinity_np(unsigned long th, size_t n, const void *m) { long r = sys3(203, THR(th)->tid, n, (long)m); return r < 0 ? -r : 0; }
int pthread_getaffinity_np(unsigned long th, size_t n, void *m) { long r = sys3(204, THR(th)->tid, n, (long)m); return r < 0 ? -r : 0; }
#endif

/* ---- keys ---- */

int pthread_key_create(unsigned *k, void (*d)(void *))
{
    int i;
    for (i = 0; i < 128; i++) { int z = 0; if (__atomic_compare_exchange_n(&keys[i].used, &z, 1, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)) { keys[i].dtor = d; *k = i; return 0; } }
    return EAGAIN;
}
int pthread_key_delete(unsigned k) { if (k < 128) keys[k].used = 0; return 0; }
void *pthread_getspecific(unsigned k) { return k < 128 ? THR(cur_tp())->tsd[k] : 0; }
int pthread_setspecific(unsigned k, const void *v) { if (k >= 128) return EINVAL; THR(cur_tp())->tsd[k] = (void *)v; return 0; }

/* ---- once ---- */

int pthread_once(volatile int *o, void (*f)(void))
{
    int z = 0;
    if (__atomic_load_n(o, __ATOMIC_ACQUIRE) == 2) return 0;
    if (__atomic_compare_exchange_n(o, &z, 1, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)) {
        f();
        __atomic_store_n(o, 2, __ATOMIC_RELEASE);
        futex(o, FUTEX_WAKE_PRIV, 0x7fffffff, 0, 0);
        return 0;
    }
    while (__atomic_load_n(o, __ATOMIC_ACQUIRE) == 1) futex(o, FUTEX_WAIT_PRIV, 1, 0, 0);
    return 0;
}
int call_once(volatile int *o, void (*f)(void)) { return pthread_once(o, f); }

/* ---- mutexes: the lock word first, the kind where glibc's static initializers put it (16) ---- */

typedef struct { volatile int lock; int count; int owner; int pad; int kind; } mtx;
#ifdef __FreeBSD__
/* freebsd: 1 errorcheck (default), 2 recursive, 3 normal; ours 0 normal, 1 recursive, 2 errorcheck */
static mtx *mtx_of_(void *p) { return obj_of_(p, sizeof(mtx)); }
#define MX(m) mtx_of_(m)
int pthread_mutexattr_settype(int *a, int t) { if (t < 1 || t > 4) return EINVAL; *a = (*a & ~3) | (t >= 3 ? 0 : t == 2 ? 1 : 2); return 0; }
int pthread_mutexattr_gettype(const int *a, int *t) { *t = (*a & 3) == 0 ? 3 : (*a & 3) == 1 ? 2 : 1; return 0; }
#else
#define MX(m) ((mtx *)(m))
int pthread_mutexattr_settype(int *a, int t) { if (t < 0 || t > 3) return EINVAL; *a = (*a & ~3) | t; return 0; }
int pthread_mutexattr_gettype(const int *a, int *t) { *t = *a & 3; return 0; }
#endif
int pthread_mutexattr_init(int *a) { *a = 0; return 0; }
int pthread_mutexattr_destroy(int *a) { (void)a; return 0; }
int pthread_mutexattr_setpshared(int *a, int p) { (void)a; (void)p; return 0; }
int pthread_mutexattr_setprotocol(int *a, int p) { (void)a; (void)p; return 0; }
int pthread_mutexattr_setrobust(int *a, int p) { (void)a; (void)p; return 0; }
#ifdef __FreeBSD__
int pthread_mutex_init(void *p, const int *a) { mtx *m = calloc(1, sizeof *m); if (!m) return ENOMEM; m->kind = a ? *a & 3 : 0; *(mtx **)p = m; return 0; }
int pthread_mutex_destroy(void *p) { mtx *m = *(mtx **)p; if ((uintptr_t)m > 16) free(m); *(mtx **)p = 0; return 0; }
#else
int pthread_mutex_init(mtx *m, const int *a) { memset(m, 0, 40); m->kind = a ? *a & 3 : 0; return 0; }
int pthread_mutex_destroy(mtx *m) { (void)m; return 0; }
#endif
static int me_(void) { return (int)(cur_tp() >> 4); }
static int mlock_(mtx *m)
{
    int k = m->kind & 3;
    if (k == 1 && m->owner == me_() && m->count) { m->count++; return 0; }
    if (k == 2 && m->owner == me_() && m->lock) return EDEADLK;
    flock_(&m->lock);
    m->owner = me_(); m->count = 1;
    return 0;
}
static int mtrylock_(mtx *m)
{
    int k = m->kind & 3;
    if (k == 1 && m->owner == me_() && m->count) { m->count++; return 0; }
    if (ftrylock_(&m->lock)) return EBUSY;
    m->owner = me_(); m->count = 1;
    return 0;
}
static int munlock_(mtx *m)
{
    int k = m->kind & 3;
    if (k && m->owner != me_()) return EPERM;
    if (k == 1 && --m->count) return 0;
    m->owner = 0; m->count = 0;
    funlock_(&m->lock);
    return 0;
}
int pthread_mutex_lock(void *m) { return mlock_(MX(m)); }
int pthread_mutex_trylock(void *m) { return mtrylock_(MX(m)); }
int pthread_mutex_unlock(void *m) { return munlock_(MX(m)); }
int pthread_mutex_timedlock(void *p, const struct timespec *t)
{
    mtx *m = MX(p);
    while (mtrylock_(m)) {
        int c = m->lock;
        if (c && futex(&m->lock, FUTEX_WAIT_BITSET_PRIV | FUTEX_CLOCK_REALTIME, c, t, ~0) == -ETIMEDOUT) return ETIMEDOUT;
    }
    return 0;
}
int pthread_mutex_consistent(void *m) { (void)m; return 0; }

/* ---- condition variables: a sequence number to wait on, the clock in the next word ---- */

typedef struct { volatile int seq; int clock; } cnd;
int pthread_condattr_init(int *a) { *a = 0; return 0; }
int pthread_condattr_destroy(int *a) { (void)a; return 0; }
int pthread_condattr_setclock(int *a, int c) { *a = c; return 0; }
int pthread_condattr_getclock(const int *a, int *c) { *c = *a; return 0; }
int pthread_condattr_setpshared(int *a, int p) { (void)a; (void)p; return 0; }
#ifdef __FreeBSD__
#define CV(c) ((cnd *)obj_of_((void *)(c), sizeof(cnd)))
int pthread_cond_init(void *p, const int *a) { cnd *c = calloc(1, sizeof *c); if (!c) return ENOMEM; c->clock = a ? *a : 0; *(cnd **)p = c; return 0; }
int pthread_cond_destroy(void *p) { cnd *c = *(cnd **)p; if ((uintptr_t)c > 16) free(c); *(cnd **)p = 0; return 0; }
#else
#define CV(c) ((cnd *)(c))
int pthread_cond_init(cnd *c, const int *a) { memset(c, 0, 48); c->clock = a ? *a : 0; return 0; }
int pthread_cond_destroy(cnd *c) { (void)c; return 0; }
#endif
static int csignal_(cnd *c) { __atomic_fetch_add(&c->seq, 1, __ATOMIC_SEQ_CST); futex(&c->seq, FUTEX_WAKE_PRIV, 1, 0, 0); return 0; }
static int cbroadcast_(cnd *c) { __atomic_fetch_add(&c->seq, 1, __ATOMIC_SEQ_CST); futex(&c->seq, FUTEX_WAKE_PRIV, 0x7fffffff, 0, 0); return 0; }
static int cond_wait_(cnd *c, mtx *m, const struct timespec *t, int clock)
{
    int seq = c->seq, r = 0, depth = m->count;
    long e;
    m->count = 1;
    munlock_(m);
    e = t ? futex(&c->seq, FUTEX_WAIT_BITSET_PRIV | (clock == CLOCK_MONOTONIC ? 0 : FUTEX_CLOCK_REALTIME), seq, t, ~0)
          : futex(&c->seq, FUTEX_WAIT_PRIV, seq, 0, 0);
    if (e == -ETIMEDOUT) r = ETIMEDOUT;
    mlock_(m);
    m->count = depth ? depth : 1;
    return r;
}
int pthread_cond_signal(void *c) { return csignal_(CV(c)); }
int pthread_cond_broadcast(void *c) { return cbroadcast_(CV(c)); }
int pthread_cond_wait(void *c, void *m) { return cond_wait_(CV(c), MX(m), 0, 0); }
int pthread_cond_timedwait(void *c, void *m, const struct timespec *t) { return cond_wait_(CV(c), MX(m), t, CV(c)->clock); }
int pthread_cond_clockwait(void *c, void *m, int clock, const struct timespec *t) { return cond_wait_(CV(c), MX(m), t, clock); }

/* ---- read-write locks: -1 a writer, n readers ---- */

typedef struct { volatile int state; volatile int waiters; } rwl;
#ifdef __FreeBSD__
#define RW(l) ((rwl *)obj_of_((void *)(l), sizeof(rwl)))
int pthread_rwlock_init(void *p, const void *a) { (void)a; *(void **)p = calloc(1, sizeof(rwl)); return *(void **)p ? 0 : ENOMEM; }
int pthread_rwlock_destroy(void *p) { void *l = *(void **)p; if ((uintptr_t)l > 16) free(l); *(void **)p = 0; return 0; }
#else
#define RW(l) ((rwl *)(l))
int pthread_rwlock_init(rwl *l, const void *a) { (void)a; memset(l, 0, 56); return 0; }
int pthread_rwlock_destroy(rwl *l) { (void)l; return 0; }
#endif
static int rwtryrd_(rwl *l) { int s = l->state; while (s >= 0) if (__atomic_compare_exchange_n(&l->state, &s, s + 1, 0, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED)) return 0; return EBUSY; }
static int rwtrywr_(rwl *l) { int z = 0; return __atomic_compare_exchange_n(&l->state, &z, -1, 0, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED) ? 0 : EBUSY; }
static int rw_wait(rwl *l, int (*try)(rwl *), const struct timespec *t)
{
    while (try(l)) {
        int s = l->state;
        if (!s) continue;
        __atomic_fetch_add(&l->waiters, 1, __ATOMIC_SEQ_CST);
        if (futex(&l->state, t ? FUTEX_WAIT_BITSET_PRIV | FUTEX_CLOCK_REALTIME : FUTEX_WAIT_PRIV, s, t, ~0) == -ETIMEDOUT) { __atomic_fetch_sub(&l->waiters, 1, __ATOMIC_SEQ_CST); return ETIMEDOUT; }
        __atomic_fetch_sub(&l->waiters, 1, __ATOMIC_SEQ_CST);
    }
    return 0;
}
int pthread_rwlock_tryrdlock(void *l) { return rwtryrd_(RW(l)); }
int pthread_rwlock_trywrlock(void *l) { return rwtrywr_(RW(l)); }
int pthread_rwlock_rdlock(void *l) { return rw_wait(RW(l), rwtryrd_, 0); }
int pthread_rwlock_wrlock(void *l) { return rw_wait(RW(l), rwtrywr_, 0); }
int pthread_rwlock_timedrdlock(void *l, const struct timespec *t) { return rw_wait(RW(l), rwtryrd_, t); }
int pthread_rwlock_timedwrlock(void *l, const struct timespec *t) { return rw_wait(RW(l), rwtrywr_, t); }
int pthread_rwlock_unlock(void *p)
{
    rwl *l = RW(p);
    int s = l->state, n;
    if (s == -1) n = __atomic_exchange_n(&l->state, 0, __ATOMIC_RELEASE), n = 0;
    else n = __atomic_sub_fetch(&l->state, 1, __ATOMIC_RELEASE);
    if (!n && l->waiters) futex(&l->state, FUTEX_WAKE_PRIV, 0x7fffffff, 0, 0);
    return 0;
}

/* ---- spin locks and barriers ---- */

int pthread_spin_init(volatile int *l, int p) { (void)p; *l = 0; return 0; }
int pthread_spin_destroy(volatile int *l) { (void)l; return 0; }
int pthread_spin_lock(volatile int *l) { while (__atomic_exchange_n(l, 1, __ATOMIC_ACQUIRE)) while (*l) __builtin_ia32_pause(); return 0; }
int pthread_spin_trylock(volatile int *l) { return __atomic_exchange_n(l, 1, __ATOMIC_ACQUIRE) ? EBUSY : 0; }
int pthread_spin_unlock(volatile int *l) { __atomic_store_n(l, 0, __ATOMIC_RELEASE); return 0; }

typedef struct { volatile int lock, count, gen; unsigned need; } barr;
#ifdef __FreeBSD__
int pthread_barrier_init(void *p, const void *a, unsigned n) { barr *b; (void)a; if (!n) return EINVAL; if (!(b = calloc(1, sizeof *b))) return ENOMEM; b->need = n; *(barr **)p = b; return 0; }
int pthread_barrier_destroy(void *p) { free(*(barr **)p); *(barr **)p = 0; return 0; }
#define BR(b) (*(barr **)(b))
#else
int pthread_barrier_init(barr *b, const void *a, unsigned n) { (void)a; if (!n) return EINVAL; memset(b, 0, sizeof *b); b->need = n; return 0; }
int pthread_barrier_destroy(barr *b) { (void)b; return 0; }
#define BR(b) ((barr *)(b))
#endif
int pthread_barrier_wait(void *p)
{
    barr *b = BR(p);
    int gen;
    flock_(&b->lock);
    gen = b->gen;
    if ((unsigned)++b->count == b->need) {
        b->count = 0; __atomic_fetch_add(&b->gen, 1, __ATOMIC_SEQ_CST);
        funlock_(&b->lock);
        futex(&b->gen, FUTEX_WAKE_PRIV, 0x7fffffff, 0, 0);
        return -1;                              /* PTHREAD_BARRIER_SERIAL_THREAD */
    }
    funlock_(&b->lock);
    while (b->gen == gen) futex(&b->gen, FUTEX_WAIT_PRIV, gen, 0, 0);
    return 0;
}

/* C11 threads on top */
int thrd_create(unsigned long *t, int (*f)(void *), void *a) { return pthread_create(t, 0, (void *(*)(void *))f, a) ? 2 : 0; }
int thrd_join(unsigned long t, int *r) { void *v; if (pthread_join(t, &v)) return 2; if (r) *r = (int)(long)v; return 0; }
#ifdef __FreeBSD__
int mtx_init(void *m, int type) { int a = type & 2 ? 1 : 0; return pthread_mutex_init(m, &a); }   /* mtx_recursive */
#else
int mtx_init(void *m, int type) { int a = type & 1 ? 1 : 0; return pthread_mutex_init(m, &a); }
#endif
int mtx_lock(void *m) { return pthread_mutex_lock(m); }
int mtx_unlock(void *m) { return pthread_mutex_unlock(m); }
int cnd_init(void *c) { return pthread_cond_init(c, 0); }
int cnd_signal(void *c) { return pthread_cond_signal(c); }
int cnd_broadcast(void *c) { return pthread_cond_broadcast(c); }
int cnd_wait(void *c, void *m) { return pthread_cond_wait(c, m); }

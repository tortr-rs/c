/* threads.h: real threads for libc-chamesle.so. included at the end of ld.c.
 * a thread is one mapping: a guard page, its stack, its copy of the static TLS blocks, and an 8 KiB TCB the thread
 * pointer (%fs) points at. the TCB starts the way glibc's and musl's do (self at 0, the stack guard at 0x28); this
 * libc's own part of it, struct thr, is at 0x200. locks are futexes. pthread_t is the thread pointer. */

struct thr {
    volatile int tid;           /* the kernel writes it at clone and clears it (and wakes a futex on it) at exit */
    volatile int state;         /* 0 joinable, 1 detached, 2 finished */
    int err, cancel;
    void *result, *(*fn)(void *), *arg;
    void *map;
    size_t mapsz;
    void *tsd[128];
};
#define THR(tp) ((struct thr *)((char *)(tp) + 0x200))
static inline uintptr_t cur_tp(void) { uintptr_t t; __asm__ volatile("mov %%fs:0,%0" : "=r"(t)); return t; }

static int early_errno, c_threaded;

int *__errno_location(void) { return tp_addr ? &THR(cur_tp())->err : &early_errno; }
int *___errno_location(void) { return __errno_location(); }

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
#define FUTEX_WAIT_PRIV 128
#define FUTEX_WAKE_PRIV 129
#define FUTEX_WAIT_BITSET_PRIV (9 | 128)
#define FUTEX_CLOCK_REALTIME 256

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
int pthread_attr_init(void *a) { memset(a, 0, sizeof(tattr)); return 0; }
int pthread_attr_destroy(void *a) { (void)a; return 0; }
int pthread_attr_setdetachstate(void *a, int d) { ((tattr *)a)->detach = d; return 0; }
int pthread_attr_getdetachstate(const void *a, int *d) { *d = ((const tattr *)a)->detach; return 0; }
int pthread_attr_setstacksize(void *a, size_t s) { if (s < 16384) return 22; ((tattr *)a)->stacksize = s; return 0; }
int pthread_attr_getstacksize(const void *a, size_t *s) { *s = ((const tattr *)a)->stacksize ? ((const tattr *)a)->stacksize : 8 << 20; return 0; }
int pthread_attr_setguardsize(void *a, size_t s) { ((tattr *)a)->guardsize = s; return 0; }
int pthread_attr_getguardsize(const void *a, size_t *s) { *s = ((const tattr *)a)->guardsize ? ((const tattr *)a)->guardsize : 4096; return 0; }
int pthread_attr_setstack(void *a, void *p, size_t s) { ((tattr *)a)->stackaddr = p; ((tattr *)a)->stacksize = s; return 0; }
int pthread_attr_getstack(const void *a, void **p, size_t *s) { *p = ((const tattr *)a)->stackaddr; pthread_attr_getstacksize(a, s); return 0; }
int pthread_attr_setinheritsched(void *a, int i) { (void)a; (void)i; return 0; }
int pthread_attr_setschedpolicy(void *a, int p) { (void)a; (void)p; return 0; }
int pthread_attr_setschedparam(void *a, const void *p) { (void)a; (void)p; return 0; }
int pthread_attr_getschedparam(const void *a, void *p) { (void)a; memset(p, 0, 4); return 0; }

/* ---- making and ending threads ---- */

/* clone onto a new stack, fn(arg) there, then the exit system call for that thread only */
__attribute__((visibility("hidden"))) long c_clone(int (*fn)(void *), void *stack, unsigned long flags, void *arg, volatile int *ptid, void *tls, volatile int *ctid);
__asm__(".text\n.type c_clone,@function\nc_clone:\n"
        " and $-16,%rsi\n sub $16,%rsi\n mov %rcx,8(%rsi)\n mov %rdi,(%rsi)\n"
        " mov %rdx,%rdi\n mov %r8,%rdx\n mov 8(%rsp),%r10\n mov %r9,%r8\n mov $56,%eax\n syscall\n"
        " test %eax,%eax\n jnz 1f\n xor %ebp,%ebp\n pop %rax\n pop %rdi\n call *%rax\n mov %eax,%edi\n mov $60,%eax\n syscall\n hlt\n"
        "1: ret\n");

static struct { volatile int used; void (*dtor)(void *); } keys[128];

static void tsd_run(struct thr *t)
{
    int round, k, again = 1;
    for (round = 0; round < 4 && again; round++)
        for (again = 0, k = 0; k < 128; k++)
            if (t->tsd[k] && keys[k].used && keys[k].dtor) { void *v = t->tsd[k]; t->tsd[k] = 0; keys[k].dtor(v); again = 1; }
}

/* a detached thread takes its own mapping away: no stack is used between the munmap and the exit */
static __attribute__((noreturn)) void exit_unmap(void *map, size_t sz)
{
    __asm__ volatile("mov $11,%%eax\n syscall\n xor %%edi,%%edi\n mov $60,%%eax\n syscall\n hlt" :: "D"(map), "S"(sz) : "rax", "rcx", "r11", "memory");
    __builtin_unreachable();
}

static __attribute__((noreturn)) void thread_end(void *r)
{
    struct thr *t = THR(cur_tp());
    int was = 0;
    t->result = r;
    tsd_run(t);
    if (cur_tp() == tp_addr) {          /* the first thread: the process ends with the last one, as POSIX has it */
        for (;;) sys1(60, 0);
    }
    if (!__atomic_compare_exchange_n(&t->state, &was, 2, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)) {
        sys1(218, 0);                   /* set_tid_address(NULL): nothing to clear in memory about to go */
        exit_unmap(t->map, t->mapsz);
    }
    for (;;) sys1(60, 0);
}
__attribute__((noreturn)) void pthread_exit(void *r) { thread_end(r); }

static int thread_start(void *tp) { struct thr *t = THR(tp); thread_end(t->fn(t->arg)); }

int pthread_create(unsigned long *out, const void *attr, void *(*fn)(void *), void *arg)
{
    const tattr *a = attr;
    size_t ss = a && a->stacksize ? (a->stacksize + 4095) & ~4095UL : 8 << 20, guard = 4096;
    size_t tlsz = (tls_total + tls_maxalign + 15) & ~15UL, sz = (guard + ss + tlsz + TCB_SIZE + 4095) & ~4095UL;
    char *m = mmap(0, sz, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | 0x20000 /* MAP_STACK */, -1, 0);
    uintptr_t tp, *tcb;
    struct thr *t;
    struct obj *o;
    long r;
    if (m == MAP_FAILED) return 11;
    mprotect(m, guard, PROT_NONE);
    tp = ((uintptr_t)m + guard + ss + tls_total + tls_maxalign - 1) & ~(tls_maxalign - 1);
    for (o = objs; o; o = o->next) if (o->tlssz) memcpy((char *)tp - o->tlsoff, o->tlsimg, o->tlsfsz);
    tcb = (uintptr_t *)tp;
    tcb[0] = tp; tcb[2] = tp;
    tcb[5] = ((uintptr_t *)tp_addr)[5]; tcb[6] = ((uintptr_t *)tp_addr)[6];     /* the same stack guard and pointer guard */
    t = THR(tp);
    t->fn = fn; t->arg = arg; t->map = m; t->mapsz = sz;
    t->state = a && a->detach ? 1 : 0;
    c_threaded = 1;
    __libc_single_threaded = 0;
    r = c_clone(thread_start, m + guard + ss, 0x3d0f00 /* VM FS FILES SIGHAND THREAD SYSVSEM SETTLS PARENT_SETTID CHILD_CLEARTID */,
                (void *)tp, &t->tid, (void *)tp, &t->tid);
    if (r < 0) { munmap(m, sz); return -r; }
    *out = tp;
    return 0;
}

int pthread_join(unsigned long th, void **res)
{
    struct thr *t = THR(th);
    int tid;
    if (th == cur_tp()) return 35;     /* EDEADLK */
    if (t->state == 1) return 22;
    while ((tid = t->tid)) futex(&t->tid, FUTEX_WAIT_PRIV & ~128, tid, 0, 0);   /* the kernel wakes the shared futex */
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
    return 22;
}

unsigned long pthread_self(void) { return cur_tp(); }
int pthread_equal(unsigned long a, unsigned long b) { return a == b; }
int pthread_kill(unsigned long th, int sig) { long r = sys3(234, sys0(39), THR(th)->tid, sig); return r < 0 ? -r : 0; }
int pthread_sigmask(int how, const sigset_t *s, sigset_t *o) { return sigprocmask(how, s, o) ? errno : 0; }
int pthread_setcancelstate(int s, int *o) { if (o) *o = 0; (void)s; return 0; }
int pthread_setcanceltype(int s, int *o) { if (o) *o = 0; (void)s; return 0; }
void pthread_testcancel(void) {}
int pthread_cancel(unsigned long th) { (void)th; return 38; }    /* not here yet */
int pthread_atfork(void (*a)(void), void (*b)(void), void (*c)(void)) { (void)a; (void)b; (void)c; return 0; }
int pthread_yield(void) { return sched_yield(); }
int pthread_getconcurrency(void) { return 0; }
int pthread_setconcurrency(int n) { (void)n; return 0; }
int pthread_setaffinity_np(unsigned long th, size_t n, const void *m) { long r = sys3(203, THR(th)->tid, n, (long)m); return r < 0 ? -r : 0; }
int pthread_getaffinity_np(unsigned long th, size_t n, void *m) { long r = sys3(204, THR(th)->tid, n, (long)m); return r < 0 ? -r : 0; }

/* ---- keys ---- */

int pthread_key_create(unsigned *k, void (*d)(void *))
{
    int i;
    for (i = 0; i < 128; i++) { int z = 0; if (__atomic_compare_exchange_n(&keys[i].used, &z, 1, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)) { keys[i].dtor = d; *k = i; return 0; } }
    return 11;
}
int pthread_key_delete(unsigned k) { if (k < 128) keys[k].used = 0; return 0; }
void *pthread_getspecific(unsigned k) { return k < 128 ? THR(cur_tp())->tsd[k] : 0; }
int pthread_setspecific(unsigned k, const void *v) { if (k >= 128) return 22; THR(cur_tp())->tsd[k] = (void *)v; return 0; }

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
int pthread_mutexattr_init(int *a) { *a = 0; return 0; }
int pthread_mutexattr_destroy(int *a) { (void)a; return 0; }
int pthread_mutexattr_settype(int *a, int t) { if (t < 0 || t > 3) return 22; *a = (*a & ~3) | t; return 0; }
int pthread_mutexattr_gettype(const int *a, int *t) { *t = *a & 3; return 0; }
int pthread_mutexattr_setpshared(int *a, int p) { (void)a; (void)p; return 0; }
int pthread_mutexattr_setprotocol(int *a, int p) { (void)a; (void)p; return 0; }
int pthread_mutexattr_setrobust(int *a, int p) { (void)a; (void)p; return 0; }
int pthread_mutex_init(mtx *m, const int *a) { memset(m, 0, 40); m->kind = a ? *a & 3 : 0; return 0; }
int pthread_mutex_destroy(mtx *m) { (void)m; return 0; }
static int me_(void) { return (int)(cur_tp() >> 4); }
int pthread_mutex_lock(mtx *m)
{
    int k = m->kind & 3;
    if (k == 1 && m->owner == me_() && m->count) { m->count++; return 0; }
    if (k == 2 && m->owner == me_() && m->lock) return 35;
    flock_(&m->lock);
    m->owner = me_(); m->count = 1;
    return 0;
}
int pthread_mutex_trylock(mtx *m)
{
    int k = m->kind & 3;
    if (k == 1 && m->owner == me_() && m->count) { m->count++; return 0; }
    if (ftrylock_(&m->lock)) return 16;
    m->owner = me_(); m->count = 1;
    return 0;
}
int pthread_mutex_unlock(mtx *m)
{
    int k = m->kind & 3;
    if (k && m->owner != me_()) return 1;          /* EPERM */
    if (k == 1 && --m->count) return 0;
    m->owner = 0; m->count = 0;
    funlock_(&m->lock);
    return 0;
}
int pthread_mutex_timedlock(mtx *m, const struct timespec *t)
{
    while (pthread_mutex_trylock(m)) {
        int c = m->lock;
        if (c && futex(&m->lock, FUTEX_WAIT_BITSET_PRIV | FUTEX_CLOCK_REALTIME, c, t, ~0) == -110) return 110;
    }
    return 0;
}
int pthread_mutex_consistent(mtx *m) { (void)m; return 0; }

/* ---- condition variables: a sequence number to wait on, the clock in the next word ---- */

typedef struct { volatile int seq; int clock; } cnd;
int pthread_condattr_init(int *a) { *a = 0; return 0; }
int pthread_condattr_destroy(int *a) { (void)a; return 0; }
int pthread_condattr_setclock(int *a, int c) { *a = c; return 0; }
int pthread_condattr_getclock(const int *a, int *c) { *c = *a; return 0; }
int pthread_condattr_setpshared(int *a, int p) { (void)a; (void)p; return 0; }
int pthread_cond_init(cnd *c, const int *a) { memset(c, 0, 48); c->clock = a ? *a : 0; return 0; }
int pthread_cond_destroy(cnd *c) { (void)c; return 0; }
int pthread_cond_signal(cnd *c) { __atomic_fetch_add(&c->seq, 1, __ATOMIC_SEQ_CST); futex(&c->seq, FUTEX_WAKE_PRIV, 1, 0, 0); return 0; }
int pthread_cond_broadcast(cnd *c) { __atomic_fetch_add(&c->seq, 1, __ATOMIC_SEQ_CST); futex(&c->seq, FUTEX_WAKE_PRIV, 0x7fffffff, 0, 0); return 0; }
static int cond_wait_(cnd *c, mtx *m, const struct timespec *t, int clock)
{
    int seq = c->seq, r = 0, depth = m->count;
    long e;
    m->count = 1;
    pthread_mutex_unlock(m);
    e = t ? futex(&c->seq, FUTEX_WAIT_BITSET_PRIV | (clock == 1 ? 0 : FUTEX_CLOCK_REALTIME), seq, t, ~0)
          : futex(&c->seq, FUTEX_WAIT_PRIV, seq, 0, 0);
    if (e == -110) r = 110;
    pthread_mutex_lock(m);
    m->count = depth ? depth : 1;
    return r;
}
int pthread_cond_wait(cnd *c, mtx *m) { return cond_wait_(c, m, 0, 0); }
int pthread_cond_timedwait(cnd *c, mtx *m, const struct timespec *t) { return cond_wait_(c, m, t, c->clock); }
int pthread_cond_clockwait(cnd *c, mtx *m, int clock, const struct timespec *t) { return cond_wait_(c, m, t, clock); }

/* ---- read-write locks: -1 a writer, n readers ---- */

typedef struct { volatile int state; volatile int waiters; } rwl;
int pthread_rwlock_init(rwl *l, const void *a) { (void)a; memset(l, 0, 56); return 0; }
int pthread_rwlock_destroy(rwl *l) { (void)l; return 0; }
int pthread_rwlock_tryrdlock(rwl *l) { int s = l->state; while (s >= 0) if (__atomic_compare_exchange_n(&l->state, &s, s + 1, 0, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED)) return 0; return 16; }
int pthread_rwlock_trywrlock(rwl *l) { int z = 0; return __atomic_compare_exchange_n(&l->state, &z, -1, 0, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED) ? 0 : 16; }
static int rw_wait(rwl *l, int (*try)(rwl *), const struct timespec *t)
{
    while (try(l)) {
        int s = l->state;
        if (!s) continue;
        __atomic_fetch_add(&l->waiters, 1, __ATOMIC_SEQ_CST);
        if (futex(&l->state, t ? FUTEX_WAIT_BITSET_PRIV | FUTEX_CLOCK_REALTIME : FUTEX_WAIT_PRIV, s, t, ~0) == -110) { __atomic_fetch_sub(&l->waiters, 1, __ATOMIC_SEQ_CST); return 110; }
        __atomic_fetch_sub(&l->waiters, 1, __ATOMIC_SEQ_CST);
    }
    return 0;
}
int pthread_rwlock_rdlock(rwl *l) { return rw_wait(l, pthread_rwlock_tryrdlock, 0); }
int pthread_rwlock_wrlock(rwl *l) { return rw_wait(l, pthread_rwlock_trywrlock, 0); }
int pthread_rwlock_timedrdlock(rwl *l, const struct timespec *t) { return rw_wait(l, pthread_rwlock_tryrdlock, t); }
int pthread_rwlock_timedwrlock(rwl *l, const struct timespec *t) { return rw_wait(l, pthread_rwlock_trywrlock, t); }
int pthread_rwlock_unlock(rwl *l)
{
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
int pthread_spin_trylock(volatile int *l) { return __atomic_exchange_n(l, 1, __ATOMIC_ACQUIRE) ? 16 : 0; }
int pthread_spin_unlock(volatile int *l) { __atomic_store_n(l, 0, __ATOMIC_RELEASE); return 0; }

typedef struct { volatile int lock, count, gen; unsigned need; } barr;
int pthread_barrier_init(barr *b, const void *a, unsigned n) { (void)a; if (!n) return 22; memset(b, 0, sizeof *b); b->need = n; return 0; }
int pthread_barrier_destroy(barr *b) { (void)b; return 0; }
int pthread_barrier_wait(barr *b)
{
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
int mtx_init(mtx *m, int type) { int a = type & 1 ? 1 : 0; return pthread_mutex_init(m, &a); }
int mtx_lock(mtx *m) { return pthread_mutex_lock(m); }
int mtx_unlock(mtx *m) { return pthread_mutex_unlock(m); }
int cnd_init(cnd *c) { return pthread_cond_init(c, 0); }
int cnd_signal(cnd *c) { return pthread_cond_signal(c); }
int cnd_broadcast(cnd *c) { return pthread_cond_broadcast(c); }
int cnd_wait(cnd *c, mtx *m) { return pthread_cond_wait(c, m); }

/*
 * xv6 User-Level Threading Library - Implementation
 * CS-GY 6233 - Introduction to Operating Systems
 */

#include "types.h"
#include "user.h"
#include "uthreads.h"

/* ============================================================
 * GLOBAL STATE
 * ============================================================ */

struct thread threads[MAX_THREADS];
struct thread *current_thread = 0;
int next_tid = 1;

/* ============================================================
 * INTERNAL HELPER FUNCTIONS
 * ============================================================ */

static void thread_entry(void)
{
    void *retval = current_thread->start_routine(current_thread->arg);
    thread_exit(retval);
}

static struct thread* find_thread(int tid)
{
    int i;
    for (i = 0; i < MAX_THREADS; i++) {
        if (threads[i].tid == tid && threads[i].state != T_UNUSED) {
            return &threads[i];
        }
    }
    return 0;
}

/* ============================================================
 * PART 1.1: THREAD INITIALIZATION
 * ============================================================ */

void thread_init(void)
{
    int i;
    
    for (i = 0; i < MAX_THREADS; i++) {
        threads[i].state = T_UNUSED;
        threads[i].tid = 0;
        threads[i].join_tid = -1;
    }
    
    threads[0].tid = next_tid++;
    threads[0].state = T_RUNNING;
    threads[0].join_tid = -1;
    
    current_thread = &threads[0];
}

/* ============================================================
 * PART 1.1: THREAD CREATION
 * ============================================================ */

int thread_create(void* (*start_routine)(void*), void *arg)
{
    int i;
    struct thread *t = 0;
    uint *sp;
    
    for (i = 0; i < MAX_THREADS; i++) {
        if (threads[i].state == T_UNUSED) {
            t = &threads[i];
            break;
        }
    }
    
    if (t == 0) {
        return -1;
    }
    
    t->tid = next_tid++;
    t->state = T_RUNNABLE;
    t->start_routine = start_routine;
    t->arg = arg;
    t->retval = 0;
    t->join_tid = -1;
    
    sp = (uint*)(t->stack + STACK_SIZE);
    
    sp--;
    *sp = 0;  /* Fake return address */
    
    sp--;
    *sp = (uint)thread_entry;  /* Where execution begins */
    
    sp--;
    *sp = 0;  /* %ebp */
    sp--;
    *sp = 0;  /* %ebx */
    sp--;
    *sp = 0;  /* %esi */
    sp--;
    *sp = 0;  /* %edi */
    
    t->sp = (uint)sp;
    
    return t->tid;
}

/* ============================================================
 * PART 1.1: THREAD JOIN
 * ============================================================ */

void* thread_join(int tid)
{
    struct thread *t;
    void *retval;
    
    t = find_thread(tid);
    if (t == 0) {
        return 0;
    }
    
    if (t == current_thread) {
        return 0;
    }
    
    while (t->state != T_ZOMBIE) {
        t->join_tid = current_thread->tid;
        current_thread->state = T_SLEEPING;
        thread_schedule();
    }
    
    retval = t->retval;
    
    t->state = T_UNUSED;
    t->tid = 0;
    t->join_tid = -1;
    
    return retval;
}

/* ============================================================
 * PART 1.1: THREAD EXIT
 * ============================================================ */

void thread_exit(void *retval)
{
    struct thread *waiter;
    
    current_thread->retval = retval;
    current_thread->state = T_ZOMBIE;
    
    if (current_thread->join_tid >= 0) {
        waiter = find_thread(current_thread->join_tid);
        if (waiter != 0 && waiter->state == T_SLEEPING) {
            waiter->state = T_RUNNABLE;
        }
    }
    
    thread_schedule();
    
    printf(1, "thread_exit: ERROR - returned from schedule!\n");
    exit();
}

/* ============================================================
 * PART 1.1: THREAD SELF
 * ============================================================ */

int thread_self(void)
{
    return current_thread->tid;
}

/* ============================================================
 * PART 1.1: THREAD YIELD
 * ============================================================ */

void thread_yield(void)
{
    current_thread->state = T_RUNNABLE;
    thread_schedule();
}

/* ============================================================
 * PART 1.3: SCHEDULER (Round-Robin)
 * ============================================================ */

void thread_schedule(void)
{
    struct thread *old, *next;
    int i, idx, found;
    
    old = current_thread;
    next = 0;
    found = 0;
    
    idx = 0;
    for (i = 0; i < MAX_THREADS; i++) {
        if (&threads[i] == current_thread) {
            idx = i;
            break;
        }
    }
    
    for (i = 1; i <= MAX_THREADS; i++) {
        int check_idx = (idx + i) % MAX_THREADS;
        if (threads[check_idx].state == T_RUNNABLE) {
            next = &threads[check_idx];
            found = 1;
            break;
        }
    }
    
    if (!found) {
        if (old->state == T_RUNNABLE || old->state == T_RUNNING) {
            old->state = T_RUNNING;
            return;
        }
        return;
    }
    
    if (old->state == T_RUNNING) {
        old->state = T_RUNNABLE;
    }
    
    next->state = T_RUNNING;
    current_thread = next;
    
    thread_switch(old, next);
}

/* ============================================================
 * PART 2.1: MUTEX IMPLEMENTATION
 * ============================================================ */

void mutex_init(mutex_t *m)
{
    m->locked = 0;
    m->owner_tid = -1;
    m->wait_count = 0;
}

void mutex_lock(mutex_t *m)
{
    while (m->locked) {
        if (m->wait_count < MAX_WAITERS) {
            m->wait_queue[m->wait_count++] = current_thread->tid;
        }
        
        current_thread->state = T_SLEEPING;
        thread_schedule();
    }
    
    m->locked = 1;
    m->owner_tid = current_thread->tid;
}

void mutex_unlock(mutex_t *m)
{
    struct thread *waiter;
    int i, waiter_tid;
    
    if (m->owner_tid != current_thread->tid) {
        printf(1, "mutex_unlock: ERROR - not owner!\n");
        return;
    }
    
    m->locked = 0;
    m->owner_tid = -1;
    
    if (m->wait_count > 0) {
        waiter_tid = m->wait_queue[0];
        
        for (i = 0; i < m->wait_count - 1; i++) {
            m->wait_queue[i] = m->wait_queue[i + 1];
        }
        m->wait_count--;
        
        waiter = find_thread(waiter_tid);
        if (waiter != 0 && waiter->state == T_SLEEPING) {
            waiter->state = T_RUNNABLE;
        }
    }
}

/* ============================================================
 * PART 2.3: SEMAPHORE IMPLEMENTATION (Extra Credit)
 * ============================================================ */

void sem_init(sem_t *s, int value)
{
    s->count = value;
    s->wait_count = 0;
}

void sem_wait(sem_t *s)
{
    s->count--;
    
    if (s->count < 0) {
        if (s->wait_count < MAX_WAITERS) {
            s->wait_queue[s->wait_count++] = current_thread->tid;
        }
        
        current_thread->state = T_SLEEPING;
        thread_schedule();
    }
}

void sem_post(sem_t *s)
{
    struct thread *waiter;
    int i, waiter_tid;
    
    s->count++;
    
    if (s->count <= 0 && s->wait_count > 0) {
        waiter_tid = s->wait_queue[0];
        
        for (i = 0; i < s->wait_count - 1; i++) {
            s->wait_queue[i] = s->wait_queue[i + 1];
        }
        s->wait_count--;
        
        waiter = find_thread(waiter_tid);
        if (waiter != 0 && waiter->state == T_SLEEPING) {
            waiter->state = T_RUNNABLE;
        }
    }
}

/* ============================================================
 * PART 2.4: CONDITION VARIABLE IMPLEMENTATION (Extra Credit)
 * ============================================================ */

void cond_init(cond_t *c)
{
    c->wait_count = 0;
}

void cond_wait(cond_t *c, mutex_t *m)
{
    if (c->wait_count < MAX_WAITERS) {
        c->wait_queue[c->wait_count++] = current_thread->tid;
    }
    
    mutex_unlock(m);
    
    current_thread->state = T_SLEEPING;
    thread_schedule();
    
    mutex_lock(m);
}

void cond_signal(cond_t *c)
{
    struct thread *waiter;
    int i, waiter_tid;
    
    if (c->wait_count == 0) {
        return;
    }
    
    waiter_tid = c->wait_queue[0];
    
    for (i = 0; i < c->wait_count - 1; i++) {
        c->wait_queue[i] = c->wait_queue[i + 1];
    }
    c->wait_count--;
    
    waiter = find_thread(waiter_tid);
    if (waiter != 0 && waiter->state == T_SLEEPING) {
        waiter->state = T_RUNNABLE;
    }
}

void cond_broadcast(cond_t *c)
{
    struct thread *waiter;
    int i, waiter_tid;
    
    while (c->wait_count > 0) {
        waiter_tid = c->wait_queue[0];
        
        for (i = 0; i < c->wait_count - 1; i++) {
            c->wait_queue[i] = c->wait_queue[i + 1];
        }
        c->wait_count--;
        
        waiter = find_thread(waiter_tid);
        if (waiter != 0 && waiter->state == T_SLEEPING) {
            waiter->state = T_RUNNABLE;
        }
    }
}
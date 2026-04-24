#ifndef UTHREADS_H
#define UTHREADS_H

/*
 * xv6 User-Level Threading Library
 * CS-GY 6233 - Introduction to Operating Systems
 */

/* ============================================================
 * CONSTANTS AND CONFIGURATION
 * ============================================================ */

#define MAX_THREADS   16      /* Maximum number of threads per process */
#define STACK_SIZE    2048    /* 4KB stack per thread (matches xv6 page size) */
#define MAX_WAITERS   8      /* Maximum threads that can wait on a sync primitive */

/* ============================================================
 * THREAD STATES
 * ============================================================ */

#define T_UNUSED    0   /* Slot is available */
#define T_RUNNABLE  1   /* Ready to run, waiting for scheduler */
#define T_RUNNING   2   /* Currently executing on CPU */
#define T_SLEEPING  3   /* Blocked (waiting on mutex, join, condvar, etc.) */
#define T_ZOMBIE    4   /* Finished but not yet joined */

/* ============================================================
 * THREAD STRUCTURE
 * ============================================================ */

struct thread {
    int tid;                        /* Thread ID */
    int state;                      /* Current state (T_UNUSED, T_RUNNABLE, etc.) */
    char stack[STACK_SIZE];         /* Thread's private stack */
    uint sp;                        /* Saved stack pointer */
    
    /* Thread function and argument */
    void* (*start_routine)(void*);  /* Function to execute */
    void *arg;                      /* Argument to pass to function */
    
    /* Return value and join support */
    void *retval;                   /* Return value from thread function */
    int join_tid;                   /* TID of thread waiting to join this one (-1 if none) */
};

/* ============================================================
 * MUTEX STRUCTURE (Part 2.1)
 * ============================================================ */

typedef struct {
    int locked;                     /* 0 = unlocked, 1 = locked */
    int owner_tid;                  /* TID of lock holder (-1 if unlocked) */
    int wait_queue[MAX_WAITERS];    /* TIDs of waiting threads */
    int wait_count;                 /* Number of threads waiting */
} mutex_t;

/* ============================================================
 * SEMAPHORE STRUCTURE (Part 2.3 - Extra Credit)
 * ============================================================ */

typedef struct {
    int count;                      /* Semaphore value (can be negative) */
    int wait_queue[MAX_WAITERS];    /* TIDs of waiting threads */
    int wait_count;                 /* Number of threads waiting */
} sem_t;

/* ============================================================
 * CONDITION VARIABLE STRUCTURE (Part 2.4 - Extra Credit)
 * ============================================================ */

typedef struct {
    int wait_queue[MAX_WAITERS];    /* TIDs of waiting threads */
    int wait_count;                 /* Number of threads waiting */
} cond_t;

/* ============================================================
 * GLOBAL STATE (defined in uthreads.c)
 * ============================================================ */

extern struct thread threads[MAX_THREADS];
extern struct thread *current_thread;
extern int next_tid;

/* ============================================================
 * THREADING API (Part 1)
 * ============================================================ */

void thread_init(void);
int thread_create(void* (*start_routine)(void*), void *arg);
void* thread_join(int tid);
void thread_exit(void *retval);
int thread_self(void);
void thread_yield(void);
void thread_schedule(void);
extern void thread_switch(struct thread *old, struct thread *next);

/* ============================================================
 * MUTEX API (Part 2.1)
 * ============================================================ */

void mutex_init(mutex_t *m);
void mutex_lock(mutex_t *m);
void mutex_unlock(mutex_t *m);

/* ============================================================
 * SEMAPHORE API (Part 2.3 - Extra Credit)
 * ============================================================ */

void sem_init(sem_t *s, int value);
void sem_wait(sem_t *s);
void sem_post(sem_t *s);

/* ============================================================
 * CONDITION VARIABLE API (Part 2.4 - Extra Credit)
 * ============================================================ */

void cond_init(cond_t *c);
void cond_wait(cond_t *c, mutex_t *m);
void cond_signal(cond_t *c);
void cond_broadcast(cond_t *c);

#endif /* UTHREADS_H */
/*
 * reader_writer.c - Part 3.2
 * Writer Priority using Mutexes and Condition Variables
 */

#include "types.h"
#include "user.h"
#include "uthreads.h"

#define NUM_READERS      3
#define NUM_WRITERS      2
#define READS_PER_READER 5
#define WRITES_PER_WRITER 3

int shared_value = 0;

typedef struct {
    mutex_t lock;
    cond_t readers_ok;
    cond_t writers_ok;
    int active_readers;
    int active_writers;
    int waiting_writers;
} rwlock_t;

rwlock_t rwlock;

void rwlock_init(rwlock_t *rw)
{
    mutex_init(&rw->lock);
    cond_init(&rw->readers_ok);
    cond_init(&rw->writers_ok);
    rw->active_readers = 0;
    rw->active_writers = 0;
    rw->waiting_writers = 0;
}

void reader_lock(rwlock_t *rw)
{
    mutex_lock(&rw->lock);
    
    while (rw->active_writers > 0 || rw->waiting_writers > 0) {
        cond_wait(&rw->readers_ok, &rw->lock);
    }
    
    rw->active_readers++;
    mutex_unlock(&rw->lock);
}

void reader_unlock(rwlock_t *rw)
{
    mutex_lock(&rw->lock);
    
    rw->active_readers--;
    
    if (rw->active_readers == 0 && rw->waiting_writers > 0) {
        cond_signal(&rw->writers_ok);
    }
    
    mutex_unlock(&rw->lock);
}

void writer_lock(rwlock_t *rw)
{
    mutex_lock(&rw->lock);
    
    rw->waiting_writers++;
    
    while (rw->active_readers > 0 || rw->active_writers > 0) {
        cond_wait(&rw->writers_ok, &rw->lock);
    }
    
    rw->waiting_writers--;
    rw->active_writers++;
    
    mutex_unlock(&rw->lock);
}

void writer_unlock(rwlock_t *rw)
{
    mutex_lock(&rw->lock);
    
    rw->active_writers--;
    
    if (rw->waiting_writers > 0) {
        cond_signal(&rw->writers_ok);
    } else {
        cond_broadcast(&rw->readers_ok);
    }
    
    mutex_unlock(&rw->lock);
}

void* reader_thread(void *arg)
{
    int id = (int)(uint)arg;
    int i;
    int val;
    
    for (i = 0; i < READS_PER_READER; i++) {
        reader_lock(&rwlock);
        val = shared_value;
        printf(1, "Reader %d: reading value = %d\n", id, val);
        thread_yield();
        reader_unlock(&rwlock);
        thread_yield();
    }
    
    printf(1, "Reader %d: finished\n", id);
    return 0;
}

void* writer_thread(void *arg)
{
    int id = (int)(uint)arg;
    int i;
    int new_val;
    
    for (i = 0; i < WRITES_PER_WRITER; i++) {
        writer_lock(&rwlock);
        new_val = shared_value + 1;
        shared_value = new_val;
        printf(1, "Writer %d: wrote new value = %d\n", id, new_val);
        thread_yield();
        writer_unlock(&rwlock);
        thread_yield();
        thread_yield();
    }
    
    printf(1, "Writer %d: finished\n", id);
    return 0;
}

int main(void)
{
    int reader_tids[NUM_READERS];
    int writer_tids[NUM_WRITERS];
    int i;
    int expected_final;
    
    printf(1, "=== Reader-Writer Lock with Writer Priority ===\n");
    printf(1, "Readers: %d, Writers: %d\n\n", NUM_READERS, NUM_WRITERS);
    
    thread_init();
    rwlock_init(&rwlock);
    
    for (i = 0; i < NUM_READERS; i++) {
        reader_tids[i] = thread_create(reader_thread, (void*)(uint)(i + 1));
    }
    
    for (i = 0; i < NUM_WRITERS; i++) {
        writer_tids[i] = thread_create(writer_thread, (void*)(uint)(i + 1));
    }
    
    thread_yield();
    
    for (i = 0; i < NUM_READERS; i++) {
        thread_join(reader_tids[i]);
    }
    
    for (i = 0; i < NUM_WRITERS; i++) {
        thread_join(writer_tids[i]);
    }
    
    expected_final = NUM_WRITERS * WRITES_PER_WRITER;
    printf(1, "\n--- Results ---\n");
    printf(1, "Final value: %d (expected: %d)\n", shared_value, expected_final);
    
    if (shared_value == expected_final) {
        printf(1, "\n=== Reader-Writer Test PASSED ===\n");
    } else {
        printf(1, "\n=== Reader-Writer Test FAILED ===\n");
    }
    
    exit();
}
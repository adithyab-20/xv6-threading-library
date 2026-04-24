/*
 * mutex_test.c - Shared Counter Test (Part 2.2)
 */

#include "types.h"
#include "user.h"
#include "uthreads.h"

#define NUM_THREADS   3
#define INCREMENTS    1000

int counter_protected = 0;
int counter_unprotected = 0;
mutex_t counter_lock;

void* increment_protected(void *arg)
{
    int id = (int)(uint)arg;
    int i;
    
    for (i = 0; i < INCREMENTS; i++) {
        mutex_lock(&counter_lock);
        counter_protected++;
        mutex_unlock(&counter_lock);
    }
    
    printf(1, "Thread %d: finished incrementing (protected)\n", id);
    return 0;
}

void* increment_unprotected(void *arg)
{
    int id = (int)(uint)arg;
    int i;
    int local_val;
    
    for (i = 0; i < INCREMENTS; i++) {
        local_val = counter_unprotected;
        
        if (i % 100 == 0) {
            thread_yield();
        }
        
        counter_unprotected = local_val + 1;
    }
    
    printf(1, "Thread %d: finished incrementing (unprotected)\n", id);
    return 0;
}

void test_protected(void)
{
    int tids[NUM_THREADS];
    int i;
    int expected;
    
    printf(1, "\n--- Test 1: Protected Counter (WITH mutex) ---\n");
    
    counter_protected = 0;
    mutex_init(&counter_lock);
    
    for (i = 0; i < NUM_THREADS; i++) {
        tids[i] = thread_create(increment_protected, (void*)(uint)(i + 1));
    }
    
    for (i = 0; i < NUM_THREADS; i++) {
        thread_join(tids[i]);
    }
    
    expected = NUM_THREADS * INCREMENTS;
    printf(1, "Final counter: %d (expected %d)\n", counter_protected, expected);
    
    if (counter_protected == expected) {
        printf(1, "PASSED: Mutex protected counter correctly!\n");
    } else {
        printf(1, "FAILED: Counter mismatch!\n");
    }
}

void test_unprotected(void)
{
    int tids[NUM_THREADS];
    int i;
    int expected;
    
    printf(1, "\n--- Test 2: Unprotected Counter (WITHOUT mutex) ---\n");
    printf(1, "(This demonstrates the race condition)\n");
    
    counter_unprotected = 0;
    
    for (i = 0; i < NUM_THREADS; i++) {
        tids[i] = thread_create(increment_unprotected, (void*)(uint)(i + 1));
    }
    
    for (i = 0; i < NUM_THREADS; i++) {
        thread_join(tids[i]);
    }
    
    expected = NUM_THREADS * INCREMENTS;
    printf(1, "Final counter: %d (expected %d)\n", counter_unprotected, expected);
    
    if (counter_unprotected < expected) {
        printf(1, "Race condition demonstrated: %d updates lost!\n", 
               expected - counter_unprotected);
    } else {
        printf(1, "Note: No race observed this run (try again)\n");
    }
}

int main(void)
{
    printf(1, "=== Shared Counter Test ===\n");
    printf(1, "Threads: %d, Increments per thread: %d\n", NUM_THREADS, INCREMENTS);
    
    thread_init();
    
    test_protected();
    test_unprotected();
    
    printf(1, "\n=== Shared Counter Test Complete ===\n");
    exit();
}
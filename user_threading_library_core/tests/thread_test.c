/*
 * thread_test.c - Basic Threading Test (Part 1)
 */

#include "types.h"
#include "user.h"
#include "uthreads.h"

#define NUM_THREADS 3
#define ITERATIONS 5

void* test_thread(void *arg)
{
    int id = (int)(uint)arg;
    int i;
    
    for (i = 0; i < ITERATIONS; i++) {
        printf(1, "Thread %d: iteration %d\n", id, i);
        thread_yield();
    }
    
    printf(1, "Thread %d: exiting with value %d\n", id, id * 10);
    return (void*)(uint)(id * 10);
}

int main(void)
{
    int tids[NUM_THREADS];
    void *retval;
    int i;
    
    printf(1, "=== Thread Test ===\n\n");
    
    thread_init();
    printf(1, "Main thread TID: %d\n\n", thread_self());
    
    printf(1, "Creating %d threads...\n", NUM_THREADS);
    for (i = 0; i < NUM_THREADS; i++) {
        tids[i] = thread_create(test_thread, (void*)(uint)(i + 1));
        if (tids[i] < 0) {
            printf(1, "ERROR: Failed to create thread %d\n", i);
            exit();
        }
        printf(1, "Created thread with TID %d\n", tids[i]);
    }
    printf(1, "\n");
    
    printf(1, "Main thread yielding to let workers run...\n\n");
    for (i = 0; i < 3; i++) {
        thread_yield();
    }
    
    printf(1, "\nMain thread joining workers...\n");
    for (i = 0; i < NUM_THREADS; i++) {
        retval = thread_join(tids[i]);
        printf(1, "Thread %d returned: %d\n", tids[i], (int)(uint)retval);
    }
    
    printf(1, "\n=== Thread Test PASSED ===\n");
    exit();
}
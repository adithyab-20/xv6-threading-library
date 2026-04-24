
/*
 * producer_consumer.c - Part 3.1
 * Using Semaphores and Mutex
 */

#include "types.h"
#include "user.h"
#include "uthreads.h"

#define NUM_PRODUCERS     3
#define NUM_CONSUMERS     2
#define ITEMS_PER_PRODUCER 10
#define BUFFER_SIZE       5
#define TOTAL_ITEMS       (NUM_PRODUCERS * ITEMS_PER_PRODUCER)

int buffer[BUFFER_SIZE];
int buf_in = 0;
int buf_out = 0;

sem_t empty_slots;
sem_t full_slots;
mutex_t buffer_lock;

int items_produced = 0;
int items_consumed = 0;
mutex_t stats_lock;

void* producer(void *arg)
{
    int id = (int)(uint)arg;
    int i;
    int item;
    
    for (i = 0; i < ITEMS_PER_PRODUCER; i++) {
        item = id * 100 + i;
        
        sem_wait(&empty_slots);
        mutex_lock(&buffer_lock);
        
        buffer[buf_in] = item;
        buf_in = (buf_in + 1) % BUFFER_SIZE;
        printf(1, "Producer %d: produced item %d\n", id, item);
        
        mutex_unlock(&buffer_lock);
        sem_post(&full_slots);
        
        mutex_lock(&stats_lock);
        items_produced++;
        mutex_unlock(&stats_lock);
        
        thread_yield();
    }
    
    printf(1, "Producer %d: finished producing\n", id);
    return 0;
}

void* consumer(void *arg)
{
    int id = (int)(uint)arg;
    int item;
    int local_consumed;
    
    while (1) {
        mutex_lock(&stats_lock);
        local_consumed = items_consumed;
        mutex_unlock(&stats_lock);
        
        if (local_consumed >= TOTAL_ITEMS) {
            break;
        }
        
        sem_wait(&full_slots);
        
        mutex_lock(&stats_lock);
        if (items_consumed >= TOTAL_ITEMS) {
            mutex_unlock(&stats_lock);
            sem_post(&full_slots);
            break;
        }
        items_consumed++;
        mutex_unlock(&stats_lock);
        
        mutex_lock(&buffer_lock);
        item = buffer[buf_out];
        buf_out = (buf_out + 1) % BUFFER_SIZE;
        printf(1, "Consumer %d: consumed item %d\n", id, item);
        mutex_unlock(&buffer_lock);
        
        sem_post(&empty_slots);
        thread_yield();
    }
    
    printf(1, "Consumer %d: finished consuming\n", id);
    return 0;
}

int main(void)
{
    int producer_tids[NUM_PRODUCERS];
    int consumer_tids[NUM_CONSUMERS];
    int i;
    
    printf(1, "=== Producer-Consumer Test ===\n");
    printf(1, "Producers: %d, Consumers: %d, Buffer: %d\n\n",
           NUM_PRODUCERS, NUM_CONSUMERS, BUFFER_SIZE);
    
    thread_init();
    
    sem_init(&empty_slots, BUFFER_SIZE);
    sem_init(&full_slots, 0);
    mutex_init(&buffer_lock);
    mutex_init(&stats_lock);
    
    for (i = 0; i < NUM_PRODUCERS; i++) {
        producer_tids[i] = thread_create(producer, (void*)(uint)(i + 1));
    }
    
    for (i = 0; i < NUM_CONSUMERS; i++) {
        consumer_tids[i] = thread_create(consumer, (void*)(uint)(i + 1));
    }
    
    for (i = 0; i < NUM_PRODUCERS; i++) {
        thread_join(producer_tids[i]);
    }
    
    for (i = 0; i < NUM_CONSUMERS; i++) {
        sem_post(&full_slots);
    }
    
    for (i = 0; i < NUM_CONSUMERS; i++) {
        thread_join(consumer_tids[i]);
    }
    
    printf(1, "\n--- Results ---\n");
    printf(1, "Produced: %d, Consumed: %d\n", items_produced, items_consumed);
    
    if (items_consumed == TOTAL_ITEMS) {
        printf(1, "\n=== Producer-Consumer PASSED ===\n");
    } else {
        printf(1, "\n=== Producer-Consumer FAILED ===\n");
    }
    
    exit();
}
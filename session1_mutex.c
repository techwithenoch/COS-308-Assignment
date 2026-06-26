/*
 * Practical Session 1: Mutex Lock Demonstration
 * CSC 308 - Operating Systems
 *
 * Demonstrates mutual exclusion using pthread mutex locks.
 * Compile with: gcc session1_mutex.c -o session1_mutex -lpthread
 * Run with:     ./session1_mutex
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#define NUM_THREADS     5
#define INCREMENTS      100000   // each thread increments this many times

long counter_with_mutex = 0;
long counter_without_mutex = 0;

pthread_mutex_t lock;

/* Thread function: increments counter WITHOUT protection */
void *increment_unsafe(void *arg) {
    for (int i = 0; i < INCREMENTS; i++) {
        counter_without_mutex++;   // race condition here
    }
    return NULL;
}

/* Thread function: increments counter WITH mutex protection */
void *increment_safe(void *arg) {
    for (int i = 0; i < INCREMENTS; i++) {
        pthread_mutex_lock(&lock);
        counter_with_mutex++;      // protected critical section
        pthread_mutex_unlock(&lock);
    }
    return NULL;
}

int main(void) {
    pthread_t threads[NUM_THREADS];

    long expected = (long)NUM_THREADS * INCREMENTS;

    /* ---------- WITHOUT MUTEX ---------- */
    printf("=== Running WITHOUT mutex ===\n");
    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_create(&threads[i], NULL, increment_unsafe, NULL);
    }
    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }
    printf("Expected counter value: %ld\n", expected);
    printf("Actual counter value  : %ld\n", counter_without_mutex);
    if (counter_without_mutex != expected)
        printf("--> Result is INCORRECT (race condition occurred)\n\n");
    else
        printf("--> Result happened to be correct this run (still unsafe!)\n\n");

    /* ---------- WITH MUTEX ---------- */
    printf("=== Running WITH mutex ===\n");
    pthread_mutex_init(&lock, NULL);

    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_create(&threads[i], NULL, increment_safe, NULL);
    }
    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }

    printf("Expected counter value: %ld\n", expected);
    printf("Actual counter value  : %ld\n", counter_with_mutex);
    if (counter_with_mutex == expected)
        printf("--> Result is CORRECT (mutex protected the critical section)\n");
    else
        printf("--> Unexpected: result incorrect even with mutex (check code)\n");

    pthread_mutex_destroy(&lock);

    return 0;
}

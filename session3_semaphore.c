/*
 * Practical Session 3: Semaphore Implementation in C
 * CSC 308 - Operating Systems
 *
 * Compares pthread mutex locks vs POSIX semaphores for protecting a
 * shared counter, then demonstrates a COUNTING semaphore that allows
 * up to N threads into a critical section simultaneously (resource pool).
 *
 * Compile with: gcc session3_semaphore.c -o session3_sem -lpthread
 * Run with:     ./session3_sem
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <semaphore.h>
#include <time.h>

#define NUM_THREADS 8
#define INCREMENTS  100000
#define POOL_SIZE   3        // counting semaphore allows 3 threads at once

long counter_mutex_version = 0;
long counter_sem_version   = 0;

pthread_mutex_t lock;
sem_t binary_sem;     // binary semaphore (0/1) - same role as a mutex
sem_t pool_sem;       // counting semaphore - allows POOL_SIZE concurrent threads

/* ---------- Approach 1: pthread_mutex ---------- */
void *increment_with_mutex(void *arg) {
    for (int i = 0; i < INCREMENTS; i++) {
        pthread_mutex_lock(&lock);
        counter_mutex_version++;
        pthread_mutex_unlock(&lock);
    }
    return NULL;
}

/* ---------- Approach 2: binary semaphore ---------- */
void *increment_with_semaphore(void *arg) {
    for (int i = 0; i < INCREMENTS; i++) {
        sem_wait(&binary_sem);
        counter_sem_version++;
        sem_post(&binary_sem);
    }
    return NULL;
}

/* ---------- Approach 3: counting semaphore (resource pool demo) ---------- */
void *use_resource_pool(void *arg) {
    long id = (long)arg;

    sem_wait(&pool_sem);  // acquire one of POOL_SIZE "connections"
    printf("Thread %ld: acquired a resource slot.\n", id);
    usleep(300000); // simulate doing work with the resource
    printf("Thread %ld: releasing resource slot.\n", id);
    sem_post(&pool_sem);  // release it back to the pool

    return NULL;
}

double elapsed_ms(struct timespec start, struct timespec end) {
    return (end.tv_sec - start.tv_sec) * 1000.0 +
           (end.tv_nsec - start.tv_nsec) / 1e6;
}

int main(void) {
    pthread_t threads[NUM_THREADS];
    struct timespec t0, t1;
    long expected = (long)NUM_THREADS * INCREMENTS;

    pthread_mutex_init(&lock, NULL);
    sem_init(&binary_sem, 0, 1);
    sem_init(&pool_sem, 0, POOL_SIZE);

    /* --- Mutex timing --- */
    clock_gettime(CLOCK_MONOTONIC, &t0);
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_create(&threads[i], NULL, increment_with_mutex, NULL);
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_join(threads[i], NULL);
    clock_gettime(CLOCK_MONOTONIC, &t1);

    printf("=== Mutex Lock Result ===\n");
    printf("Expected: %ld | Actual: %ld | Time: %.2f ms\n\n",
           expected, counter_mutex_version, elapsed_ms(t0, t1));

    /* --- Semaphore timing --- */
    clock_gettime(CLOCK_MONOTONIC, &t0);
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_create(&threads[i], NULL, increment_with_semaphore, NULL);
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_join(threads[i], NULL);
    clock_gettime(CLOCK_MONOTONIC, &t1);

    printf("=== Binary Semaphore Result ===\n");
    printf("Expected: %ld | Actual: %ld | Time: %.2f ms\n\n",
           expected, counter_sem_version, elapsed_ms(t0, t1));

    /* --- Counting semaphore demo --- */
    printf("=== Counting Semaphore (Resource Pool, size = %d) ===\n", POOL_SIZE);
    printf("Watch how only %d threads run the critical section at a time:\n\n", POOL_SIZE);
    for (long i = 0; i < NUM_THREADS; i++)
        pthread_create(&threads[i], NULL, use_resource_pool, (void *)i);
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_join(threads[i], NULL);

    pthread_mutex_destroy(&lock);
    sem_destroy(&binary_sem);
    sem_destroy(&pool_sem);

    printf("\nKey takeaway: semaphores generalize mutexes - a binary semaphore\n");
    printf("behaves like a mutex, while a counting semaphore lets N threads in\n");
    printf("at once, which is ideal for resource pools (DB connections, printers).\n");

    return 0;
}

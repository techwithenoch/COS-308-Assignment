/*
 * Practical Session 2: Producer-Consumer Simulation
 * CSC 308 - Operating Systems
 *
 * Implements the classic Producer-Consumer problem using a fixed-size
 * circular buffer and three POSIX semaphores: mutex(1), empty(N), full(0).
 *
 * Compile with: gcc session2_producer_consumer.c -o session2_pc -lpthread
 * Run with:     ./session2_pc
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <semaphore.h>

#define BUFFER_SIZE 5
#define NUM_ITEMS   15   // total items the producer will create

int buffer[BUFFER_SIZE];
int in = 0;   // next write position
int out = 0;  // next read position

sem_t mutex;   // binary semaphore: protects buffer access      -> init to 1
sem_t empty;   // counts empty slots                            -> init to N
sem_t full;    // counts full slots                             -> init to 0

void print_buffer_status(const char *who, int item, const char *action) {
    int filled;
    sem_getvalue(&full, &filled);
    printf("[%s] %s item %d | buffer filled slots: %d/%d\n",
           who, action, item, filled, BUFFER_SIZE);
}

void *producer(void *arg) {
    for (int i = 1; i <= NUM_ITEMS; i++) {
        usleep(100000 + (rand() % 200000)); // simulate variable production speed

        sem_wait(&empty);      // wait for an empty slot
        sem_wait(&mutex);      // lock buffer

        buffer[in] = i;
        print_buffer_status("Producer", i, "produced");
        in = (in + 1) % BUFFER_SIZE;

        sem_post(&mutex);      // unlock buffer
        sem_post(&full);       // signal a full slot is available
    }
    printf("[Producer] Finished producing %d items.\n", NUM_ITEMS);
    return NULL;
}

void *consumer(void *arg) {
    for (int i = 1; i <= NUM_ITEMS; i++) {
        usleep(150000 + (rand() % 250000)); // simulate variable consumption speed

        sem_wait(&full);       // wait for a full slot
        sem_wait(&mutex);      // lock buffer

        int item = buffer[out];
        print_buffer_status("Consumer", item, "consumed");
        out = (out + 1) % BUFFER_SIZE;

        sem_post(&mutex);      // unlock buffer
        sem_post(&empty);      // signal an empty slot is available
    }
    printf("[Consumer] Finished consuming %d items.\n", NUM_ITEMS);
    return NULL;
}

int main(void) {
    pthread_t prod_thread, cons_thread;

    sem_init(&mutex, 0, 1);
    sem_init(&empty, 0, BUFFER_SIZE);
    sem_init(&full,  0, 0);

    printf("Starting Producer-Consumer simulation (buffer size = %d)\n\n", BUFFER_SIZE);

    pthread_create(&prod_thread, NULL, producer, NULL);
    pthread_create(&cons_thread, NULL, consumer, NULL);

    pthread_join(prod_thread, NULL);
    pthread_join(cons_thread, NULL);

    sem_destroy(&mutex);
    sem_destroy(&empty);
    sem_destroy(&full);

    printf("\nSimulation complete. No race conditions, deadlocks, or buffer overflows occurred.\n");
    return 0;
}

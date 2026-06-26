/*
 * Practical Session 4: Shared Memory Programming
 * CSC 308 - Operating Systems
 *
 * Demonstrates inter-process communication using System V shared memory
 * (shmget/shmat) between a parent and child process, synchronized with
 * POSIX named semaphores so writes and reads don't overlap.
 *
 * Compile with: gcc session4_shared_memory.c -o session4_shm -lpthread
 * Run with:     ./session4_shm
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <semaphore.h>
#include <fcntl.h>

#define SHM_SIZE 1024

typedef struct {
    int   ready_to_read;   // simple flag (not strictly needed, semaphores do the job)
    int   message_count;
    char  message[SHM_SIZE - 2 * sizeof(int)];
} shared_data_t;

#define SEM_WRITE_NAME "/sess4_sem_write"   // parent signals "data is written"
#define SEM_READ_NAME  "/sess4_sem_read"    // child signals "data has been read"

int main(void) {
    /* ---- Step 1: create the shared memory segment ---- */
    key_t key = ftok("session4_shared_memory.c", 65); // unique key from this file
    int shmid = shmget(key, sizeof(shared_data_t), IPC_CREAT | 0666);
    if (shmid < 0) {
        perror("shmget failed");
        exit(1);
    }

    /* ---- Step 4 (prep): create named semaphores for synchronization ---- */
    sem_unlink(SEM_WRITE_NAME); // clean up from any previous run
    sem_unlink(SEM_READ_NAME);

    sem_t *sem_write = sem_open(SEM_WRITE_NAME, O_CREAT, 0666, 0); // starts at 0
    sem_t *sem_read  = sem_open(SEM_READ_NAME,  O_CREAT, 0666, 1); // starts at 1 (writer goes first)

    if (sem_write == SEM_FAILED || sem_read == SEM_FAILED) {
        perror("sem_open failed");
        exit(1);
    }

    pid_t pid = fork();

    if (pid < 0) {
        perror("fork failed");
        exit(1);
    }

    if (pid > 0) {
        /* ---------------- PARENT: writer process ---------------- */
        shared_data_t *shm_ptr = (shared_data_t *)shmat(shmid, NULL, 0); // attach
        if (shm_ptr == (void *)-1) {
            perror("parent: shmat failed");
            exit(1);
        }

        const char *messages[] = {
            "Hello from the parent process!",
            "Shared memory is the fastest IPC mechanism.",
            "This is message number three.",
            "DONE"
        };
        int num_messages = 4;

        for (int i = 0; i < num_messages; i++) {
            sem_wait(sem_read);   // wait until child has finished reading the previous message

            strncpy(shm_ptr->message, messages[i], sizeof(shm_ptr->message) - 1);
            shm_ptr->message_count = i + 1;
            printf("[Parent] Wrote: \"%s\"\n", shm_ptr->message);

            sem_post(sem_write);  // signal child that new data is ready
        }

        wait(NULL); // wait for child to exit

        shmdt(shm_ptr);                 // detach
        shmctl(shmid, IPC_RMID, NULL);  // clean up the shared memory segment

        sem_close(sem_write);
        sem_close(sem_read);
        sem_unlink(SEM_WRITE_NAME);
        sem_unlink(SEM_READ_NAME);

        printf("[Parent] Cleaned up shared memory and semaphores. Exiting.\n");

    } else {
        /* ---------------- CHILD: reader process ---------------- */
        shared_data_t *shm_ptr = (shared_data_t *)shmat(shmid, NULL, 0); // attach
        if (shm_ptr == (void *)-1) {
            perror("child: shmat failed");
            exit(1);
        }

        while (1) {
            sem_wait(sem_write);  // wait until parent has written new data

            printf("[Child]  Read : \"%s\"\n", shm_ptr->message);

            if (strcmp(shm_ptr->message, "DONE") == 0) {
                sem_post(sem_read); // let parent finish its loop cleanly
                break;
            }

            sem_post(sem_read);    // signal parent it's safe to write again
        }

        shmdt(shm_ptr); // detach (parent owns cleanup of the segment itself)
        sem_close(sem_write);
        sem_close(sem_read);

        printf("[Child]  Finished reading. Exiting.\n");
        exit(0);
    }

    return 0;
}

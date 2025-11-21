#include <iostream>
#include <stdio.h>
#include <stdlib.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/types.h>

// 0 => MUTEX
// 1 => EMPTY
// 2 => FULL

key_t MEM_KEY = ftok("producer.cpp", 78);
key_t SEM_KEY = ftok("producer.cpp", 72);

struct commodity {
    double price;
    char name[11]; // Extra one for null character
};

void semWait(int semid, int sem_index) {
    struct sembuf operation;
    operation.sem_num = sem_index; // Which semaphore in the array?
    operation.sem_op = -1;         // Subtract 1
    operation.sem_flg = 0;         // Wait indefinitely if not available

    if (semop(semid, &operation, 1) == -1) {
        perror("sem_wait failed");
        exit(1);
    }
}

// 3. SIGNAL (V Operation) - Increment
void semSignal(int semid, int sem_index) {
    struct sembuf operation;
    operation.sem_num = sem_index; // Which semaphore in the array?
    operation.sem_op = 1;          // Add 1
    operation.sem_flg = 0;

    if (semop(semid, &operation, 1) == -1) {
        perror("sem_signal failed");
        exit(1);
    }
}

// const int sizeofbuffer = /* buffer size */;
// semaphore s = 1, n = 0, e = sizeofbuffer;
// void producer() {
//     while (true) {
//         produce();
//         semWait(e);
//         semWait(s);
//         append();
//         semSignal(s);
//         semSignal(n);
//     }
// }
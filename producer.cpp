#include <csignal>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <random>
#include <stdio.h>
#include <stdlib.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/shm.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

// 0 => MUTEX
// 1 => EMPTY
// 2 => FULL

key_t MEM_KEY = ftok("producer.cpp", 78);
key_t SEM_KEY = ftok("producer.cpp", 72);
void *attach_mem_addr = nullptr;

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

void print_current_time() {
    struct timespec time_;
    // Get the time (Seconds + Nanoseconds)
    clock_gettime(CLOCK_REALTIME, &time_);

    // Convert seconds to calendar time
    struct tm *tm_info = localtime(&time_.tv_sec);

    // Calculate milliseconds (1,000,000 nanosec = 1 millisec)
    int millisec = (int)(time_.tv_nsec / 1000000);

    // Print formatted output: [MM/DD/YYYY HH:MM:SS.msec]
    // tm_year is years since 1900, tm_mon is 0-11
    char buffer[30];
    strftime(buffer, 30, "%m/%d/%Y %H:%M:%S", tm_info);

    std::cerr << "[" << buffer << "."
              << std::setfill('0') << std::setw(3) << millisec
              << "] ";
}

void producer(int shm_id, int sem_id, char *args[]) {
    // initialize variables
    std::string name = args[1];
    double mean = std::stod(args[2]);
    double std_dev = std::stod(args[3]);
    int sleep_time = std::stoi(args[4]);
    int buffer_size = std::stoi(args[5]);

    // ===> VALIDATION CHECK
    // Check the buffer size inputed by the user
    size_t supposed_size = (2 * sizeof(int)) + (buffer_size * sizeof(struct commodity));
    struct shmid_ds shm_info;
    // IPC_STAT asks the OS for details about this memory segment
    if (shmctl(shm_id, IPC_STAT, &shm_info) == -1) {
        perror("shmctl failed");
        exit(1);
    }
    size_t real_size = shm_info.shm_segsz;
    if (real_size != supposed_size) {
        std::cerr << "Buffer size doesn't equal the supposed one" << std::endl;
        exit(0);
    }

    // Attach the producer to the shared memory
    int *i = (int *)shmat(shm_id, NULL, 0);
    attach_mem_addr = (void *)i;
    // int *in_2 = in + 1;
    struct commodity *buff = (struct commodity *)(i + 2); // 0 in the third argument means have read/write access

    // Initialize variables for normal distribution price calculations
    std::default_random_engine generator(std::random_device{}()); // used the sd::random_device to have a different seed each time, resulting in more different prices even with the same std_dev and mean
    std::normal_distribution<double> distribution(mean, std_dev);

    // Producer Loop, produces for an indefinite amount of time
    while (true) {
        std::cerr << "\n"
                  << std::endl;
        // First: Start the production
        // generate the product
        double price = distribution(generator);

        // write generation to stderr
        print_current_time();
        std::cerr << name << ": " << "Generating a new value " << price << std::endl;

        // Try to enter the shared memory
        print_current_time();
        std::cerr << name << ": " << "Trying to get mutex on shared buffer" << std::endl;

        // Wait functions calls
        semWait(sem_id, 1);
        semWait(sem_id, 0);

        // Critical section
        buff[*i].price = price;
        strncpy(buff[*i].name, name.c_str(), 10); // 10 is added for safety, only 10 characters
        buff[*i].name[10] = '\0';                 // add null terminator at the end

        // update the index (here not at the end of the function to prevent race conditions)
        *i = (*i + 1) % buffer_size;

        // write new data appended in the log file
        print_current_time();
        std::cerr << name << ": " << "Placing " << price << " on shared buffer" << std::endl;

        // Signal function calls
        semSignal(sem_id, 0);
        semSignal(sem_id, 2);

        // sleep for 200 ms
        print_current_time();
        std::cerr << name << ": " << "Sleeping for " << sleep_time << " ms" << std::endl;
        usleep(sleep_time * 1000); // usleep takes input in microseconds, 1 milli = 1000 micro
    }
}

void cleanup(int signum) {
    std::cerr << "\nStopping Producer." << std::endl;
    // detach from memory if attached
    if (attach_mem_addr != nullptr) {
        shmdt(attach_mem_addr);
        std::cerr << "producer detached" << std::endl;
    }
    exit(0);
}

int main(int argc, char *argv[]) {
    // Get semaphore and shared memory ids
    int sem_id = semget(SEM_KEY, 0, 0);
    int shm_id = shmget(MEM_KEY, 0, 0);

    if (sem_id == -1) {
        perror("Semaphore not yet created");
        exit(1);
    }
    if (shm_id == -1) {
        perror("Shared Memory not yet initialized");
        exit(1);
    }

    // Call the producer
    signal(SIGINT, cleanup);
    producer(shm_id, sem_id, argv);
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
//         semSignal(n);semaphore s = 1, n = 0, e = sizeofbuffer;
//     }
// }
#include <iostream>
#include <stdio.h>
#include <stdlib.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/types.h>
#include <sys/shm.h>
#include <deque>
#include <map>
#include <string>

key_t MEM_KEY = ftok("producer.cpp", 78);
key_t SEM_KEY = ftok("producer.cpp", 72);

int BUFFER_SIZE;

struct commodity {
    double price;
    char name[11];
};

struct CommodityStats {
    // stores up to 5 prices (Current + Past 4)
    std::deque<double> prices; 
    // to compare against next for arrow direction
    double current_avg = 0.0;
    // to avoid iterating every time  
    double sum = 0.0;          
    // arrow icon for direction
    std::string arrow_icon = "";
};

int get_shmid(){
    int shmid = shmget(MEM_KEY, 2 * sizeof(int) + sizeof(commodity) * BUFFER_SIZE, IPC_CREAT | 0666);
    if (shmid == -1) {
        perror("shmget failed!");
        exit(1);
    }
    return shmid;
}


union semun {
    int val; // Value for SETVAL
    struct semid_ds *buf;
    unsigned short *array;
};

int get_semid(){
    int semid = semget(SEM_KEY, 3, IPC_CREAT | 0666);
    if (semid == -1) {
        perror("semget failed!");
        exit(1);
    }
    return semid;
}

void semWait(int semid, int sem_index) {
    struct sembuf operation;
    // semaphore index in the set
    operation.sem_num = sem_index;
    // decrement semaphore by 1
    operation.sem_op = -1;
    operation.sem_flg = 0;

    if (semop(semid, &operation, 1) == -1) {
        perror("semWait failed!");
        exit(1);
    }
}

void semSignal(int semid, int sem_index) {
    struct sembuf operation;
    // semaphore index in the set
    operation.sem_num = sem_index;
    // increment semaphore by 1 
    operation.sem_op = 1;
    operation.sem_flg = 0;

    if (semop(semid, &operation, 1) == -1) {
        perror("semSignal failed!");
        exit(1);
    }
}

void print_dashboard(const std::map<std::string, CommodityStats>& stats_map) {
    // clear screen
    printf("\033[H\033[J");

    // print Header
    printf("+-------------------------------------+\n");
    printf("| %-10s | %-8s | %-8s | %s |\n", "Currency", "Price", "AvgPrice", "");
    printf("+-------------------------------------+\n");

    for (const auto& pair : stats_map) {
        std::string name = pair.first;
        CommodityStats stats = pair.second;
        double current_price = stats.prices.back();
        double avg_price = stats.current_avg;

        printf("| %-10s | %7.2lf | %7.2lf | %s \n", 
               name.c_str(), current_price, avg_price, stats.arrow_icon.c_str());
    }

    printf("+-------------------------------------+\n");
}

void consume(commodity item, std::map<std::string, CommodityStats>& stats_map) {
    double new_price  = item.price;
    std::string name(item.name);

    // Get stats for this commodity
    CommodityStats& stats = stats_map[name];
    stats.prices.push_back(new_price);
    stats.sum += new_price;

    // maintain only window of 5 prices
    if (stats.prices.size() > 5) {
        double oldest = stats.prices.front();
        stats.sum -= oldest;
        stats.prices.pop_front();
    }

    double new_avg = stats.sum / stats.prices.size();

    std::string arrow = "";
    if (new_avg > stats.current_avg) 
        arrow = "↑";
    else if (new_avg < stats.current_avg) 
        arrow = "↓";

    // store arrow icon in stats
    stats.arrow_icon = arrow;

    // update avg
    stats.current_avg = new_avg;

    // Print Dashboard
    print_dashboard(stats_map);
}

void consumer(int semid, int* out, commodity* buffer) {
    std::map<std::string, CommodityStats> stats_map;

    while (true) {
        semWait(semid, 2); // WAIT FULL
        semWait(semid, 0); // WAIT MUTEX
        // Critical Section
        commodity item = buffer[*out];
        *out = (*out + 1) % BUFFER_SIZE;
        // End Critical Section
        semSignal(semid, 0); // SIGNAL MUTEX
        semSignal(semid, 1); // SIGNAL EMPTY
        // Consume item
        consume(item, stats_map);
    }
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        perror("Buffer Size argument not passed!");
        exit(1);
    }

    BUFFER_SIZE = atoi(argv[1]);

    int shmid = get_shmid();

    int* in = (int*) shmat(shmid, NULL, 0); 
    int* out = in+1;
    commodity* buffer = (commodity*) (out+1);
    *in = 0;
    *out = 0;
    
    int semid = get_semid();
    union semun arg;

    // idx = 0 => MUTEX
    arg.val = 1;
    if (semctl(semid, 0, SETVAL, arg) == -1) {
        perror("semctl MUTEX failed!");
        exit(1);
    }
    
    // idx = 1 => EMPTY
    arg.val = BUFFER_SIZE;
    if (semctl(semid, 1, SETVAL, arg) == -1) {
        perror("semctl EMPTY failed!");
        exit(1);
    }
    
    // idx = 2 => FULL
    arg.val = 0;
    if (semctl(semid, 2, SETVAL, arg) == -1) {
        perror("semctl FULL failed!");
        exit(1);
    }

    consumer(semid, out, buffer);

    return 0;
}
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/sem.h>

union semun {
    int count;
    struct semid_ds *stats;
    unsigned short int *array;
    struct seminfo *infos;
};

int main(void) {
    union semun control;
    struct sembuf P0 = {0, -1, 0}, V0 = {0, 1, 0};        
    struct sembuf P1_child = {1, 1, 0};                   // potomek zwiększa semafor 1
    struct sembuf P1_parent = {1, -1, 0};                 // parent czeka na semafor 1

    key_t key;
    pid_t pid;
    int semid, flag, nsems, step;

   
    key = ftok("/tmp", 'k' + 'm');
    flag = IPC_CREAT | S_IRUSR | S_IWUSR;
    nsems = 2;
    semid = semget(key, nsems, flag);

  
    control.count = 1;
    semctl(semid, 0, SETVAL, control); 
    control.count = 0;
    semctl(semid, 1, SETVAL, control); 

    pid = fork();

    if (!pid) { // proces potomny
        for (step = 0; step < 5; step++) { 
            printf("[%u]...procesu potomny...start\n", (unsigned)getpid());


            semop(semid, &P0, 1); 
            printf("[%u]...krytyczna...start\n", (unsigned)getpid());

            sleep(1);
            printf("[%u]...krytyczna...stop\n", (unsigned)getpid());

            semop(semid, &V0, 1); 

   
            semop(semid, &P1_child, 1);
            printf("[%u]...procesu potomny...stop\n\n", (unsigned)getpid());

        }
        exit(0);
    }

   
    for (step = 0; step < 5; step++) {
        semop(semid, &P1_parent, 1); 
    }

   
    printf("[%u]...proces nadrzędny odzyskał sterowanie \n", (unsigned)getpid());


  
    semctl(semid, 0, IPC_RMID);

    return 0;
}

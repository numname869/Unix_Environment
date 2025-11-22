#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/wait.h>
 
#define NLOOPS 10000000
#define SIZE sizeof(long)
 
int main(void) {
    long *counter;
    pid_t pid;
    int i;
 
    // Tworzymy anonimową pamięć współdzieloną
    counter = mmap(NULL, SIZE, PROT_READ | PROT_WRITE,
                   MAP_SHARED | MAP_ANON, -1, 0);
    if (counter == MAP_FAILED) {
        perror("mmap");
        exit(1);
    }
 
    *counter = 0;  // inicjalizacja licznika
 
    pid = fork();
    if (pid < 0) {
        perror("fork");
        exit(1);
    } else if (pid == 0) {  // dziecko
        for (i = 0; i < NLOOPS; i++) {
            (*counter)++;  
        } 
        exit(0);
    } else {  // rodzic
        for (i = 0; i < NLOOPS; i++) {
            (*counter)++;  
        }
        wait(NULL);
        printf("Wartość licznika: %ld (oczekiwano %d)\n", *counter, 2*NLOOPS);
    }
 
    return 0;
}
 

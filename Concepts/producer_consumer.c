#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#define BUFFER_SIZE 5
#define N 20  // number of items to produce

int buffer[BUFFER_SIZE];
int in = 0;   // next producer index
int out = 0;  // next consumer index
int count_buffer = 0; // number of items in buffer

int output[N]; // stores consumed items
int out_index = 0;


void* producer_no_sync(void* arg) {
    int *data = (int*) arg;
    for (int i = 0; i < N; i++) {
        buffer[in] = data[i];
        in = (in + 1) % BUFFER_SIZE;
    }
    return NULL;
}

void* consumer_no_sync(void* arg) {
    for (int i = 0; i < N; i++) {
        int item = buffer[out];
        output[out_index++] = item;
        out = (out + 1) % BUFFER_SIZE;
    }
    return NULL;
}


pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

void* producer_mutex(void* arg) {
    int *data = (int*) arg;
    for (int i = 0; i < N; i++) {
        pthread_mutex_lock(&mutex);
        buffer[in] = data[i];
        in = (in + 1) % BUFFER_SIZE;
        pthread_mutex_unlock(&mutex);
    }
    return NULL;
}

void* consumer_mutex(void* arg) {
    for (int i = 0; i < N; i++) {
        pthread_mutex_lock(&mutex);
        int item = buffer[out];
        output[out_index++] = item;
        out = (out + 1) % BUFFER_SIZE;
        pthread_mutex_unlock(&mutex);
    }
    return NULL;
}


pthread_mutex_t strong_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t not_full = PTHREAD_COND_INITIALIZER;
pthread_cond_t not_empty = PTHREAD_COND_INITIALIZER;
int count_strong = 0;

void* producer_strong(void* arg) {
    int *data = (int*) arg;
    for (int i = 0; i < N; i++) {
        pthread_mutex_lock(&strong_mutex);
        while (count_strong == BUFFER_SIZE) {
            pthread_cond_wait(&not_full, &strong_mutex);
        }
        buffer[in] = data[i];
        in = (in + 1) % BUFFER_SIZE;
        count_strong++;
        pthread_cond_signal(&not_empty);
        pthread_mutex_unlock(&strong_mutex);
    }
    return NULL;
}

void* consumer_strong(void* arg) {
    for (int i = 0; i < N; i++) {
        pthread_mutex_lock(&strong_mutex);
        while (count_strong == 0) {
            pthread_cond_wait(&not_empty, &strong_mutex);
        }
        int item = buffer[out];
        output[out_index++] = item;
        out = (out + 1) % BUFFER_SIZE;
        count_strong--;
        pthread_cond_signal(&not_full);
        pthread_mutex_unlock(&strong_mutex);
    }
    return NULL;
}


void print_output() {
    printf("Final consumed data:\n");
    for (int i = 0; i < N; i++)
        printf("%d ", output[i]);
    printf("\n");
}


int main() {
    int data[N];
    for (int i = 0; i < N; i++) data[i] = i+1;

    pthread_t prod, cons;

    printf("1. No synchronization \n");
    in = out = count_buffer = out_index = 0;
    pthread_create(&prod, NULL, producer_no_sync, data);
    pthread_create(&cons, NULL, consumer_no_sync, NULL);
    pthread_join(prod, NULL);
    pthread_join(cons, NULL);
    print_output();

    printf("\ 2. Binary mutex \n");
    in = out = count_buffer = out_index = 0;
    pthread_create(&prod, NULL, producer_mutex, data);
    pthread_create(&cons, NULL, consumer_mutex, NULL);
    pthread_join(prod, NULL);
    pthread_join(cons, NULL);
    print_output();

    printf("\n 3. Strong mutex (no starvation) \n");
    in = out = count_buffer = out_index = 0;
    pthread_create(&prod, NULL, producer_strong, data);
    pthread_create(&cons, NULL, consumer_strong, NULL);
    pthread_join(prod, NULL);
    pthread_join(cons, NULL);
    print_output();

    return 0;
}

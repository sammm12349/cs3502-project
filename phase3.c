#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

/*
 * Phase 3: Deadlock Creation
 * We intentionally create a deadlock by having two threads try to
 * transfer money in opposite directions at the same time.
 * Thread 1 locks Account 0 then waits for Account 1.
 * Thread 2 locks Account 1 then waits for Account 0.
 * Neither can proceed - that's a deadlock.
 */

#define NUM_ACCOUNTS 2
#define INITIAL_BALANCE 1000.0

typedef struct {
    int account_id;
    double balance;
    int transaction_count;
    pthread_mutex_t lock;
} Account;

Account accounts[NUM_ACCOUNTS];

void initialize_accounts() {
    for (int i = 0; i < NUM_ACCOUNTS; i++) {
        accounts[i].account_id = i;
        accounts[i].balance = INITIAL_BALANCE;
        accounts[i].transaction_count = 0;
        pthread_mutex_init(&accounts[i].lock, NULL);
    }
}

void cleanup_mutexes() {
    for (int i = 0; i < NUM_ACCOUNTS; i++) {
        pthread_mutex_destroy(&accounts[i].lock);
    }
}

// This function WILL deadlock when two threads call it in opposite directions.
// Thread 1: transfer(0, 1) - locks 0, waits for 1
// Thread 2: transfer(1, 0) - locks 1, waits for 0
// Both threads are stuck waiting forever - circular wait!
void transfer_deadlock(int from_id, int to_id, double amount) {
    printf("Thread %ld: Locking Account %d\n", pthread_self(), from_id);
    pthread_mutex_lock(&accounts[from_id].lock);

    printf("Thread %ld: Locked Account %d, now waiting for Account %d\n",
           pthread_self(), from_id, to_id);

    // delay makes the deadlock happen almost every time
    usleep(100000);

    // this is where we get stuck - other thread already holds this lock
    pthread_mutex_lock(&accounts[to_id].lock);

    // we never reach here if deadlocked
    printf("Thread %ld: Transferring $%.2f from Account %d to Account %d\n",
           pthread_self(), amount, from_id, to_id);

    accounts[from_id].balance -= amount;
    accounts[to_id].balance   += amount;
    accounts[from_id].transaction_count++;
    accounts[to_id].transaction_count++;

    pthread_mutex_unlock(&accounts[to_id].lock);
    pthread_mutex_unlock(&accounts[from_id].lock);
}

// Thread 1 transfers from Account 0 to Account 1
void *thread_one(void *arg) {
    printf("\nThread 1: Starting transfer from Account 0 to Account 1\n");
    transfer_deadlock(0, 1, 200.0);
    printf("Thread 1: Transfer complete\n");
    return NULL;
}

// Thread 2 transfers in the opposite direction - this causes the deadlock
void *thread_two(void *arg) {
    printf("\nThread 2: Starting transfer from Account 1 to Account 0\n");
    transfer_deadlock(1, 0, 200.0);
    printf("Thread 2: Transfer complete\n");
    return NULL;
}

int main() {
    printf("=== Phase 3: Deadlock Creation Demo ===\n\n");

    initialize_accounts();

    printf("Initial State:\n");
    for (int i = 0; i < NUM_ACCOUNTS; i++) {
        printf("  Account %d: $%.2f\n", i, accounts[i].balance);
    }

    printf("\nStarting two threads that will deadlock...\n");
    printf("Thread 1 will lock Account 0 then try to lock Account 1\n");
    printf("Thread 2 will lock Account 1 then try to lock Account 0\n");
    printf("Neither can proceed - watch them get stuck!\n\n");

    pthread_t t1, t2;
    pthread_create(&t1, NULL, thread_one, NULL);
    pthread_create(&t2, NULL, thread_two, NULL);

    // wait 5 seconds then declare deadlock
    time_t start_time = time(NULL);

    while (1) {
        sleep(1);
        double elapsed = difftime(time(NULL), start_time);
        printf("Waiting... %.0f seconds elapsed\n", elapsed);

        if (elapsed >= 5) {
            printf("\n*** DEADLOCK DETECTED! ***\n");
            printf("Threads have been stuck for 5 seconds and cannot proceed.\n\n");
            printf("The four Coffman conditions are all present:\n");
            printf("1. Mutual Exclusion - only one thread can hold each account lock\n");
            printf("2. Hold and Wait    - each thread holds one lock and waits for another\n");
            printf("3. No Preemption    - we cannot force a thread to release its lock\n");
            printf("4. Circular Wait    - Thread 1 waits for Thread 2, Thread 2 waits for Thread 1\n");
            break;
        }
    }

    printf("\nProgram terminating due to deadlock.\n");
    printf("Phase 4 will show how to fix this!\n");
    exit(1);

    return 0;
}

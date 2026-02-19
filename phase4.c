#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

/*
 * Phase 4: Deadlock Resolution
 * We fix the deadlock from phase 3 using lock ordering.
 * The rule is simple - always lock the lower account ID first.
 * This breaks the circular wait condition so deadlock can never happen.
 */

#define NUM_ACCOUNTS 2
#define NUM_THREADS 4
#define TRANSACTIONS_PER_THREAD 10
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

// Safe transfer using lock ordering to prevent deadlock.
// No matter which direction the transfer goes, we always lock
// the lower ID account first - this eliminates circular wait.
void transfer_safe(int teller_id, int from_id, int to_id, double amount) {
    // always lock lower ID first regardless of transfer direction
    int first  = from_id < to_id ? from_id : to_id;
    int second = from_id < to_id ? to_id   : from_id;

    pthread_mutex_lock(&accounts[first].lock);
    pthread_mutex_lock(&accounts[second].lock);

    if (accounts[from_id].balance >= amount) {
        accounts[from_id].balance -= amount;
        accounts[to_id].balance   += amount;
        accounts[from_id].transaction_count++;
        accounts[to_id].transaction_count++;
        printf("Teller %d: Transferred $%.2f from Account %d to Account %d\n",
               teller_id, amount, from_id, to_id);
    } else {
        printf("Teller %d: Skipped - insufficient funds in Account %d\n",
               teller_id, from_id);
    }

    // unlock in reverse order
    pthread_mutex_unlock(&accounts[second].lock);
    pthread_mutex_unlock(&accounts[first].lock);
}

// Each thread does transfers in both directions - this would deadlock
// in phase 3 but works fine here because of lock ordering
void *teller_thread(void *arg) {
    int teller_id = *(int *)arg;
    unsigned int seed = time(NULL) ^ pthread_self();

    for (int i = 0; i < TRANSACTIONS_PER_THREAD; i++) {
        double amount = (rand_r(&seed) % 100) + 1;

        // alternate directions - would cause deadlock without lock ordering
        if (i % 2 == 0) {
            transfer_safe(teller_id, 0, 1, amount);
        } else {
            transfer_safe(teller_id, 1, 0, amount);
        }
    }

    return NULL;
}

int main() {
    printf("=== Phase 4: Deadlock Resolution Demo ===\n\n");
    printf("Strategy: Lock Ordering\n");
    printf("Rule: Always lock the lower account ID first.\n");
    printf("This breaks the circular wait condition from phase 3.\n\n");

    initialize_accounts();

    printf("Initial State:\n");
    for (int i = 0; i < NUM_ACCOUNTS; i++) {
        printf("  Account %d: $%.2f\n", i, accounts[i].balance);
    }

    double expected_total = NUM_ACCOUNTS * INITIAL_BALANCE;
    printf("\nExpected total: $%.2f\n\n", expected_total);

    pthread_t threads[NUM_THREADS];
    int thread_ids[NUM_THREADS];

    // time how long it takes with deadlock resolution
    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    for (int i = 0; i < NUM_THREADS; i++) {
        thread_ids[i] = i;
        pthread_create(&threads[i], NULL, teller_thread, &thread_ids[i]);
    }

    // wait for all threads to finish
    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }

    clock_gettime(CLOCK_MONOTONIC, &end);
    double elapsed = (end.tv_sec - start.tv_sec) +
                     (end.tv_nsec - start.tv_nsec) / 1e9;

    printf("\n=== Final Results ===\n");
    double actual_total = 0.0;
    for (int i = 0; i < NUM_ACCOUNTS; i++) {
        printf("  Account %d: $%.2f (%d transactions)\n",
               i, accounts[i].balance, accounts[i].transaction_count);
        actual_total += accounts[i].balance;
    }

    printf("\nExpected total: $%.2f\n", expected_total);
    printf("Actual total:   $%.2f\n", actual_total);
    printf("Difference:     $%.2f\n", actual_total - expected_total);
    printf("Execution time: %.4f seconds\n", elapsed);

    if (actual_total == expected_total) {
        printf("\nNo deadlock - lock ordering resolution working!\n");
        printf("Circular wait eliminated by always locking lower ID first.\n");
    } else {
        printf("\nSomething went wrong.\n");
    }

    cleanup_mutexes();
    return 0;
}

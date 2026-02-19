#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

/*
 * Phase 2: Mutex Protection
 * Instead of random deposits/withdrawals, we transfer money between accounts.
 * Since money just moves around, the total should always stay at $2000.
 * Mutexes make sure only one thread touches an account at a time.
 */

#define NUM_ACCOUNTS 2
#define NUM_THREADS 4
#define TRANSACTIONS_PER_THREAD 10
#define INITIAL_BALANCE 1000.0

typedef struct {
    int account_id;
    double balance;
    int transaction_count;
    pthread_mutex_t lock;  // added in phase 2 - protects this account's balance
} Account;

Account accounts[NUM_ACCOUNTS];

void initialize_accounts() {
    for (int i = 0; i < NUM_ACCOUNTS; i++) {
        accounts[i].account_id = i;
        accounts[i].balance = INITIAL_BALANCE;
        accounts[i].transaction_count = 0;
        pthread_mutex_init(&accounts[i].lock, NULL);  // set up each account's mutex
    }
}

// Moves money from one account to another with full mutex protection.
// We always lock the lower account ID first - this prevents deadlock later.
void transfer_safe(int teller_id, int from_id, int to_id, double amount) {
    int first  = from_id < to_id ? from_id : to_id;
    int second = from_id < to_id ? to_id   : from_id;

    pthread_mutex_lock(&accounts[first].lock);   // lock first account
    pthread_mutex_lock(&accounts[second].lock);  // lock second account

    // only transfer if the source account has enough money
    if (accounts[from_id].balance >= amount) {
        accounts[from_id].balance -= amount;
        accounts[to_id].balance   += amount;
        accounts[from_id].transaction_count++;
        accounts[to_id].transaction_count++;
        printf("Teller %d: Transferred $%.2f from Account %d to Account %d\n",
               teller_id, amount, from_id, to_id);
    } else {
        printf("Teller %d: Skipped transfer - insufficient funds in Account %d\n",
               teller_id, from_id);
    }

    pthread_mutex_unlock(&accounts[second].lock);  // unlock in reverse order
    pthread_mutex_unlock(&accounts[first].lock);
}

void cleanup_mutexes() {
    for (int i = 0; i < NUM_ACCOUNTS; i++) {
        pthread_mutex_destroy(&accounts[i].lock);
    }
}

// Each thread alternates transferring money back and forth between accounts
void *teller_thread(void *arg) {
    int teller_id = *(int *)arg;
    unsigned int seed = time(NULL) ^ pthread_self();

    for (int i = 0; i < TRANSACTIONS_PER_THREAD; i++) {
        double amount = (rand_r(&seed) % 100) + 1;

        // alternate direction so money flows both ways
        if (i % 2 == 0) {
            transfer_safe(teller_id, 0, 1, amount);
        } else {
            transfer_safe(teller_id, 1, 0, amount);
        }
    }

    return NULL;
}

int main() {
    printf("=== Phase 2: Mutex Protection Demo ===\n\n");

    initialize_accounts();

    printf("Initial State:\n");
    for (int i = 0; i < NUM_ACCOUNTS; i++) {
        printf("  Account %d: $%.2f\n", i, accounts[i].balance);
    }

    double expected_total = NUM_ACCOUNTS * INITIAL_BALANCE;
    printf("\nExpected total: $%.2f\n\n", expected_total);

    pthread_t threads[NUM_THREADS];
    int thread_ids[NUM_THREADS];

    // time the execution so we can compare against phase 1
    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    for (int i = 0; i < NUM_THREADS; i++) {
        thread_ids[i] = i;
        pthread_create(&threads[i], NULL, teller_thread, &thread_ids[i]);
    }

    // wait for all threads to finish before checking results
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
        printf("\nAll balances correct - mutex protection working!\n");
    } else {
        printf("\nSomething went wrong - check your mutex usage.\n");
    }

    cleanup_mutexes();
    return 0;
}

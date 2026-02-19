#include <pthread.h>  // POSIX threads
#include <stdio.h>    // printf
#include <stdlib.h>   // rand_r
#include <time.h>     // time()
#include <unistd.h>   // usleep

/*
 * Phase 1: Race Conditions Demo
 *
 * We have 4 teller threads all touching the same bank accounts at the
 * same time with zero protection. This causes race conditions - meaning
 * threads overwrite each other's work and money just disappears.
 * Run it a few times and you'll get a different wrong answer each time.
 */

#define NUM_ACCOUNTS 2
#define NUM_THREADS 4
#define TRANSACTIONS_PER_THREAD 10
#define INITIAL_BALANCE 1000.0

typedef struct {
    int account_id;
    double balance;         // multiple threads will fight over this value
    int transaction_count;
} Account;

// every thread can see and modify this at the same time - that's the problem
Account accounts[NUM_ACCOUNTS];


// Deposit with no protection
// The problem: reading the balance and writing it back are two separate steps.
// Another thread can sneak in between them and we end up overwriting each other.
void deposit_unsafe(int account_id, double amount) {
    double current_balance = accounts[account_id].balance;  // read
    usleep(1);  // tiny pause that makes the race condition way more likely to show up
    double new_balance = current_balance + amount;          // modify
    accounts[account_id].balance = new_balance;             // write back (risky!)
    accounts[account_id].transaction_count++;
}

// Same problem as deposit, just subtracting instead
void withdrawal_unsafe(int account_id, double amount) {
    double current_balance = accounts[account_id].balance;  // read
    usleep(1);
    double new_balance = current_balance - amount;          // modify
    accounts[account_id].balance = new_balance;             // write back (risky!)
    accounts[account_id].transaction_count++;
}


// This is what each thread runs - acts like a bank teller doing random transactions
void *teller_thread(void *arg) {
    int teller_id = *(int *)arg;

    // each thread needs its own random seed otherwise they all do the exact same thing
    // we use rand_r() instead of rand() because rand() isn't safe to use across threads
    unsigned int seed = time(NULL) ^ pthread_self();

    for (int i = 0; i < TRANSACTIONS_PER_THREAD; i++) {
        int account_idx = rand_r(&seed) % NUM_ACCOUNTS;  // pick a random account
        double amount = (rand_r(&seed) % 100) + 1;       // random amount $1-$100
        int operation = rand_r(&seed) % 2;               // flip a coin: deposit or withdraw

        if (operation == 1) {
            deposit_unsafe(account_idx, amount);
            printf("Teller %d: Deposited  $%.2f to   Account %d\n",
                   teller_id, amount, account_idx);
        } else {
            withdrawal_unsafe(account_idx, amount);
            printf("Teller %d: Withdrew   $%.2f from Account %d\n",
                   teller_id, amount, account_idx);
        }
    }

    return NULL;
}


int main() {
    printf("=== Phase 1: Race Conditions Demo ===\n\n");

    // set up each account with a starting balance
    for (int i = 0; i < NUM_ACCOUNTS; i++) {
        accounts[i].account_id = i;
        accounts[i].balance = INITIAL_BALANCE;
        accounts[i].transaction_count = 0;
    }

    printf("Initial State:\n");
    for (int i = 0; i < NUM_ACCOUNTS; i++) {
        printf("  Account %d: $%.2f\n", i, accounts[i].balance);
    }

    // total money in the system should never change - deposits and withdrawals cancel out
    double expected_total = NUM_ACCOUNTS * INITIAL_BALANCE;
    printf("\nExpected total: $%.2f\n\n", expected_total);

    pthread_t threads[NUM_THREADS];
    int thread_ids[NUM_THREADS];
    // we store IDs in their own array so each thread gets a stable pointer to its own ID
    // if we passed &i from the loop directly, all threads would share the same changing value

    // fire up all the threads
    for (int i = 0; i < NUM_THREADS; i++) {
        thread_ids[i] = i;
        pthread_create(&threads[i], NULL, teller_thread, &thread_ids[i]);
    }

    // wait for every thread to finish before we check the results
    // without this, main could exit before the threads are done
    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }

    // show what actually happened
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

    // if these don't match, a race condition ate some money
    if (actual_total != expected_total) {
        printf("\n*** RACE CONDITION DETECTED! ***\n");
        printf("Run it a few more times - you'll get a different wrong answer each time.\n");
    }

    return 0;
}

// consumer
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <signal.h>
#include <getopt.h>

static volatile sig_atomic_t shutdown_flag = 0;
static volatile sig_atomic_t stats_flag = 0;

static unsigned long long bytes_read_total = 0;

void handle_sigint(int sig) { (void)sig; shutdown_flag = 1; }
void handle_sigusr1(int sig) { (void)sig; stats_flag = 1; }

int main(int argc, char *argv[]) {
    int verbose = 0;

    int opt;
    while ((opt = getopt(argc, argv, "v")) != -1) {
        switch (opt) {
            case 'v': verbose = 1; break;
            default:
                fprintf(stderr, "Usage: %s [-v]\n", argv[0]);
                return 1;
        }
    }

    struct sigaction sa_int;
    memset(&sa_int, 0, sizeof(sa_int));
    sa_int.sa_handler = handle_sigint;
    sigemptyset(&sa_int.sa_mask);
    sigaction(SIGINT, &sa_int, NULL);

    struct sigaction sa_usr1;
    memset(&sa_usr1, 0, sizeof(sa_usr1));
    sa_usr1.sa_handler = handle_sigusr1;
    sigemptyset(&sa_usr1.sa_mask);
    sigaction(SIGUSR1, &sa_usr1, NULL);

    char buffer[4096];

    while (!shutdown_flag) {
        size_t n = fread(buffer, 1, sizeof(buffer), stdin);
        if (n > 0) {
            bytes_read_total += n;
            fwrite(buffer, 1, n, stdout);
            fflush(stdout);
        }

        if (stats_flag) {
            fprintf(stderr, "CONSUMER stats: bytes_read=%llu\n", bytes_read_total);
            stats_flag = 0;
        }

        if (n < sizeof(buffer)) {
            if (feof(stdin)) break;
            if (ferror(stdin)) break;
        }
    }

    if (stats_flag) {
        fprintf(stderr, "CONSUMER stats: bytes_read=%llu\n", bytes_read_total);
        stats_flag = 0;
    }

    if (verbose) {
        fprintf(stderr, "CONSUMER exiting: bytes_read=%llu\n", bytes_read_total);
    }

    return 0;
}

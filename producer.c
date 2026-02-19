#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <string.h>

volatile sig_atomic_t shutdown_flag = 0;
volatile sig_atomic_t stats_flag = 0;
size_t bytes_read = 0;

void handle_sigint(int sig) {
    shutdown_flag = 1;
}

void handle_sigusr1(int sig) {
    stats_flag = 1;
}

int main(int argc, char *argv[]) {
    int opt;
    char *filename = NULL;
    size_t buffer_size = 4096;

    while ((opt = getopt(argc, argv, "f:b:")) != -1) {
        switch (opt) {
            case 'f':
                filename = optarg;
                break;
            case 'b':
                buffer_size = atoi(optarg);
                break;
            default:
                fprintf(stderr, "Usage: %s [-f file] [-b size]\n", argv[0]);
                return 1;
        }
    }

    FILE *input = stdin;
    if (filename) {
        input = fopen(filename, "r");
        if (!input) {
            perror("fopen");
            return 1;
        }
    }

    struct sigaction sa;
    sa.sa_handler = handle_sigint;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGINT, &sa, NULL);

    sa.sa_handler = handle_sigusr1;
    sigaction(SIGUSR1, &sa, NULL);

    char *buffer = malloc(buffer_size);
    if (!buffer) {
        perror("malloc");
        return 1;
    }

    while (!shutdown_flag) {
        size_t n = fread(buffer, 1, buffer_size, input);

        if (n > 0) {
            fwrite(buffer, 1, n, stdout);
            fflush(stdout);
            bytes_read += n;
        }

        if (stats_flag) {
            fprintf(stderr, "PRODUCER stats: bytes_read=%zu\n", bytes_read);
            stats_flag = 0;
        }

        if (n < buffer_size) {
            break;
        }

        usleep(10000);
    }

    fprintf(stderr, "PRODUCER exiting: bytes_read=%zu\n", bytes_read);

    free(buffer);
    if (input != stdin) fclose(input);
    return 0;
}


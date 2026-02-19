#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/wait.h>

int main() {
    int pipe1[2];
    int pipe2[2];
    pid_t pid;

    char parent_msg[] = "Hello from parent!";
    char child_reply[] = "Hello from child!";
    char buffer[256];

    if (pipe(pipe1) == -1) {
        perror("pipe1");
        return 1;
    }
    if (pipe(pipe2) == -1) {
        perror("pipe2");
        return 1;
    }

    pid = fork();
    if (pid < 0) {
        perror("fork");
        return 1;
    }

    if (pid == 0) {
        close(pipe1[1]);
        close(pipe2[0]);

        memset(buffer, 0, sizeof(buffer));
        read(pipe1[0], buffer, sizeof(buffer) - 1);
        printf("Child received: %s\n", buffer);

        write(pipe2[1], child_reply, strlen(child_reply) + 1);

        close(pipe1[0]);
        close(pipe2[1]);
        return 0;
    } else {
        close(pipe1[0]);
        close(pipe2[1]);

        write(pipe1[1], parent_msg, strlen(parent_msg) + 1);

        memset(buffer, 0, sizeof(buffer));
        read(pipe2[0], buffer, sizeof(buffer) - 1);
        printf("Parent received: %s\n", buffer);

        close(pipe1[1]);
        close(pipe2[0]);
        wait(NULL);
    }

    return 0;
}

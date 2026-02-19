#include <stdio.h>
#include <time.h>
#include <string.h>

int main() {
    FILE *logfile;
    char message[100];
    time_t current_time;

    logfile = fopen("owltech.log", "a");
    if (logfile == NULL) {
        printf("Error: Could not open log file\n");
        return 1;
    }

    printf("Enter log message: ");
    fgets(message, sizeof(message), stdin);
    message[strcspn(message, "\n")] = '\0';

    time(&current_time);
    fprintf(logfile, "[%s] %s\n", ctime(&current_time), message);

    fclose(logfile);

    printf("Log entry saved!\n");
    return 0;
}


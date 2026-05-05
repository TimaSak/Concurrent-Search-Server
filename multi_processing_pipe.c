#include "common.h"

int main(void) {
    srand(time(NULL));
    char keyword[100];

    printf("--- MULTI-PROCESS SEARCH (One Pipe Per Child) ---\n");

    while (1) {
        printf("\nEnter keyword: ");
        scanf("%99s", keyword);
        if (strcasecmp(keyword, "EXIT") == 0) break;

        TOTAL_SYSTEM_MATCHES = 0;

        if (FILE_COUNT > 0) free_file_list();
        collect_files("../HTU");

        printf("Found %d files. Starting Forking...\n", FILE_COUNT);

        struct timeval start, end;
        gettimeofday(&start, NULL);

        int (*pipes)[2] = malloc(sizeof(int[2]) * FILE_COUNT);
        if (pipes == NULL) {
            perror("Memory allocation for pipes failed");
            exit(1);
        }

        for (int i = 0; i < FILE_COUNT; i++) {
            if (pipe(pipes[i]) == -1) {
                perror("Pipe creation failed");
                exit(1);
            }

            pid_t pid = fork();

            if (pid == 0) {
                close(pipes[i][0]);
                search_in_file(FILE_LIST[i], keyword);
                write(pipes[i][1], &TOTAL_SYSTEM_MATCHES, sizeof(int));
                close(pipes[i][1]);
                free(pipes);
                exit(0);
            }

            close(pipes[i][1]);
        }

        for (int i = 0; i < FILE_COUNT; i++) {
            int child_matches = 0;

            if (read(pipes[i][0], &child_matches, sizeof(int)) > 0) {
                TOTAL_SYSTEM_MATCHES += child_matches;
            }

            close(pipes[i][0]);
            wait(NULL);
        }

        free(pipes);

        gettimeofday(&end, NULL);
        double elapsed = (end.tv_sec - start.tv_sec) + (end.tv_usec - start.tv_usec) / 1000000.0;

        printf("--- REPORT ---\n");
        printf("Total Matches: %d\n", TOTAL_SYSTEM_MATCHES);
        printf("Time Elapsed: %.6f seconds\n", elapsed);
    }

    free_file_list();
    return 0;
}
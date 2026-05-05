#include "common.h"
#include <sys/wait.h>

int main(void) {
    srand(time(NULL));
    char keyword[100];

    printf("--- MULTI-PROCESS SEARCH (Single Shared Pipe) ---\n");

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

        int global_pipe[2];
        if (pipe(global_pipe) == -1) {
            perror("Pipe creation failed");
            exit(1);
        }

        for (int i = 0; i < FILE_COUNT; i++) {
            pid_t pid = fork();

            if (pid == 0) {
                close(global_pipe[0]);
                search_in_file(FILE_LIST[i], keyword);
                write(global_pipe[1], &TOTAL_SYSTEM_MATCHES, sizeof(int));
                close(global_pipe[1]);
                exit(0);
            }
        }

        close(global_pipe[1]);

        int child_matches = 0;

        for (int i = 0; i < FILE_COUNT; i++) {
            if (read(global_pipe[0], &child_matches, sizeof(int)) > 0) {
                TOTAL_SYSTEM_MATCHES += child_matches;
            }
        }

        for (int i = 0; i < FILE_COUNT; i++) {
            wait(NULL);
        }

        close(global_pipe[0]);

        gettimeofday(&end, NULL);
        double elapsed = (end.tv_sec - start.tv_sec) + (end.tv_usec - start.tv_usec) / 1000000.0;

        printf("--- REPORT ---\n");
        printf("Total Matches: %d\n", TOTAL_SYSTEM_MATCHES);
        printf("Time Elapsed: %.6f seconds\n", elapsed);
    }

    free_file_list();
    return 0;
}
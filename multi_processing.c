#include "common.h"

int main(void) {
    srand(time(NULL));
    char keyword[100];

    printf("--- MULTI-PROCESS SEARCH ---\n");

    while (1) {
        printf("\nEnter keyword: ");
        scanf("%99s", keyword);
        if (strcasecmp(keyword, "EXIT") == 0) break;

        TOTAL_SYSTEM_MATCHES = 0;

        if (FILE_COUNT > 0) free_file_list();
        collect_files("../HTU");

        printf("Found %d files to process. Starting Forking...\n", FILE_COUNT);

        struct timeval start, end;
        gettimeofday(&start, NULL);

        for (int i = 0; i < FILE_COUNT; i++) {
            pid_t pid = fork();

            if (pid == 0) {
                search_in_file(FILE_LIST[i], keyword);
                printf("Process number %d, found %d matches \n", (i + 1), TOTAL_SYSTEM_MATCHES);
                exit(0);
            }
        }

        while(wait(NULL) > 0);

        gettimeofday(&end, NULL);
        double elapsed = (end.tv_sec - start.tv_sec) + (end.tv_usec - start.tv_usec) / 1000000.0;
        printf("Time Elapsed: %.6f seconds\n", elapsed);
    }

    free_file_list();
    return 0;
}
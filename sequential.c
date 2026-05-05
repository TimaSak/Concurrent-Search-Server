#include "common.h"

int main(void) {
    srand(time(NULL));
    char keyword[100];

    printf("--- SEQUENTIAL SEARCH ---\n");
    printf("Type 'EXIT' to quit.\n");

    while (1) {
        printf("\nEnter keyword: ");
        scanf("%99s", keyword);
        if (strcasecmp(keyword, "EXIT") == 0) break;

        TOTAL_SYSTEM_MATCHES = 0;

        if (FILE_COUNT > 0) free_file_list();

        collect_files("../HTU");
        printf("Found %d files. Searching...\n", FILE_COUNT);

        struct timeval start, end;
        gettimeofday(&start, NULL);

        for (int i = 0; i < FILE_COUNT; i++) {
            search_in_file(FILE_LIST[i], keyword);
        }

        gettimeofday(&end, NULL);
        double elapsed = (end.tv_sec - start.tv_sec) + (end.tv_usec - start.tv_usec) / 1000000.0;

        printf("--- REPORT ---\n");
        printf("Total Matches: %d\n", TOTAL_SYSTEM_MATCHES);
        printf("Time Elapsed: %.6f seconds\n", elapsed);
    }

    free_file_list();
    return 0;
}
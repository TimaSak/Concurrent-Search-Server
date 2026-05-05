#include "common.h"
#include <pthread.h>

typedef struct {
    char *filename;
    char *keyword;
} ThreadArgs;

void *thread_search(void *arg) {
    ThreadArgs *data = (ThreadArgs *) arg;
    search_in_file(data->filename, data->keyword);
    free(data);
}

int main(void) {
    srand(time(NULL));
    char keyword[100];

    printf("--- MULTI-THREADED SEARCH (With Race Condition) ---\n");

    while (1) {
        printf("\nEnter keyword: ");
        scanf("%99s", keyword);
        if (strcasecmp(keyword, "EXIT") == 0) break;

        TOTAL_SYSTEM_MATCHES = 0;

        if (FILE_COUNT > 0) free_file_list();
        collect_files("../HTU");

        printf("Found %d files. Starting Threads...\n", FILE_COUNT);

        struct timeval start, end;
        gettimeofday(&start, NULL);


        /*************************************************/

        pthread_t threads[FILE_COUNT];

        for (int i = 0; i < FILE_COUNT; i++) {
            ThreadArgs *args = malloc(sizeof(ThreadArgs));
            args->filename = FILE_LIST[i];
            args->keyword = keyword;

            if (pthread_create(&threads[i], NULL, thread_search, (void *) args) != 0) {
                perror("Failed to create thread");
            }
        }

        for (int i = 0; i < FILE_COUNT; i++) {
            pthread_join(threads[i], NULL);
        }

        /*************************************************/

        gettimeofday(&end, NULL);
        double elapsed = (end.tv_sec - start.tv_sec) + (end.tv_usec - start.tv_usec) / 1000000.0;

        printf("--- REPORT ---\n");
        // The result here will likely be WRONG (less than the real number)
        // because of the race condition.
        printf("Total Matches: %d\n", TOTAL_SYSTEM_MATCHES);
        printf("Time Elapsed: %.6f seconds\n", elapsed);
    }

    free_file_list();
    return 0;
}
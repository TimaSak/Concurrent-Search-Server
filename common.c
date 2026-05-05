#include "common.h"     // common functions header file
#include <stdio.h>      // printf
#include <stdlib.h>     // malloc, free, rand, srand
#include <fcntl.h>      // open
#include <unistd.h>     // read, close, access, chdir, getcwd
#include <dirent.h>     // opendir, readdir
#include <sys/stat.h>   // stat
#include <string.h>     // strstr
#include <ctype.h>      // tolower
#include <time.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <pthread.h>

#define LOG_FILE "server_log.csv"

int TOTAL_SYSTEM_MATCHES = 0;
char **FILE_LIST = NULL;
int FILE_COUNT = 0;
int LIST_CAPACITY = 0;
pthread_mutex_t log_lock;

int is_word_char(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
}

void to_lower_string(char *dest, const char *src) {
    for (int i = 0; src[i]; i++) {
        dest[i] = tolower(src[i]);
    }
    dest[strlen(src)] = '\0';
}


int match_found(char *line_buffer, char *search_line, const char *search_key, int key_len, int buf_index,
                int file_matches) {
    line_buffer[buf_index] = '\0';
    to_lower_string(search_line, line_buffer);

    char *match_ptr = strstr(search_line, search_key);
    while (match_ptr != NULL) {
        int valid_match = 1;

        if (match_ptr > search_line && is_word_char(*(match_ptr - 1))) valid_match = 0;
        if (is_word_char(*(match_ptr + key_len))) valid_match = 0;

        if (valid_match) {
            file_matches++;
            TOTAL_SYSTEM_MATCHES++;
        }
        match_ptr = strstr(match_ptr + 1, search_key);
    }
    return file_matches;
}

void search_in_file(const char *filename, const char *keyword) {
    if (access(filename, R_OK) == -1) return;

    int fd = open(filename, O_RDONLY);
    if (fd == -1) return;

    char *line_buffer = (char *) malloc(4096);
    char *search_line = (char *) malloc(4096);
    char *search_key = (char *) malloc(4096);

    to_lower_string(search_key, keyword);

    int key_len = strlen(search_key);
    int buf_index = 0;
    int line_num = 1;
    int file_matches = 0;
    char ch;

    while (read(fd, &ch, 1) > 0) {
        if (ch == '\n') {
            file_matches = match_found(line_buffer, search_line, search_key, key_len, buf_index, file_matches);
            buf_index = 0;
            line_num++;
        } else {
            if (buf_index < 4095) line_buffer[buf_index++] = ch;
        }
    }

    if (buf_index > 0) {
        file_matches = match_found(line_buffer, search_line, search_key, key_len, buf_index, file_matches);

    }

    if (file_matches > 0) {
        printf("   >> File: %s | Matches: %d\n", filename, file_matches);
    }

    free(line_buffer);
    free(search_line);
    free(search_key);
    close(fd);
}

void add_to_list(const char *path) {
    if (FILE_COUNT >= LIST_CAPACITY) {
        LIST_CAPACITY = (LIST_CAPACITY == 0) ? 10 : LIST_CAPACITY * 2;
        FILE_LIST = realloc(FILE_LIST, LIST_CAPACITY * sizeof(char *));
    }
    size_t len = strlen(path);

    FILE_LIST[FILE_COUNT] = malloc(len + 1);

    strcpy(FILE_LIST[FILE_COUNT], path);
    FILE_COUNT++;
}

void collect_files(const char *dir_name) {
    DIR *dir = opendir(dir_name);
    if (dir == NULL) return;

    struct dirent *entry;
    struct stat info;
    char path_buffer[4096];

    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) continue;

        // Build Full Path: dir_name + "/" + entry->d_name
        snprintf(path_buffer, 4096, "%s/%s", dir_name, entry->d_name);

        if (stat(path_buffer, &info) == -1) continue;

        if (S_ISDIR(info.st_mode)) {
            // Recurse using the full path
            collect_files(path_buffer);
        } else if (S_ISREG(info.st_mode)) {
            // FOUND A FILE! Just add it to the list.
            add_to_list(path_buffer);
        }
    }
    closedir(dir);
}
void free_file_list() {
    for(int i=0; i<FILE_COUNT; i++) {
        free(FILE_LIST[i]);
    }
    free(FILE_LIST);
    FILE_LIST = NULL;
    FILE_COUNT = 0;
    LIST_CAPACITY = 0;
}

int match_found_threads(char *line_buffer, char *search_line, const char *search_key, int key_len, int buf_index,
                int file_matches) {
    line_buffer[buf_index] = '\0';
    to_lower_string(search_line, line_buffer);

    char *match_ptr = strstr(search_line, search_key);
    while (match_ptr != NULL) {
        int valid_match = 1;

        if (match_ptr > search_line && is_word_char(*(match_ptr - 1))) valid_match = 0;
        if (is_word_char(*(match_ptr + key_len))) valid_match = 0;

        if (valid_match) {
            file_matches++;
        }
        match_ptr = strstr(match_ptr + 1, search_key);
    }
    return file_matches;
}

int search_in_file_threads(const char *filename, const char *keyword) {
    if (access(filename, R_OK) == -1) return 0;

    int fd = open(filename, O_RDONLY);
    if (fd == -1) return 0;

    char *line_buffer = (char *) malloc(4096);
    char *search_line = (char *) malloc(4096);
    char *search_key = (char *) malloc(4096);

    to_lower_string(search_key, keyword);

    int key_len = strlen(search_key);
    int buf_index = 0;
    int line_num = 1;
    int file_matches = 0;
    char ch;

    while (read(fd, &ch, 1) > 0) {
        if (ch == '\n') {
            file_matches = match_found_threads(line_buffer, search_line, search_key, key_len, buf_index, file_matches);
            buf_index = 0;
            line_num++;
        } else {
            if (buf_index < 4095) line_buffer[buf_index++] = ch;
        }
    }

    if (buf_index > 0) {
        file_matches = match_found_threads(line_buffer, search_line, search_key, key_len, buf_index, file_matches);
    }

    free(line_buffer);
    free(search_line);
    free(search_key);
    close(fd);

    return file_matches;
}

void write_log_csv(const char *service, const char *operation, const char *details) {
    // Open file
    int fd = open(LOG_FILE, O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (fd >= 0) {


        // This makes the other process wait if it tries to log at the same time
        flock(fd, LOCK_EX);

        char entry[1024];
        time_t now = time(NULL);
        char *t = ctime(&now);
        t[strlen(t)-1] = '\0';

        sprintf(entry, "%s,%s,%s,%s\n", t, service, operation, details);
        write(fd, entry, strlen(entry));

        // UNLOCK AND CLOSE
        flock(fd, LOCK_UN);
        close(fd);
    }
}
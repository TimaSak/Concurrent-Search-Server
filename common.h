#ifndef COMMON_H
#define COMMON_H
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <sys/file.h> // Required for flock

extern int TOTAL_SYSTEM_MATCHES;
extern char **FILE_LIST;
extern int FILE_COUNT;

extern pthread_mutex_t log_lock;

int is_word_char(char c);
void to_lower_string(char *dest, const char *src);
int match_found(char *line_buffer, char *search_line, const char *search_key, int key_len, int buf_index, int file_matches);
void search_in_file(const char *filename, const char *keyword);
void add_to_list(const char *path);
void collect_files(const char *dir_name);
void free_file_list();
int match_found_threads(char *line_buffer, char *search_line, const char *search_key, int key_len, int buf_index, int file_matches);
int search_in_file_threads(const char *filename, const char *keyword);
int search_in_file_flock(const char *filename, const char *keyword);
void write_log_csv(const char *service, const char *operation, const char *details);


#endif

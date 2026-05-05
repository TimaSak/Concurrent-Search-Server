#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <pthread.h>
#include <sys/file.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <signal.h>
#include "common.h"

#define SEARCH_PORT 8080
#define FTP_PORT 8081
#define FTP_ROOT "../HTU"


typedef struct {
    char *target_filename;
    char *search_keyword;
    int *session_total_matches_ptr;
    pthread_mutex_t *session_mutex_ptr;
} SearchWorkerArgs;

typedef struct {
    struct sockaddr_in sender_address;
    char data_payload[4096];
    int server_socket_fd;
} UdpRequestPacket;


void *execute_single_file_search(void *arg) {
    SearchWorkerArgs *task_details = (SearchWorkerArgs *)arg;
    int matches_found_in_file = search_in_file_threads(task_details->target_filename, task_details->search_keyword);

    if (matches_found_in_file > 0) {
        pthread_mutex_lock(task_details->session_mutex_ptr);
        *(task_details->session_total_matches_ptr) += matches_found_in_file;
        pthread_mutex_unlock(task_details->session_mutex_ptr);
    }
    free(task_details);
    return NULL;
}

void *manage_tcp_client_session(void *arg) {
    int client_socket_fd = *(int*)arg;
    free(arg);
    pthread_detach(pthread_self());

    char incoming_data_buffer[256];
    bzero(incoming_data_buffer, 256);

    if (read(client_socket_fd, incoming_data_buffer, 255) > 0) {

        incoming_data_buffer[strcspn(incoming_data_buffer, "\n")] = 0;


        if (strncmp(incoming_data_buffer, "EXIT", 4) == 0) {
            printf(">> System: Exit Command Received. Killing Server...\n");
            write_log_csv("SYSTEM", "SHUTDOWN", "Client Requested Exit");
            kill(0, SIGKILL);
            return NULL;
        }

        write_log_csv("SEARCH", "REQ", incoming_data_buffer);

        int total_files_available = FILE_COUNT;

        int current_session_matches = 0;
        pthread_mutex_t current_session_lock;
        pthread_mutex_init(&current_session_lock, NULL);

        pthread_t *file_scanner_threads = malloc(sizeof(pthread_t) * total_files_available);

        for(int i = 0; i < total_files_available; i++) {
            SearchWorkerArgs *task = malloc(sizeof(SearchWorkerArgs));
            task->target_filename = FILE_LIST[i];
            task->search_keyword = incoming_data_buffer;
            task->session_total_matches_ptr = &current_session_matches;
            task->session_mutex_ptr = &current_session_lock;

            pthread_create(&file_scanner_threads[i], NULL, execute_single_file_search, (void*)task);
        }

        for(int i = 0; i < total_files_available; i++) {
            pthread_join(file_scanner_threads[i], NULL);
        }

        free(file_scanner_threads);
        pthread_mutex_destroy(&current_session_lock);

        char response_message[100];
        sprintf(response_message, "Search Finished. Total Matches: %d", current_session_matches);
        write(client_socket_fd, response_message, strlen(response_message));

        char log_entry[50];
        sprintf(log_entry, "Matches: %d", current_session_matches);
        write_log_csv("SEARCH", "RES", log_entry);
    }

    close(client_socket_fd);
    return NULL;
}

void *process_ftp_transaction(void *arg) {
    UdpRequestPacket *request_packet = (UdpRequestPacket*)arg;
    pthread_detach(pthread_self());


    if (strncmp(request_packet->data_payload, "UPLOAD", 6) == 0) {
        char target_filename[100], file_content[3000];
        sscanf(request_packet->data_payload, "UPLOAD %s %[^\n]", target_filename, file_content);
        write_log_csv("FTP", "UPLOAD_REQ", target_filename);

        char full_file_path[256];
        sprintf(full_file_path, "%s/%s", FTP_ROOT, target_filename);

        int file_descriptor = open(full_file_path, O_WRONLY | O_CREAT | O_EXCL, 0644);

        if (file_descriptor >= 0) {
            write(file_descriptor, file_content, strlen(file_content));
            close(file_descriptor);
            write_log_csv("FTP", "UPLOAD_SUCCESS", target_filename);
        } else {
            write_log_csv("FTP", "UPLOAD_FAIL", target_filename);
        }
    }


        else if (strncmp(request_packet->data_payload, "DOWNLOAD", 8) == 0) {
            char target_filename[100];
            sscanf(request_packet->data_payload, "DOWNLOAD %s", target_filename);
            write_log_csv("FTP", "DOWNLOAD_REQ", target_filename);

            char full_file_path[256];
            sprintf(full_file_path, "%s/%s", FTP_ROOT, target_filename);

            int file_descriptor = open(full_file_path, O_RDONLY);
            if (file_descriptor >= 0) {
                char file_content_buffer[3000];
                // Read the file from disk
                int bytes_read = read(file_descriptor, file_content_buffer, sizeof(file_content_buffer));

                if (bytes_read > 0) {
                    sendto(request_packet->server_socket_fd,
                           file_content_buffer,
                           bytes_read,
                           0,
                           (struct sockaddr*)&request_packet->sender_address,
                           sizeof(request_packet->sender_address));

                    write_log_csv("FTP", "DOWNLOAD_SUCCESS", target_filename);
                }
                close(file_descriptor);
            } else {
                write_log_csv("FTP", "DOWNLOAD_FAIL", target_filename);
            }
        }


    free(request_packet);
    return NULL;
}


void launch_tcp_search_service() {
    int new_client_socket, client_addr_len;
    struct sockaddr_in server_config_addr, incoming_client_addr;

    collect_files(FTP_ROOT);

    int master_tcp_socket = socket(AF_INET, SOCK_STREAM, 0);
    server_config_addr.sin_family = AF_INET;
    server_config_addr.sin_port = htons(SEARCH_PORT);
    server_config_addr.sin_addr.s_addr = INADDR_ANY;

    bind(master_tcp_socket, (struct sockaddr *) &server_config_addr, sizeof(server_config_addr));
    listen(master_tcp_socket, 5);

    printf(">> SEARCH SERVICE (TCP) on Port %d\n", SEARCH_PORT);

    while (1) {
        client_addr_len = sizeof(incoming_client_addr);
        new_client_socket = accept(master_tcp_socket, (struct sockaddr *) &incoming_client_addr, &client_addr_len);

        if (new_client_socket >= 0) {
            pthread_t client_thread_id;
            int *socket_ptr_arg = malloc(sizeof(int));
            *socket_ptr_arg = new_client_socket;
            pthread_create(&client_thread_id, NULL, manage_tcp_client_session, socket_ptr_arg);
        }
    }
}

void launch_udp_ftp_service() {
    struct sockaddr_in sender_client_addr, server_config_addr;
    socklen_t addr_len = sizeof(sender_client_addr);
    char packet_buffer[4096];

    int master_udp_socket = socket(AF_INET, SOCK_DGRAM, 0);

    server_config_addr.sin_family = AF_INET;
    server_config_addr.sin_port = htons(FTP_PORT);
    server_config_addr.sin_addr.s_addr = INADDR_ANY;

    bind(master_udp_socket, (struct sockaddr *)&server_config_addr, sizeof(server_config_addr));

    printf(">> FTP SERVICE (UDP) on Port %d\n", FTP_PORT);

    while(1) {

        int bytes_received = recvfrom(master_udp_socket, packet_buffer, 4096, 0, (struct sockaddr *)&sender_client_addr, &addr_len);

        if (bytes_received > 0) {
            packet_buffer[bytes_received] = 0;
            pthread_t transaction_thread_id;
            UdpRequestPacket *request_data = calloc(1, sizeof(UdpRequestPacket));
            request_data->sender_address = sender_client_addr;
            request_data->server_socket_fd = master_udp_socket;
            sprintf(request_data->data_payload, "%s", packet_buffer);
            pthread_create(&transaction_thread_id, NULL, process_ftp_transaction, request_data);
        }
    }
}


int main() {
    printf("SERVER LAUNCHER STARTING\n");

    if (fork() == 0) {
        launch_tcp_search_service();
        exit(0);
    }
    if (fork() == 0) {
        launch_udp_ftp_service();
        exit(0);
    }
    wait(NULL);
    wait(NULL);
    return 0;
}
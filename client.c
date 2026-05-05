#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>


#define SERVER_IP "127.0.0.1"
#define SEARCH_PORT 8080
#define FTP_PORT 8081

int get_connected_udp_sock() {
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in serv_addr = {AF_INET, htons(FTP_PORT)};
    inet_pton(AF_INET, SERVER_IP, &serv_addr.sin_addr);
    if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) return -1;
    return sock;
}

void do_search() {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in serv_addr = {AF_INET, htons(SEARCH_PORT)};
    inet_pton(AF_INET, SERVER_IP, &serv_addr.sin_addr);
    if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) return;

    char key[100], buf[1024];
    printf("Enter Search Keyword: ");
    scanf("%s", key);
    write(sock, key, strlen(key));

    bzero(buf,sizeof(buf));
    if (read(sock, buf, sizeof(buf) - 1) > 0) printf(">> Server Reply: %s\n", buf);
    close(sock);
}

void do_ftp_upload() {
    int sock = get_connected_udp_sock();
    if (sock < 0) return;
    char fname[50], content[100], packet[1024];
    printf("Enter Filename: "); scanf("%s", fname);
    printf("Enter Content: "); scanf("%s", content);
    sprintf(packet, "UPLOAD %s %s", fname, content);
    write(sock, packet, strlen(packet));
    printf(">> Upload Request Sent.\n");
    close(sock);
}

void do_ftp_download() {
    int sock = get_connected_udp_sock();
    if (sock < 0) return;
    char fname[50], packet[1024], buf[3000];
    printf("Enter Filename: "); scanf("%s", fname);
    sprintf(packet, "DOWNLOAD %s", fname);
    write(sock, packet, strlen(packet));

    bzero(buf,sizeof(buf));
    if (read(sock, buf, sizeof(buf)-1) > 0) {
        FILE *f = fopen(fname, "w");
        if (f) { fprintf(f, "%s", buf); fclose(f); printf(">> Download Success!\n"); }
    } else printf(">> Download Failed.\n");
    close(sock);
}

void send_exit_command() {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in serv_addr = {AF_INET, htons(SEARCH_PORT)};
    inet_pton(AF_INET, SERVER_IP, &serv_addr.sin_addr);
    if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) >= 0) {
        write(sock, "EXIT", 4);
        close(sock);
    }
}

int main() {
    int choice;
    while(1) {
        printf("\n1.Search 2.Upload 3.Download 4.Exit: ");
        scanf("%d", &choice);
        if (choice == 1) do_search();
        else if (choice == 2) do_ftp_upload();
        else if (choice == 3) do_ftp_download();
        else { send_exit_command(); break; }
    }
    return 0;
}
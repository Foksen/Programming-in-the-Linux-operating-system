#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define MAX_LINE 4096

void error(const char *message)
{
    perror(message);
    exit(EXIT_FAILURE);
}

int writefile(int sockfd, FILE *fp)
{
    char buff[MAX_LINE];

    for (;;) {
        ssize_t n = recv(sockfd, buff, sizeof(buff), 0);

        if (n < 0 && errno == EINTR)
            continue;
        if (n < 0)
            return -1;
        if (n == 0)
            return 0;
        if (fwrite(buff, sizeof(char), (size_t)n, fp) != (size_t)n)
            return -1;
    }
}

static int receive_filename(int sockfd, char *buffer, size_t capacity)
{
    size_t length = 0;

    while (length < capacity) {
        ssize_t n = recv(sockfd, buffer + length, 1, 0);

        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0)
            return -1;
        if (buffer[length] == '\0')
            return length > 0 ? 0 : -1;
        length++;
    }
    return -1;
}

static void receive_client_file(int newsockfd)
{
    char buffer[256];

    if (receive_filename(newsockfd, buffer, sizeof(buffer)) < 0)
        return;
    FILE *fp = fopen(buffer, "wb");
    char status = fp == NULL ? 'F' : 'S';

    if (send(newsockfd, &status, 1, MSG_NOSIGNAL) != 1) {
        if (fp != NULL)
            fclose(fp);
        return;
    }
    if (fp == NULL)
        return;

    int result = writefile(newsockfd, fp);
    if (fclose(fp) != 0)
        result = -1;
    if (result < 0) {
        perror("Receive file error");
        remove(buffer);
        return;
    }
    printf("File received: %s\n", buffer);
    fflush(stdout);
}

static int create_server_socket(int portno)
{
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    int reuse = 1;
    struct sockaddr_in serv_addr;

    if (sockfd < 0)
        error("Error opening socket");
    if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0)
        error("Socket option error");
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(portno);
    serv_addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0)
        error("Binding fail");
    if (listen(sockfd, 5) < 0)
        error("Listen error");
    return sockfd;
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s PORT\n", argv[0]);
        return EXIT_FAILURE;
    }
    int portno = atoi(argv[1]);
    if (portno < 1 || portno > 65535) {
        fprintf(stderr, "Invalid port\n");
        return EXIT_FAILURE;
    }
    int sockfd = create_server_socket(portno);
    printf("Listening on 127.0.0.1:%d\n", portno);
    fflush(stdout);

    for (;;) {
        struct sockaddr_in cli_addr;
        socklen_t clilen = sizeof(cli_addr);
        int newsockfd = accept(sockfd, (struct sockaddr *)&cli_addr, &clilen);

        if (newsockfd < 0) {
            if (errno == EINTR)
                continue;
            error("Accept error");
        }
        receive_client_file(newsockfd);
        close(newsockfd);
    }
}

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>

#define MAX_LINE 4096

void error(const char *msg)
{
    perror(msg);
    exit(EXIT_FAILURE);
}

static void send_buffer(int sockfd, const char *buffer, size_t count)
{
    while (count > 0) {
        ssize_t n = send(sockfd, buffer, count, MSG_NOSIGNAL);

        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0)
            error("Send error");
        buffer += n;
        count -= (size_t)n;
    }
}

void sendfiles(FILE *fp, int sockfd)
{
    char line[MAX_LINE];
    size_t n;

    while ((n = fread(line, sizeof(char), sizeof(line), fp)) > 0)
        send_buffer(sockfd, line, n);
    if (ferror(fp))
        error("Read error");
}

static int connect_server(const char *host, int portno)
{
    struct sockaddr_in serv_addr;
    struct hostent *server = gethostbyname(host);
    int sockfd;

    if (server == NULL) {
        fprintf(stderr, "Unknown host: %s\n", host);
        exit(EXIT_FAILURE);
    }
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0)
        error("Error opening socket");
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    memcpy(&serv_addr.sin_addr.s_addr, server->h_addr, server->h_length);
    serv_addr.sin_port = htons(portno);
    if (connect(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0)
        error("Connecting error");
    return sockfd;
}

int main(int argc, char *argv[])
{
    if (argc != 5) {
        fprintf(stderr, "Usage: %s IP PORT SOURCE_FILE DEST_FILE\n", argv[0]);
        return EXIT_FAILURE;
    }
    int portno = atoi(argv[2]);
    size_t name_length = strlen(argv[4]);
    if (portno < 1 || portno > 65535 || name_length == 0 || name_length >= 256) {
        fprintf(stderr, "Invalid port or destination filename\n");
        return EXIT_FAILURE;
    }
    FILE *fp = fopen(argv[3], "rb");
    if (fp == NULL)
        error("Can't open source file");

    int sockfd = connect_server(argv[1], portno);
    char sorf;
    ssize_t n;

    send_buffer(sockfd, argv[4], name_length + 1);
    do {
        n = recv(sockfd, &sorf, 1, 0);
    } while (n < 0 && errno == EINTR);
    if (n != 1 || sorf != 'S') {
        fprintf(stderr, "Server could not open destination file\n");
        fclose(fp);
        close(sockfd);
        return EXIT_FAILURE;
    }
    printf("Server: %c\n", sorf);
    sendfiles(fp, sockfd);
    fclose(fp);
    if (shutdown(sockfd, SHUT_WR) < 0)
        error("Shutdown error");
    close(sockfd);
    printf("File sent: %s -> %s\n", argv[3], argv[4]);
    return EXIT_SUCCESS;
}

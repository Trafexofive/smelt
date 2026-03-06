#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

int main(int argc, char** argv) {
    int port = 19090;
    int server_fd;
    int client_fd;
    int yes = 1;
    struct sockaddr_in addr;
    char buf[2048];
    int n;

    if (argc > 1) {
        port = atoi(argv[1]);
        if (port <= 0) {
            fprintf(stderr, "invalid port: %s\n", argv[1]);
            return 1;
        }
    }

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket");
        return 1;
    }

    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons((unsigned short)port);

    if (bind(server_fd, (struct sockaddr*)&addr, sizeof(addr)) != 0) {
        perror("bind");
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, 8) != 0) {
        perror("listen");
        close(server_fd);
        return 1;
    }

    client_fd = accept(server_fd, 0, 0);
    if (client_fd < 0) {
        perror("accept");
        close(server_fd);
        return 1;
    }

    n = (int)read(client_fd, buf, sizeof(buf));
    if (n < 0) {
        perror("read");
        close(client_fd);
        close(server_fd);
        return 1;
    }

    if (n > 0) {
        if (write(client_fd, buf, (size_t)n) != n) {
            perror("write");
            close(client_fd);
            close(server_fd);
            return 1;
        }
    }

    close(client_fd);
    close(server_fd);
    return 0;
}

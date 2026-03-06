#include "smelt_net.h"

#include <stdio.h>
#include <stdlib.h>

int main(int argc, char** argv) {
    int port = 19090;
    if (argc > 1) {
        port = atoi(argv[1]);
    }
    if (port <= 0) {
        fprintf(stderr, "invalid port\n");
        return 1;
    }
    return smelt_net_tcp_echo_server_once(port);
}

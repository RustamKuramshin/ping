#include <iostream>
#include <cstdio>               // perror
#include <sys/socket.h>
#include <netinet/ip_icmp.h>
#include <unistd.h>

int main() {
    int sock = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);

    if (sock < 0) {
        perror("socket");
        return 1;
    }

    std::cout << "Raw socket created!\n";
    close(sock);
    return 0;
}
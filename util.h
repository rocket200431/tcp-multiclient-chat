#ifndef UTIL_H
#define UTIL_H

#include <stdio.h>
#include <stdlib.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <string.h>
#include <unistd.h>

// Create TCP IPv4 socket
static inline int createTCPIPv4Socket() {
    int sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    return sock;
}

// Create IPv4 address 
static inline struct sockaddr_in* createIPv4Address(const char *ip, int port) {

    struct sockaddr_in *address = malloc(sizeof(struct sockaddr_in));

    if (!address) {
        perror("malloc failed");
        exit(EXIT_FAILURE);
    }

    address->sin_family = AF_INET;
    address->sin_port = htons(port);

    if (ip == NULL || strlen(ip) == 0) {
        address->sin_addr.s_addr = INADDR_ANY; // server case
    } else {
        if (inet_pton(AF_INET, ip, &address->sin_addr) <= 0) {
            perror("Invalid IP address");
            exit(EXIT_FAILURE);
        }
    }

    return address;
}

#endif
#include <stdbool.h>
#include <unistd.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "util.h"

#define MAX_CLIENTS 10   // maximum number of clients supported

// Structure to store client information
struct AcceptedSocket {
    int acceptedSocketFD;           // socket file descriptor of client
    struct sockaddr_in address;     // client address
    int error;
    bool acceptedSuccessfully;

    char name[50];                  // client name
    bool nameSet;                   // whether name is received or not
};

// Array to store connected clients
struct AcceptedSocket acceptedSockets[MAX_CLIENTS];
int acceptedSocketsCount = 0;

// Mutex for thread-safe operations
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

// Find index of client using socket FD
int findClientIndex(int socketFD) {
    for (int i = 0; i < acceptedSocketsCount; i++) {
        if (acceptedSockets[i].acceptedSocketFD == socketFD)
            return i;
    }
    return -1;
}

// Broadcast message to all clients except sender
void broadcastMessage(char *buffer, int senderFD) {
    pthread_mutex_lock(&lock);

    for (int i = 0; i < acceptedSocketsCount; i++) {
        if (acceptedSockets[i].acceptedSocketFD != senderFD) {
            send(acceptedSockets[i].acceptedSocketFD, buffer, strlen(buffer), 0);
        }
    }

    pthread_mutex_unlock(&lock);
}

// Remove client from list when disconnected
void removeClient(int socketFD) {
    pthread_mutex_lock(&lock);

    for (int i = 0; i < acceptedSocketsCount; i++) {
        if (acceptedSockets[i].acceptedSocketFD == socketFD) {
            acceptedSockets[i] = acceptedSockets[acceptedSocketsCount - 1];
            acceptedSocketsCount--;
            break;
        }
    }

    pthread_mutex_unlock(&lock);
}

// Thread function: handles communication with one client
void* receiveAndPrintIncomingData(void* arg) {

    int socketFD = *(int*)arg;
    free(arg);

    char buffer[1024];

    while (1) {
        ssize_t amountReceived = recv(socketFD, buffer, 1023, 0);

        // If client disconnects
        if (amountReceived <= 0) {
            int idx = findClientIndex(socketFD);

            // If name was set → notify others
            if (idx != -1 && acceptedSockets[idx].nameSet) {
                char msg[100];
                sprintf(msg, "[%s left | id=%d]",
                        acceptedSockets[idx].name,
                        socketFD);

                printf("%s\n", msg);
                broadcastMessage(msg, socketFD);
            }

            removeClient(socketFD);
            break;
        }

        buffer[amountReceived] = '\0';

        int idx = findClientIndex(socketFD);

        // FIRST MESSAGE = client name
        if (idx != -1 && !acceptedSockets[idx].nameSet) {

            buffer[strcspn(buffer, "\n")] = '\0';

            strcpy(acceptedSockets[idx].name, buffer);
            acceptedSockets[idx].nameSet = true;

            char msg[100];
            sprintf(msg, "[%s joined | id=%d]",
                    acceptedSockets[idx].name,
                    socketFD);

            printf("%s\n", msg);

// 1. Send existing users to THIS new client
pthread_mutex_lock(&lock);

for (int i = 0; i < acceptedSocketsCount; i++) {
    if (acceptedSockets[i].acceptedSocketFD != socketFD &&
        acceptedSockets[i].nameSet) {

        char oldUserMsg[100];
        sprintf(oldUserMsg, "[%s joined | id=%d]",
                acceptedSockets[i].name,
                acceptedSockets[i].acceptedSocketFD);

        send(socketFD, oldUserMsg, strlen(oldUserMsg), 0);
    }
}

pthread_mutex_unlock(&lock);

// 2. Now notify everyone (including new client)
pthread_mutex_lock(&lock);

for (int i = 0; i < acceptedSocketsCount; i++) {
    send(acceptedSockets[i].acceptedSocketFD,
         msg,
         strlen(msg),
         0);
}

pthread_mutex_unlock(&lock);
            continue; // skip further processing
        }

        // Print received message on server
        printf("%s\n", buffer);

        // PRIVATE MESSAGE (@id msg)
        if (buffer[0] == '@') {

            int targetFD;
            char msg[900] = "";

            sscanf(buffer, "@%d %[^\n]", &targetFD, msg);

            char finalMsg[1024];
            sprintf(finalMsg, "(private) %s: %s",
                    acceptedSockets[idx].name,
                    msg);

            pthread_mutex_lock(&lock);

            for (int i = 0; i < acceptedSocketsCount; i++) {
                if (acceptedSockets[i].acceptedSocketFD == targetFD) {
                    send(acceptedSockets[i].acceptedSocketFD,
                         finalMsg,
                         strlen(finalMsg),
                         0);
                    break;
                }
            }

            pthread_mutex_unlock(&lock);

        } else {
            // Normal broadcast message
            broadcastMessage(buffer, socketFD);
        }
    }

    close(socketFD);
    return NULL;
}

// Create a thread for each client
void receiveAndPrintIncomingDataOnSeparateThread(struct AcceptedSocket *pSocket) {
    pthread_t id;

    int* pclient = malloc(sizeof(int));
    *pclient = pSocket->acceptedSocketFD;

    pthread_create(&id, NULL, receiveAndPrintIncomingData, pclient);
    pthread_detach(id);
}

// Accept incoming client connection
struct AcceptedSocket* acceptIncomingConnection(int serverSocketFD) {

    struct sockaddr_in clientAddress;
    socklen_t clientAddressSize = sizeof(struct sockaddr_in);

    int clientSocketFD = accept(serverSocketFD,
                                (struct sockaddr*)&clientAddress,
                                &clientAddressSize);

    struct AcceptedSocket* acceptedSocket = malloc(sizeof(struct AcceptedSocket));

    acceptedSocket->address = clientAddress;
    acceptedSocket->acceptedSocketFD = clientSocketFD;
    acceptedSocket->acceptedSuccessfully = clientSocketFD > 0;
    acceptedSocket->nameSet = false;

    if (!acceptedSocket->acceptedSuccessfully)
        acceptedSocket->error = clientSocketFD;

    return acceptedSocket;
}

// Continuously accept clients
void startAcceptingIncomingConnections(int serverSocketFD) {

    while (1) {
        struct AcceptedSocket* clientSocket = acceptIncomingConnection(serverSocketFD);

        if (!clientSocket->acceptedSuccessfully) {
            free(clientSocket);
            continue;
        }

        pthread_mutex_lock(&lock);

        if (acceptedSocketsCount < MAX_CLIENTS) {
            acceptedSockets[acceptedSocketsCount++] = *clientSocket;
        } else {
            printf("Max clients reached\n");
            close(clientSocket->acceptedSocketFD);
            free(clientSocket);
            pthread_mutex_unlock(&lock);
            continue;
        }

        pthread_mutex_unlock(&lock);

        receiveAndPrintIncomingDataOnSeparateThread(clientSocket);
    }
}

// Main function
int main(int argc, char *argv[]) {

    if (argc != 2) {
        printf("Usage: %s <port>\n", argv[0]);
        return 1;
    }

    int port = atoi(argv[1]);

    int serverSocketFD = createTCPIPv4Socket();

    int opt = 1;
    setsockopt(serverSocketFD, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in *serverAddress = createIPv4Address(NULL, port);

    if (bind(serverSocketFD,
             (struct sockaddr*)serverAddress,
             sizeof(*serverAddress)) != 0) {
        perror("Bind failed");
        exit(1);
    }

    printf("Server started on port %d\n", port);

    if (listen(serverSocketFD, 10) != 0) {
        perror("Listen failed");
        exit(1);
    }

    startAcceptingIncomingConnections(serverSocketFD);

    shutdown(serverSocketFD, SHUT_RDWR);
    close(serverSocketFD);

    return 0;
}
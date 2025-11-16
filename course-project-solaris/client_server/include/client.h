#ifndef CLIENT_H
#define CLIENT_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <time.h>

#define MAX_COMMAND_LENGTH 1024
#define MAX_FILENAME_LENGTH 256
#define MAX_USERNAME_LENGTH 64
#define MAX_RESPONSE_SIZE 4096
#define NAME_SERVER_IP "127.0.0.1"
#define NAME_SERVER_PORT 8080

typedef struct {
    char username[MAX_USERNAME_LENGTH];
    char client_ip[16];
    int client_port;
    int nm_socket;
    int connected;
} client_t;

// Function declarations
int client_init(client_t* client);
int client_connect_to_nm(client_t* client);
void client_disconnect(client_t* client);
int client_run(client_t* client);
void client_print_help(void);

#endif
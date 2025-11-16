#ifndef NETWORK_CLIENT_H
#define NETWORK_CLIENT_H

#include "client.h"

// Request/Response structures (should match storage server)
typedef enum {
    OP_VIEW,
    OP_READ,
    OP_CREATE,
    OP_WRITE_BEGIN,
    OP_WRITE_DATA,
    OP_WRITE_END,
    OP_UNDO,
    OP_INFO,
    OP_DELETE,
    OP_STREAM,
    OP_LIST_USERS,
    OP_ADD_ACCESS,
    OP_REMOVE_ACCESS,
    OP_EXEC,
    OP_REGISTER_CLIENT
} operation_type_t;

typedef struct {
    operation_type_t operation;
    char username[MAX_USERNAME_LENGTH];
    char filename[MAX_FILENAME_LENGTH];
    char data[MAX_RESPONSE_SIZE];
    int flags;
    int sentence_num;
    int word_index;
    char access_user[MAX_USERNAME_LENGTH];
    char access_type;
} request_t;

typedef struct {
    int status;
    char message[MAX_RESPONSE_SIZE];
    char data[MAX_RESPONSE_SIZE];
    char storage_server_ip[16];
    int storage_server_port;
} response_t;

// Network functions
int send_request_to_nm(client_t* client, request_t* request, response_t* response);
int connect_to_storage_server(const char* ip, int port);
int send_request_to_ss(int ss_socket, request_t* request, response_t* response);

#endif
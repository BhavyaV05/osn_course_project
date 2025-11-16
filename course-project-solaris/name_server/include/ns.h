#ifndef NS_H
#define NS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_FILENAME_LENGTH 256
#define MAX_USERNAME_LENGTH 64
#define MAX_RESPONSE_SIZE 4096

// Operations (keep in sync with client definitions)
#define OP_VIEW 0
#define OP_READ 1
#define OP_CREATE 2
#define OP_WRITE_BEGIN 3
#define OP_WRITE_DATA 4
#define OP_WRITE_END 5
#define OP_UNDO 6
#define OP_INFO 7
#define OP_DELETE 8
#define OP_STREAM 9
#define OP_LIST_USERS 10
#define OP_ADD_ACCESS 11
#define OP_REMOVE_ACCESS 12
#define OP_EXEC 13
#define OP_REGISTER_CLIENT 14

typedef struct {
    int operation;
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
    char storage_server_ip[32];
    int storage_server_port;
} response_t;

typedef struct {
    char ip[32];
    int client_port;
    time_t last_seen;
} storage_server_info_t;

typedef struct {
    char filename[MAX_FILENAME_LENGTH];
    int server_idx;
} file_map_entry_t;

#endif

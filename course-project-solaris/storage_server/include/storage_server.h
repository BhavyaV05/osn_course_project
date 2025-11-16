#ifndef STORAGE_SERVER_H
#define STORAGE_SERVER_H

#include "common.h"
#include "file_manager.h"
#include "locking.h"

typedef struct storage_server_t {
    char host[64];
    int nm_port;
    int client_port;
    char storage_path[MAX_CONTENT_LEN];
    file_manager_t* file_manager;
    sentence_lock_t* sentence_lock;
    int is_running;
} storage_server_t;

storage_server_t* storage_server_create(const char* host, int nm_port, int client_port, const char* storage_path);
void storage_server_destroy(storage_server_t* server);
int storage_server_start(storage_server_t* server);
void storage_server_stop(storage_server_t* server);
void storage_server_log(storage_server_t* server, const char* message);
int storage_server_register_with_nm(storage_server_t* server);

#endif
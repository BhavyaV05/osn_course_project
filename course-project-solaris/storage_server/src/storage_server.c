#include "../include/storage_server.h"
#include "../include/network.h"
#include <stdarg.h>

storage_server_t* storage_server_create(const char* host, int nm_port, int client_port, const char* storage_path) {
    storage_server_t* server = malloc(sizeof(storage_server_t));
    if (!server) return NULL;

    strncpy(server->host, host, sizeof(server->host) - 1);
    server->nm_port = nm_port;
    server->client_port = client_port;
    strncpy(server->storage_path, storage_path, MAX_CONTENT_LEN - 1);
    server->is_running = 0;

    server->file_manager = file_manager_create(storage_path);
    server->sentence_lock = sentence_lock_create();

    if (!server->file_manager || !server->sentence_lock) {
        storage_server_destroy(server);
        return NULL;
    }

    return server;
}

void storage_server_destroy(storage_server_t* server) {
    if (server) {
        if (server->file_manager) file_manager_destroy(server->file_manager);
        if (server->sentence_lock) sentence_lock_destroy(server->sentence_lock);
        free(server);
    }
}

void storage_server_log(storage_server_t* server, const char* message) {
    time_t now = time(NULL);
    char timestamp[64];
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", localtime(&now));

    printf("[%s] %s\n", timestamp, message);

    char log_path[MAX_CONTENT_LEN];
    snprintf(log_path, sizeof(log_path), "%s/storage_server.log", server->storage_path);

    FILE* log_file = fopen(log_path, "a");
    if (log_file) {
        fprintf(log_file, "[%s] %s\n", timestamp, message);
        fclose(log_file);
    }
}

int storage_server_register_with_nm(storage_server_t* server) {
    char file_list[2048];
    file_manager_list_files(server->file_manager, file_list, sizeof(file_list));
    
    char server_info[4096];
    snprintf(server_info, sizeof(server_info), "STORAGE_SERVER|%s|%d|%d|%s", 
             server->host, server->nm_port, server->client_port, file_list);

    int nm_socket = network_connect_to_nm(server->host, server->nm_port, server_info);
    if (nm_socket < 0) {
        storage_server_log(server, "Failed to connect to Name Server");
        return ERROR_NETWORK;
    }

    storage_server_log(server, "Successfully registered with Name Server");
    close(nm_socket);
    return SUCCESS;
}

int storage_server_start(storage_server_t* server) {
    server->is_running = 1;

    if (storage_server_register_with_nm(server) != SUCCESS) {
        storage_server_log(server, "Failed to connect to Name Server, retrying in 5 seconds...");
        sleep(5);
        return storage_server_start(server);
    }

    storage_server_log(server, "Starting client server...");
    network_start_client_server(server, server->client_port);

    return SUCCESS;
}

void storage_server_stop(storage_server_t* server) {
    server->is_running = 0;
    storage_server_log(server, "Storage Server stopped");
}
#include "../include/network.h"
#include "../include/storage_server.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

int network_send_response(int socket, response_t* response) {
    return send(socket, response, sizeof(response_t), 0);
}

int network_receive_request(int socket, request_t* request) {
    return recv(socket, request, sizeof(request_t), 0);
}

int network_connect_to_nm(const char* host, int port, const char* server_info) {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) return -1;

    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    inet_pton(AF_INET, host, &server_addr.sin_addr);

    if (connect(sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        close(sock);
        return -1;
    }

    send(sock, server_info, strlen(server_info), 0);

    return sock;
}

void handle_client_connection(int client_socket, storage_server_t* server) {
    request_t request;
    response_t response;
    memset(&response, 0, sizeof(response));

    int bytes_received = network_receive_request(client_socket, &request);
    if (bytes_received <= 0) {
        close(client_socket);
        return;
    }

    switch(request.operation) {
        case OP_CREATE:
            {
                int result = file_manager_create_file(server->file_manager, request.filename, request.username);
                response.status = result;
                if (result == SUCCESS) {
                    snprintf(response.message, sizeof(response.message), "File '%s' created successfully", request.filename);
                } else if (result == ERROR_FILE_EXISTS) {
                    snprintf(response.message, sizeof(response.message), "File '%s' already exists", request.filename);
                } else {
                    snprintf(response.message, sizeof(response.message), "Failed to create file");
                }
            }
            break;

        case OP_READ:
            {
                if (!file_manager_has_read_access(server->file_manager, request.filename, request.username)) {
                    response.status = ERROR_ACCESS_DENIED;
                    snprintf(response.message, sizeof(response.message), "Access denied");
                } else {
                    int result = file_manager_read_file(server->file_manager, request.filename, 
                                                       response.content, sizeof(response.content));
                    response.status = result;
                    if (result != SUCCESS) {
                        snprintf(response.message, sizeof(response.message), "Failed to read file");
                    }
                }
            }
            break;

        case OP_WRITE_BEGIN:
            {
                if (!file_manager_has_write_access(server->file_manager, request.filename, request.username)) {
                    response.status = ERROR_ACCESS_DENIED;
                    snprintf(response.message, sizeof(response.message), "Access denied");
                } else {
                    int result = file_manager_write_begin(server->file_manager, request.filename, request.sentence_index);
                    response.status = result;
                    if (result == SUCCESS) {
                        snprintf(response.message, sizeof(response.message), "Write lock acquired");
                    } else {
                        snprintf(response.message, sizeof(response.message), "Failed to acquire write lock");
                    }
                }
            }
            break;

        case OP_WRITE_EXECUTE:
            {
                if (!file_manager_has_write_access(server->file_manager, request.filename, request.username)) {
                    response.status = ERROR_ACCESS_DENIED;
                    snprintf(response.message, sizeof(response.message), "Access denied");
                } else {
                    int result = file_manager_write_execute(server->file_manager, request.filename, 
                                                           request.write_op.sentence_index, 
                                                           request.write_op.word_index, 
                                                           request.write_op.content);
                    response.status = result;
                    if (result != SUCCESS) {
                        snprintf(response.message, sizeof(response.message), "Write operation failed");
                    }
                }
            }
            break;

        case OP_WRITE_END:
            {
                int result = file_manager_write_end(server->file_manager, request.filename, request.sentence_index);
                response.status = result;
                if (result == SUCCESS) {
                    snprintf(response.message, sizeof(response.message), "Write completed");
                }
            }
            break;

        case OP_UNDO:
            {
                if (!file_manager_has_write_access(server->file_manager, request.filename, request.username)) {
                    response.status = ERROR_ACCESS_DENIED;
                    snprintf(response.message, sizeof(response.message), "Access denied");
                } else {
                    int result = file_manager_undo_change(server->file_manager, request.filename);
                    response.status = result;
                    if (result == SUCCESS) {
                        snprintf(response.message, sizeof(response.message), "Undo successful");
                    } else {
                        snprintf(response.message, sizeof(response.message), "No changes to undo");
                    }
                }
            }
            break;

        case OP_DELETE:
            {
                // Check if user is owner
                file_metadata_t meta;
                if (file_manager_get_info(server->file_manager, request.filename, &meta) == SUCCESS) {
                    if (strcmp(meta.owner, request.username) == 0) {
                        int result = file_manager_delete_file(server->file_manager, request.filename);
                        response.status = result;
                        if (result == SUCCESS) {
                            snprintf(response.message, sizeof(response.message), "File deleted successfully");
                        } else {
                            snprintf(response.message, sizeof(response.message), "Failed to delete file");
                        }
                    } else {
                        response.status = ERROR_ACCESS_DENIED;
                        snprintf(response.message, sizeof(response.message), "Only owner can delete files");
                    }
                } else {
                    response.status = ERROR_FILE_NOT_FOUND;
                    snprintf(response.message, sizeof(response.message), "File not found");
                }
            }
            break;

        case OP_INFO:
            {
                if (!file_manager_has_read_access(server->file_manager, request.filename, request.username)) {
                    response.status = ERROR_ACCESS_DENIED;
                    snprintf(response.message, sizeof(response.message), "Access denied");
                } else {
                    file_metadata_t meta;
                    int result = file_manager_get_info(server->file_manager, request.filename, &meta);
                    response.status = result;
                    if (result == SUCCESS) {
                        memcpy(&response.info, &meta, sizeof(file_metadata_t));
                    } else {
                        snprintf(response.message, sizeof(response.message), "File not found");
                    }
                }
            }
            break;

        case OP_STREAM:
            {
                if (!file_manager_has_read_access(server->file_manager, request.filename, request.username)) {
                    response.status = ERROR_ACCESS_DENIED;
                    snprintf(response.message, sizeof(response.message), "Access denied");
                    network_send_response(client_socket, &response);
                    close(client_socket);
                    return;
                }
                
                char content[MAX_CONTENT_LEN];
                int result = file_manager_read_file(server->file_manager, request.filename, content, sizeof(content));
                if (result != SUCCESS) {
                    response.status = result;
                    snprintf(response.message, sizeof(response.message), "Failed to read file");
                    network_send_response(client_socket, &response);
                    close(client_socket);
                    return;
                }
                
                response.status = SUCCESS;
                network_send_response(client_socket, &response);
                
                // Stream words with delay
                char* token = strtok(content, " \t\n");
                while (token != NULL) {
                    send(client_socket, token, strlen(token) + 1, 0);
                    usleep(100000); // 0.1 second delay
                    token = strtok(NULL, " \t\n");
                }
                
                // Send end marker
                const char* end_marker = "STREAM_END";
                send(client_socket, end_marker, strlen(end_marker) + 1, 0);
                close(client_socket);
                return;
            }

        case OP_ADD_ACCESS:
            {
                // Check if user is owner
                file_metadata_t meta;
                if (file_manager_get_info(server->file_manager, request.filename, &meta) == SUCCESS) {
                    if (strcmp(meta.owner, request.username) == 0) {
                        int read = (request.content[0] == 'R');
                        int write = (request.content[0] == 'W');
                        int result = file_manager_add_access(server->file_manager, request.filename, 
                                                            request.content + 2, read, write);
                        response.status = result;
                        if (result == SUCCESS) {
                            snprintf(response.message, sizeof(response.message), "Access granted");
                        } else {
                            snprintf(response.message, sizeof(response.message), "Failed to grant access");
                        }
                    } else {
                        response.status = ERROR_ACCESS_DENIED;
                        snprintf(response.message, sizeof(response.message), "Only owner can grant access");
                    }
                } else {
                    response.status = ERROR_FILE_NOT_FOUND;
                    snprintf(response.message, sizeof(response.message), "File not found");
                }
            }
            break;

        case OP_REMOVE_ACCESS:
            {
                // Check if user is owner
                file_metadata_t meta;
                if (file_manager_get_info(server->file_manager, request.filename, &meta) == SUCCESS) {
                    if (strcmp(meta.owner, request.username) == 0) {
                        int result = file_manager_remove_access(server->file_manager, request.filename, request.content);
                        response.status = result;
                        if (result == SUCCESS) {
                            snprintf(response.message, sizeof(response.message), "Access removed");
                        } else {
                            snprintf(response.message, sizeof(response.message), "Failed to remove access");
                        }
                    } else {
                        response.status = ERROR_ACCESS_DENIED;
                        snprintf(response.message, sizeof(response.message), "Only owner can remove access");
                    }
                } else {
                    response.status = ERROR_FILE_NOT_FOUND;
                    snprintf(response.message, sizeof(response.message), "File not found");
                }
            }
            break;

        default:
            response.status = ERROR_INVALID_OPERATION;
            snprintf(response.message, sizeof(response.message), "Unknown operation");
            break;
    }

    network_send_response(client_socket, &response);
    close(client_socket);
}

void network_start_client_server(storage_server_t* server, int port) {
    int server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket < 0) {
        perror("Socket creation failed");
        return;
    }

    int opt = 1;
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(port);

    if (bind(server_socket, (struct sockaddr*)&address, sizeof(address)) < 0) {
        perror("Bind failed");
        close(server_socket);
        return;
    }

    if (listen(server_socket, 5) < 0) {
        perror("Listen failed");
        close(server_socket);
        return;
    }

    printf("Storage server listening on port %d\n", port);

    while(1) {
        int client_socket = accept(server_socket, NULL, NULL);
        if (client_socket < 0) {
            perror("Accept failed");
            continue;
        }
        handle_client_connection(client_socket, server);
    }
    close(server_socket);
}
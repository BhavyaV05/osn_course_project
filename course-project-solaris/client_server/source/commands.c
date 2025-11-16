#include "../include/commands.h"
#include "../include/network_client.h"

command_type_t parse_command(const char* input, parsed_command_t* cmd) {
    char input_copy[MAX_COMMAND_LENGTH];
    strcpy(input_copy, input);
    
    memset(cmd, 0, sizeof(parsed_command_t));
    
    char* token = strtok(input_copy, " ");
    if (token == NULL) {
        return CMD_UNKNOWN;
    }
    
    // Convert to uppercase
    for (int i = 0; token[i]; i++) {
        token[i] = toupper(token[i]);
    }
    
    if (strcmp(token, "VIEW") == 0) {
        cmd->type = CMD_VIEW;
        token = strtok(NULL, " ");
        while (token != NULL && cmd->arg_count < 10) {
            if (strcmp(token, "-a") == 0) {
                cmd->flags |= FLAG_ALL;
            } else if (strcmp(token, "-l") == 0) {
                cmd->flags |= FLAG_LIST;
            } else if (strcmp(token, "-al") == 0 || strcmp(token, "-la") == 0) {
                cmd->flags |= (FLAG_ALL | FLAG_LIST);
            } else {
                strcpy(cmd->args[cmd->arg_count++], token);
            }
            token = strtok(NULL, " ");
        }
        return CMD_VIEW;
    } else if (strcmp(token, "READ") == 0) {
        cmd->type = CMD_READ;
    } else if (strcmp(token, "CREATE") == 0) {
        cmd->type = CMD_CREATE;
    } else if (strcmp(token, "WRITE") == 0) {
        cmd->type = CMD_WRITE;
    } else if (strcmp(token, "UNDO") == 0) {
        cmd->type = CMD_UNDO;
    } else if (strcmp(token, "INFO") == 0) {
        cmd->type = CMD_INFO;
    } else if (strcmp(token, "DELETE") == 0) {
        cmd->type = CMD_DELETE;
    } else if (strcmp(token, "STREAM") == 0) {
        cmd->type = CMD_STREAM;
    } else if (strcmp(token, "LIST") == 0) {
        cmd->type = CMD_LIST;
        return CMD_LIST;
    } else if (strcmp(token, "ADDACCESS") == 0) {
        cmd->type = CMD_ADDACCESS;
    } else if (strcmp(token, "REMACCESS") == 0) {
        cmd->type = CMD_REMACCESS;
    } else if (strcmp(token, "EXEC") == 0) {
        cmd->type = CMD_EXEC;
    } else if (strcmp(token, "HELP") == 0) {
        return CMD_HELP;
    } else if (strcmp(token, "EXIT") == 0) {
        return CMD_EXIT;
    } else {
        return CMD_UNKNOWN;
    }
    
    // Parse remaining arguments
    token = strtok(NULL, " ");
    while (token != NULL && cmd->arg_count < 10) {
        strcpy(cmd->args[cmd->arg_count++], token);
        token = strtok(NULL, " ");
    }
    
    return cmd->type;
}

int execute_command(client_t* client, parsed_command_t* cmd) {
    switch (cmd->type) {
        case CMD_VIEW:
            return cmd_view(client, cmd);
        case CMD_READ:
            return cmd_read(client, cmd);
        case CMD_CREATE:
            return cmd_create(client, cmd);
        case CMD_WRITE:
            return cmd_write(client, cmd);
        case CMD_UNDO:
            return cmd_undo(client, cmd);
        case CMD_INFO:
            return cmd_info(client, cmd);
        case CMD_DELETE:
            return cmd_delete(client, cmd);
        case CMD_STREAM:
            return cmd_stream(client, cmd);
        case CMD_LIST:
            return cmd_list(client, cmd);
        case CMD_ADDACCESS:
            return cmd_addaccess(client, cmd);
        case CMD_REMACCESS:
            return cmd_remaccess(client, cmd);
        case CMD_EXEC:
            return cmd_exec(client, cmd);
        default:
            return -1;
    }
}

int cmd_view(client_t* client, parsed_command_t* cmd) {
    request_t request;
    response_t response;
    
    memset(&request, 0, sizeof(request));
    request.operation = OP_VIEW;
    strcpy(request.username, client->username);
    request.flags = cmd->flags;
    
    if (send_request_to_nm(client, &request, &response) < 0) {
        printf("Failed to send request to Name Server\n");
        return -1;
    }
    
    if (response.status != 0) {
        printf("Error: %s\n", response.message);
        return -1;
    }
    
    printf("%s", response.data);
    return 0;
}

int cmd_read(client_t* client, parsed_command_t* cmd) {
    if (cmd->arg_count < 1) {
        printf("Usage: READ <filename>\n");
        return -1;
    }
    
    request_t request;
    response_t response;
    
    memset(&request, 0, sizeof(request));
    request.operation = OP_READ;
    strcpy(request.username, client->username);
    strcpy(request.filename, cmd->args[0]);
    
    if (send_request_to_nm(client, &request, &response) < 0) {
        printf("Failed to send request to Name Server\n");
        return -1;
    }
    
    if (response.status != 0) {
        printf("Error: %s\n", response.message);
        return -1;
    }
    
    // Connect to storage server
    int ss_socket = connect_to_storage_server(response.storage_server_ip, response.storage_server_port);
    if (ss_socket < 0) {
        printf("Failed to connect to storage server\n");
        return -1;
    }
    
    if (send_request_to_ss(ss_socket, &request, &response) < 0) {
        printf("Failed to read file from storage server\n");
        close(ss_socket);
        return -1;
    }
    
    if (response.status == 0) {
        printf("%s\n", response.data);
    } else {
        printf("Error: %s\n", response.message);
    }
    
    close(ss_socket);
    return 0;
}

int cmd_create(client_t* client, parsed_command_t* cmd) {
    if (cmd->arg_count < 1) {
        printf("Usage: CREATE <filename>\n");
        return -1;
    }
    
    request_t request;
    response_t response;
    
    memset(&request, 0, sizeof(request));
    request.operation = OP_CREATE;
    strcpy(request.username, client->username);
    strcpy(request.filename, cmd->args[0]);
    
    if (send_request_to_nm(client, &request, &response) < 0) {
        printf("Failed to send request to Name Server\n");
        return -1;
    }
    
    if (response.status == 0) {
        printf("File Created Successfully!\n");
    } else {
        printf("Error: %s\n", response.message);
    }
    
    return 0;
}

int cmd_write(client_t* client, parsed_command_t* cmd) {
    if (cmd->arg_count < 2) {
        printf("Usage: WRITE <filename> <sentence_number>\n");
        return -1;
    }
    
    int sentence_num = atoi(cmd->args[1]);
    request_t request;
    response_t response;
    
    // First, get storage server info from name server
    memset(&request, 0, sizeof(request));
    request.operation = OP_WRITE_BEGIN;
    strcpy(request.username, client->username);
    strcpy(request.filename, cmd->args[0]);
    request.sentence_num = sentence_num;
    
    if (send_request_to_nm(client, &request, &response) < 0) {
        printf("Failed to send request to Name Server\n");
        return -1;
    }
    
    if (response.status != 0) {
        printf("Error: %s\n", response.message);
        return -1;
    }
    
    // Connect to storage server
    int ss_socket = connect_to_storage_server(response.storage_server_ip, response.storage_server_port);
    if (ss_socket < 0) {
        printf("Failed to connect to storage server\n");
        return -1;
    }
    
    // Send write begin request to storage server
    if (send_request_to_ss(ss_socket, &request, &response) < 0) {
        printf("Failed to begin write operation\n");
        close(ss_socket);
        return -1;
    }
    
    if (response.status != 0) {
        printf("Error: %s\n", response.message);
        close(ss_socket);
        return -1;
    }
    
    printf("Write mode started. Enter commands in format: <word_index> <content>\n");
    printf("Type 'ETIRW' to finish writing.\n");
    
    char input[MAX_COMMAND_LENGTH];
    while (1) {
        printf("Client: ");
        fflush(stdout);
        
        if (fgets(input, sizeof(input), stdin) == NULL) {
            break;
        }
        
        input[strcspn(input, "\n")] = 0;
        
        if (strcmp(input, "ETIRW") == 0) {
            // Send write end request
            memset(&request, 0, sizeof(request));
            request.operation = OP_WRITE_END;
            strcpy(request.username, client->username);
            strcpy(request.filename, cmd->args[0]);
            request.sentence_num = sentence_num;
            
            if (send_request_to_ss(ss_socket, &request, &response) < 0) {
                printf("Failed to end write operation\n");
            } else if (response.status == 0) {
                printf("Write Successful!\n");
            } else {
                printf("Error: %s\n", response.message);
            }
            break;
        }
        
        // Parse word index and content
        char* space_pos = strchr(input, ' ');
        if (space_pos == NULL) {
            printf("Invalid format. Use: <word_index> <content>\n");
            continue;
        }
        
        *space_pos = '\0';
        int word_index = atoi(input);
        char* content = space_pos + 1;
        
        // Send write data request
        memset(&request, 0, sizeof(request));
        request.operation = OP_WRITE_DATA;
        strcpy(request.username, client->username);
        strcpy(request.filename, cmd->args[0]);
        request.sentence_num = sentence_num;
        request.word_index = word_index;
        strcpy(request.data, content);
        
        if (send_request_to_ss(ss_socket, &request, &response) < 0) {
            printf("Failed to send write data\n");
        } else if (response.status != 0) {
            printf("Error: %s\n", response.message);
        }
    }
    
    close(ss_socket);
    return 0;
}

int cmd_undo(client_t* client, parsed_command_t* cmd) {
    if (cmd->arg_count < 1) {
        printf("Usage: UNDO <filename>\n");
        return -1;
    }
    
    request_t request;
    response_t response;
    
    memset(&request, 0, sizeof(request));
    request.operation = OP_UNDO;
    strcpy(request.username, client->username);
    strcpy(request.filename, cmd->args[0]);
    
    if (send_request_to_nm(client, &request, &response) < 0) {
        printf("Failed to send request to Name Server\n");
        return -1;
    }
    
    if (response.status == 0) {
        printf("Undo Successful!\n");
    } else {
        printf("Error: %s\n", response.message);
    }
    
    return 0;
}

int cmd_info(client_t* client, parsed_command_t* cmd) {
    if (cmd->arg_count < 1) {
        printf("Usage: INFO <filename>\n");
        return -1;
    }
    
    request_t request;
    response_t response;
    
    memset(&request, 0, sizeof(request));
    request.operation = OP_INFO;
    strcpy(request.username, client->username);
    strcpy(request.filename, cmd->args[0]);
    
    if (send_request_to_nm(client, &request, &response) < 0) {
        printf("Failed to send request to Name Server\n");
        return -1;
    }
    
    if (response.status == 0) {
        printf("%s", response.data);
    } else {
        printf("Error: %s\n", response.message);
    }
    
    return 0;
}

int cmd_delete(client_t* client, parsed_command_t* cmd) {
    if (cmd->arg_count < 1) {
        printf("Usage: DELETE <filename>\n");
        return -1;
    }
    
    request_t request;
    response_t response;
    
    memset(&request, 0, sizeof(request));
    request.operation = OP_DELETE;
    strcpy(request.username, client->username);
    strcpy(request.filename, cmd->args[0]);
    
    if (send_request_to_nm(client, &request, &response) < 0) {
        printf("Failed to send request to Name Server\n");
        return -1;
    }
    
    if (response.status == 0) {
        printf("File '%s' deleted successfully!\n", cmd->args[0]);
    } else {
        printf("Error: %s\n", response.message);
    }
    
    return 0;
}

int cmd_stream(client_t* client, parsed_command_t* cmd) {
    if (cmd->arg_count < 1) {
        printf("Usage: STREAM <filename>\n");
        return -1;
    }
    
    request_t request;
    response_t response;
    
    memset(&request, 0, sizeof(request));
    request.operation = OP_STREAM;
    strcpy(request.username, client->username);
    strcpy(request.filename, cmd->args[0]);
    
    if (send_request_to_nm(client, &request, &response) < 0) {
        printf("Failed to send request to Name Server\n");
        return -1;
    }
    
    if (response.status != 0) {
        printf("Error: %s\n", response.message);
        return -1;
    }
    
    // Connect to storage server for streaming
    int ss_socket = connect_to_storage_server(response.storage_server_ip, response.storage_server_port);
    if (ss_socket < 0) {
        printf("Failed to connect to storage server\n");
        return -1;
    }
    
    if (send_request_to_ss(ss_socket, &request, &response) < 0) {
        printf("Failed to start streaming\n");
        close(ss_socket);
        return -1;
    }
    
    if (response.status != 0) {
        printf("Error: %s\n", response.message);
        close(ss_socket);
        return -1;
    }
    
    // Receive and display words with delay
    char word[256];
    while (recv(ss_socket, word, sizeof(word), 0) > 0) {
        if (strcmp(word, "STREAM_END") == 0) {
            break;
        }
        printf("%s ", word);
        fflush(stdout);
        usleep(100000); // 0.1 second delay
    }
    printf("\n");
    
    close(ss_socket);
    return 0;
}

int cmd_list(client_t* client, parsed_command_t* cmd) {
    request_t request;
    response_t response;
    
    memset(&request, 0, sizeof(request));
    request.operation = OP_LIST_USERS;
    strcpy(request.username, client->username);
    
    if (send_request_to_nm(client, &request, &response) < 0) {
        printf("Failed to send request to Name Server\n");
        return -1;
    }
    
    if (response.status == 0) {
        printf("%s", response.data);
    } else {
        printf("Error: %s\n", response.message);
    }
    
    return 0;
}

int cmd_addaccess(client_t* client, parsed_command_t* cmd) {
    if (cmd->arg_count < 3) {
        printf("Usage: ADDACCESS -R/-W <filename> <username>\n");
        return -1;
    }
    
    char access_type = (strcmp(cmd->args[0], "-W") == 0) ? 'W' : 'R';
    
    request_t request;
    response_t response;
    
    memset(&request, 0, sizeof(request));
    request.operation = OP_ADD_ACCESS;
    strcpy(request.username, client->username);
    strcpy(request.filename, cmd->args[1]);
    strcpy(request.access_user, cmd->args[2]);
    request.access_type = access_type;
    
    if (send_request_to_nm(client, &request, &response) < 0) {
        printf("Failed to send request to Name Server\n");
        return -1;
    }
    
    if (response.status == 0) {
        printf("Access granted successfully!\n");
    } else {
        printf("Error: %s\n", response.message);
    }
    
    return 0;
}

int cmd_remaccess(client_t* client, parsed_command_t* cmd) {
    if (cmd->arg_count < 2) {
        printf("Usage: REMACCESS <filename> <username>\n");
        return -1;
    }
    
    request_t request;
    response_t response;
    
    memset(&request, 0, sizeof(request));
    request.operation = OP_REMOVE_ACCESS;
    strcpy(request.username, client->username);
    strcpy(request.filename, cmd->args[0]);
    strcpy(request.access_user, cmd->args[1]);
    
    if (send_request_to_nm(client, &request, &response) < 0) {
        printf("Failed to send request to Name Server\n");
        return -1;
    }
    
    if (response.status == 0) {
        printf("Access removed successfully!\n");
    } else {
        printf("Error: %s\n", response.message);
    }
    
    return 0;
}

int cmd_exec(client_t* client, parsed_command_t* cmd) {
    if (cmd->arg_count < 1) {
        printf("Usage: EXEC <filename>\n");
        return -1;
    }
    
    request_t request;
    response_t response;
    
    memset(&request, 0, sizeof(request));
    request.operation = OP_EXEC;
    strcpy(request.username, client->username);
    strcpy(request.filename, cmd->args[0]);
    
    if (send_request_to_nm(client, &request, &response) < 0) {
        printf("Failed to send request to Name Server\n");
        return -1;
    }
    
    if (response.status == 0) {
        printf("%s", response.data);
    } else {
        printf("Error: %s\n", response.message);
    }
    
    return 0;
}
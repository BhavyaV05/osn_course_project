#include "../include/client.h"
#include "../include/commands.h"
#include "../include/network_client.h"

int client_init(client_t* client) {
    printf("Enter your username: ");
    if (fgets(client->username, sizeof(client->username), stdin) == NULL) {
        printf("Error reading username\n");
        return -1;
    }
    
    // Remove newline character
    client->username[strcspn(client->username, "\n")] = 0;
    
    if (strlen(client->username) == 0) {
        printf("Username cannot be empty\n");
        return -1;
    }
    
    strcpy(client->client_ip, "127.0.0.1");
    client->client_port = 9000 + (rand() % 1000); // Random client port
    client->connected = 0;
    
    return 0;
}

int client_connect_to_nm(client_t* client) {
    struct sockaddr_in nm_addr;
    
    client->nm_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (client->nm_socket < 0) {
        perror("Socket creation failed");
        return -1;
    }
    
    memset(&nm_addr, 0, sizeof(nm_addr));
    nm_addr.sin_family = AF_INET;
    nm_addr.sin_port = htons(NAME_SERVER_PORT);
    nm_addr.sin_addr.s_addr = inet_addr(NAME_SERVER_IP);
    
    if (connect(client->nm_socket, (struct sockaddr*)&nm_addr, sizeof(nm_addr)) < 0) {
        perror("Connection to Name Server failed");
        close(client->nm_socket);
        return -1;
    }
    
    // Send registration request
    request_t reg_request;
    response_t reg_response;
    
    memset(&reg_request, 0, sizeof(reg_request));
    reg_request.operation = OP_REGISTER_CLIENT;
    strcpy(reg_request.username, client->username);
    strcpy(reg_request.data, client->client_ip);
    reg_request.flags = client->client_port;
    
    if (send_request_to_nm(client, &reg_request, &reg_response) < 0) {
        printf("Failed to register with Name Server\n");
        close(client->nm_socket);
        return -1;
    }
    
    if (reg_response.status != 0) {
        printf("Registration failed: %s\n", reg_response.message);
        close(client->nm_socket);
        return -1;
    }
    
    client->connected = 1;
    printf("Connected to Name Server as user: %s\n", client->username);
    return 0;
}

void client_disconnect(client_t* client) {
    if (client->connected) {
        close(client->nm_socket);
        client->connected = 0;
        printf("Disconnected from Name Server\n");
    }
}

int client_run(client_t* client) {
    char input[MAX_COMMAND_LENGTH];
    parsed_command_t cmd;
    
    printf("\nWelcome to the Distributed File System!\n");
    printf("Type 'help' for available commands or 'exit' to quit.\n\n");
    
    while (1) {
        printf("%s@dfs> ", client->username);
        fflush(stdout);
        
        if (fgets(input, sizeof(input), stdin) == NULL) {
            break;
        }
        
        // Remove newline
        input[strcspn(input, "\n")] = 0;
        
        // Skip empty commands
        if (strlen(input) == 0) {
            continue;
        }
        
        command_type_t cmd_type = parse_command(input, &cmd);
        
        if (cmd_type == CMD_EXIT) {
            break;
        } else if (cmd_type == CMD_HELP) {
            client_print_help();
            continue;
        } else if (cmd_type == CMD_UNKNOWN) {
            printf("Unknown command. Type 'help' for available commands.\n");
            continue;
        }
        
        if (execute_command(client, &cmd) < 0) {
            printf("Command execution failed\n");
        }
    }
    
    return 0;
}

void client_print_help(void) {
    printf("\nAvailable commands:\n");
    printf("  VIEW [-a] [-l] [-al]     - List files\n");
    printf("  READ <filename>          - Read file content\n");
    printf("  CREATE <filename>        - Create new file\n");
    printf("  WRITE <filename> <sent#> - Write to file sentence\n");
    printf("  UNDO <filename>          - Undo last change\n");
    printf("  INFO <filename>          - Get file information\n");
    printf("  DELETE <filename>        - Delete file\n");
    printf("  STREAM <filename>        - Stream file content\n");
    printf("  LIST                     - List all users\n");
    printf("  ADDACCESS -R/-W <file> <user> - Grant access\n");
    printf("  REMACCESS <file> <user>  - Remove access\n");
    printf("  EXEC <filename>          - Execute file as commands\n");
    printf("  HELP                     - Show this help\n");
    printf("  EXIT                     - Quit the client\n\n");
}
#ifndef COMMANDS_H
#define COMMANDS_H

#include "client.h"

// Command types
typedef enum {
    CMD_VIEW,
    CMD_READ,
    CMD_CREATE,
    CMD_WRITE,
    CMD_UNDO,
    CMD_INFO,
    CMD_DELETE,
    CMD_STREAM,
    CMD_LIST,
    CMD_ADDACCESS,
    CMD_REMACCESS,
    CMD_EXEC,
    CMD_HELP,
    CMD_EXIT,
    CMD_UNKNOWN
} command_type_t;

typedef struct {
    command_type_t type;
    char args[10][MAX_FILENAME_LENGTH];
    int arg_count;
    int flags;
} parsed_command_t;

// Flag definitions
#define FLAG_ALL 0x01
#define FLAG_LIST 0x02

// Function declarations
command_type_t parse_command(const char* input, parsed_command_t* cmd);
int execute_command(client_t* client, parsed_command_t* cmd);

// Command handlers
int cmd_view(client_t* client, parsed_command_t* cmd);
int cmd_read(client_t* client, parsed_command_t* cmd);
int cmd_create(client_t* client, parsed_command_t* cmd);
int cmd_write(client_t* client, parsed_command_t* cmd);
int cmd_undo(client_t* client, parsed_command_t* cmd);
int cmd_info(client_t* client, parsed_command_t* cmd);
int cmd_delete(client_t* client, parsed_command_t* cmd);
int cmd_stream(client_t* client, parsed_command_t* cmd);
int cmd_list(client_t* client, parsed_command_t* cmd);
int cmd_addaccess(client_t* client, parsed_command_t* cmd);
int cmd_remaccess(client_t* client, parsed_command_t* cmd);
int cmd_exec(client_t* client, parsed_command_t* cmd);

#endif
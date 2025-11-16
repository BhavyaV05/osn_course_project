#ifndef NETWORK_H
#define NETWORK_H

#include "common.h"

typedef struct storage_server_t storage_server_t;

int network_send_response(int socket, response_t* response);
int network_receive_request(int socket, request_t* request);
int network_connect_to_nm(const char* host, int port, const char* server_info);
void network_start_client_server(storage_server_t* server, int port);

#endif
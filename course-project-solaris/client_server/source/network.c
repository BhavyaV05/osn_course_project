#include "../include/network_client.h"

int send_request_to_nm(client_t* client, request_t* request, response_t* response) {
    if (!client->connected) {
        return -1;
    }
    
    // Send request
    if (send(client->nm_socket, request, sizeof(request_t), 0) < 0) {
        perror("Failed to send request");
        return -1;
    }
    
    // Receive response
    if (recv(client->nm_socket, response, sizeof(response_t), 0) < 0) {
        perror("Failed to receive response");
        return -1;
    }
    
    return 0;
}

int connect_to_storage_server(const char* ip, int port) {
    int ss_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (ss_socket < 0) {
        perror("Failed to create socket for storage server");
        return -1;
    }
    
    struct sockaddr_in ss_addr;
    memset(&ss_addr, 0, sizeof(ss_addr));
    ss_addr.sin_family = AF_INET;
    ss_addr.sin_port = htons(port);
    ss_addr.sin_addr.s_addr = inet_addr(ip);
    
    if (connect(ss_socket, (struct sockaddr*)&ss_addr, sizeof(ss_addr)) < 0) {
        perror("Failed to connect to storage server");
        close(ss_socket);
        return -1;
    }
    
    return ss_socket;
}

int send_request_to_ss(int ss_socket, request_t* request, response_t* response) {
    // Send request
    if (send(ss_socket, request, sizeof(request_t), 0) < 0) {
        perror("Failed to send request to storage server");
        return -1;
    }
    
    // Receive response
    if (recv(ss_socket, response, sizeof(response_t), 0) < 0) {
        perror("Failed to receive response from storage server");
        return -1;
    }
    
    return 0;
}
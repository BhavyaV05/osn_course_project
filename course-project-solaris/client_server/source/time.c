#include "include/client.h"
#include <time.h>

int main() {
    srand(time(NULL));
    
    client_t client;
    
    printf("=== Distributed File System Client ===\n");
    
    if (client_init(&client) < 0) {
        printf("Failed to initialize client\n");
        return -1;
    }
    
    if (client_connect_to_nm(&client) < 0) {
        printf("Failed to connect to Name Server\n");
        return -1;
    }
    
    client_run(&client);
    
    client_disconnect(&client);
    
    printf("Client terminated.\n");
    return 0;
}
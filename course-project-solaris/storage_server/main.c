#include "include/storage_server.h"
#include <getopt.h>
#include <signal.h>

static storage_server_t* server = NULL;

void signal_handler(int sig) {
    printf("\nReceived signal %d, shutting down...\n", sig);
    if (server) {
        storage_server_stop(server);
        storage_server_destroy(server);
    }
    exit(0);
}

void print_usage(const char* program_name) {
    printf("Usage: %s [options]\n", program_name);
    printf("Options:\n");
    printf("  -h, --host HOST           Server host (default: localhost)\n");
    printf("  -n, --nm-port PORT        Name server port (default: 9090)\n");
    printf("  -c, --client-port PORT    Client port (default:9091)\n");
    printf("  -s, --storage-path PATH   Storage directory (default: storage_data)\n");
    printf("  --help                    Show this help message\n");
}

int main(int argc, char* argv[]) {
    const char* host = "localhost";
    int nm_port = 9090;
    int client_port = 9091;

    const char* storage_path = "storage_data";

    static struct option long_options[] = {
        {"host", required_argument, 0, 'h'},
        {"nm-port", required_argument, 0, 'n'},
        {"client-port", required_argument, 0, 'c'},
        {"storage-path", required_argument, 0, 's'},
        {"help", no_argument, 0, 0},
        {0, 0, 0, 0}
    };

    int opt;
    int option_index = 0;

    while ((opt = getopt_long(argc, argv, "h:n:c:s", long_options, &option_index)) != -1) {
        switch(opt) {
            case 'h':
                host = optarg;
                break;
            case 'n':
                nm_port = atoi(optarg);
                break;
            case 'c':
                client_port = atoi(optarg);
                break;
            case 's':
                storage_path = optarg;
                break;
            case 0:
                if (strcmp(long_options[option_index].name, "help") == 0) {
                    print_usage(argv[0]);
                    return 0;
                }
                break;
            default:
                print_usage(argv[0]);
                return 1;
        }
    }

    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    printf("Starting LangOS storage server...\n");
    printf("Host: %s\n", host);
    printf("Name server port: %d\n", nm_port);
    printf("Client port: %d\n", client_port);
    printf("Storage path: %s\n", storage_path);

    server = storage_server_create(host, nm_port, client_port, storage_path);
    if (!server) {
        fprintf(stderr, "Failed to create storage server\n");
        storage_server_destroy(server);
        return 1;
    }

    return 0;
}
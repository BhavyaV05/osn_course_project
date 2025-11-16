#include "../include/ns.h"
#include <pthread.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <errno.h>

#define NS_PORT 8080
#define MAX_SERVERS 128
#define MAX_FILE_MAP 2048

static storage_server_info_t servers[MAX_SERVERS];
static int server_count = 0;
static pthread_mutex_t servers_lock = PTHREAD_MUTEX_INITIALIZER;

static file_map_entry_t file_map[MAX_FILE_MAP];
static int file_map_count = 0;
static pthread_mutex_t file_map_lock = PTHREAD_MUTEX_INITIALIZER;

static char clients[MAX_SERVERS][MAX_USERNAME_LENGTH];
static int client_count = 0;

static void log_msg(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    char buf[1024];
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    time_t t = time(NULL);
    char ts[64];
    strftime(ts, sizeof(ts), "%Y-%m-%d %H:%M:%S", localtime(&t));
    printf("[%s] %s\n", ts, buf);
}

static void add_storage_server(const char* ip, int client_port) {
    pthread_mutex_lock(&servers_lock);
    for (int i = 0; i < server_count; ++i) {
        if (strcmp(servers[i].ip, ip) == 0 && servers[i].client_port == client_port) {
            servers[i].last_seen = time(NULL);
            pthread_mutex_unlock(&servers_lock);
            return;
        }
    }
    if (server_count < MAX_SERVERS) {
        strncpy(servers[server_count].ip, ip, sizeof(servers[server_count].ip)-1);
        servers[server_count].client_port = client_port;
        servers[server_count].last_seen = time(NULL);
        server_count++;
        log_msg("Registered storage server %s:%d (total=%d)", ip, client_port, server_count);
    } else {
        log_msg("Storage server registry full, cannot add %s:%d", ip, client_port);
    }
    pthread_mutex_unlock(&servers_lock);
}

static int choose_server_index() {
    pthread_mutex_lock(&servers_lock);
    if (server_count == 0) {
        pthread_mutex_unlock(&servers_lock);
        return -1;
    }
    static int rr = 0;
    int idx = rr % server_count;
    rr++;
    pthread_mutex_unlock(&servers_lock);
    return idx;
}

static void map_file_to_server(const char* filename, int server_idx) {
    pthread_mutex_lock(&file_map_lock);
    for (int i = 0; i < file_map_count; ++i) {
        if (strcmp(file_map[i].filename, filename) == 0) {
            file_map[i].server_idx = server_idx;
            pthread_mutex_unlock(&file_map_lock);
            return;
        }
    }
    if (file_map_count < MAX_FILE_MAP) {
        strncpy(file_map[file_map_count].filename, filename, sizeof(file_map[file_map_count].filename)-1);
        file_map[file_map_count].server_idx = server_idx;
        file_map_count++;
        log_msg("Mapped file '%s' -> server %d", filename, server_idx);
    }
    pthread_mutex_unlock(&file_map_lock);
}

static int lookup_file_server(const char* filename, int* out_idx) {
    pthread_mutex_lock(&file_map_lock);
    for (int i = 0; i < file_map_count; ++i) {
        if (strcmp(file_map[i].filename, filename) == 0) {
            *out_idx = file_map[i].server_idx;
            pthread_mutex_unlock(&file_map_lock);
            return 1;
        }
    }
    pthread_mutex_unlock(&file_map_lock);
    return 0;
}

static void add_client_username(const char* username) {
    if (!username || username[0] == '\0') return;
    for (int i = 0; i < client_count; ++i) {
        if (strcmp(clients[i], username) == 0) return;
    }
    if (client_count < MAX_SERVERS) {
        strncpy(clients[client_count], username, MAX_USERNAME_LENGTH-1);
        client_count++;
    }
}

static void handle_binary_request(int sock, request_t* req) {
    response_t resp;
    memset(&resp, 0, sizeof(resp));

    switch (req->operation) {
        case OP_REGISTER_CLIENT:
            add_client_username(req->username);
            resp.status = 0;
            snprintf(resp.message, sizeof(resp.message), "Client '%s' registered", req->username);
            break;
        case OP_VIEW:
            // Return known files (from map)
            {
                char buf[MAX_RESPONSE_SIZE];
                buf[0] = '\0';
                pthread_mutex_lock(&file_map_lock);
                if (file_map_count == 0) {
                    strncpy(buf, "No files known to Name Server.\n", sizeof(buf)-1);
                } else {
                    for (int i = 0; i < file_map_count; ++i) {
                        strncat(buf, file_map[i].filename, sizeof(buf)-strlen(buf)-1);
                        strncat(buf, "\n", sizeof(buf)-strlen(buf)-1);
                    }
                }
                pthread_mutex_unlock(&file_map_lock);
                resp.status = 0;
                strncpy(resp.data, buf, sizeof(resp.data)-1);
            }
            break;
        case OP_CREATE:
            {
                int idx = choose_server_index();
                if (idx < 0) {
                    resp.status = -1;
                    snprintf(resp.message, sizeof(resp.message), "No storage servers available");
                } else {
                    // Map file to chosen server and tell client where to contact
                    map_file_to_server(req->filename, idx);
                    resp.status = 0;
                    strncpy(resp.storage_server_ip, servers[idx].ip, sizeof(resp.storage_server_ip)-1);
                    resp.storage_server_port = servers[idx].client_port;
                    snprintf(resp.message, sizeof(resp.message), "File will be created on %s:%d", servers[idx].ip, servers[idx].client_port);
                }
            }
            break;
        case OP_READ:
        case OP_STREAM:
        case OP_WRITE_BEGIN:
        case OP_WRITE_DATA:
        case OP_WRITE_END:
        case OP_DELETE:
        case OP_INFO:
        case OP_UNDO:
        case OP_EXEC:
            {
                int sidx = -1;
                if (lookup_file_server(req->filename, &sidx)) {
                    resp.status = 0;
                    strncpy(resp.storage_server_ip, servers[sidx].ip, sizeof(resp.storage_server_ip)-1);
                    resp.storage_server_port = servers[sidx].client_port;
                    snprintf(resp.message, sizeof(resp.message), "Forward to %s:%d", servers[sidx].ip, servers[sidx].client_port);
                } else {
                    resp.status = -1;
                    snprintf(resp.message, sizeof(resp.message), "File '%s' not found", req->filename);
                }
            }
            break;
        case OP_LIST_USERS:
            {
                char buf[MAX_RESPONSE_SIZE];
                buf[0] = '\0';
                for (int i = 0; i < client_count; ++i) {
                    strncat(buf, clients[i], sizeof(buf)-strlen(buf)-1);
                    strncat(buf, "\n", sizeof(buf)-strlen(buf)-1);
                }
                resp.status = 0;
                strncpy(resp.data, buf, sizeof(resp.data)-1);
            }
            break;
        case OP_ADD_ACCESS:
        case OP_REMOVE_ACCESS:
            resp.status = 0;
            snprintf(resp.message, sizeof(resp.message), "Access request forwarded (not implemented on NS)");
            break;
        default:
            resp.status = -1;
            snprintf(resp.message, sizeof(resp.message), "Unknown operation %d", req->operation);
            break;
    }

    send(sock, &resp, sizeof(resp), 0);
}

static void* client_thread(void* arg) {
    int client_sock = *(int*)arg;
    free(arg);

    // Peek first bytes to detect registration string
    char peekbuf[32];
    int n = recv(client_sock, peekbuf, sizeof(peekbuf)-1, MSG_PEEK);
    if (n <= 0) {
        close(client_sock);
        return NULL;
    }
    peekbuf[n] = '\0';

    if (strncmp(peekbuf, "STORAGE_SERVER", 14) == 0) {
        // Read the registration string
        char regbuf[8192];
        int r = recv(client_sock, regbuf, sizeof(regbuf)-1, 0);
        if (r > 0) {
            regbuf[r] = '\0';
            // Expected format: STORAGE_SERVER|<ip>|<nm_port>|<client_port>|<file1>|<file2>|...
            char* saveptr = NULL;
            char* token = strtok_r(regbuf, "|", &saveptr);
            if (token && strcmp(token, "STORAGE_SERVER") == 0) {
                char* ip = strtok_r(NULL, "|", &saveptr);
                char* nmport = strtok_r(NULL, "|", &saveptr);
                char* clientport = strtok_r(NULL, "|", &saveptr);
                if (ip && clientport) {
                    int cport = atoi(clientport);
                    add_storage_server(ip, cport);
                    
                    // Map all files to this server
                    pthread_mutex_lock(&servers_lock);
                    int server_idx = -1;
                    for (int i = 0; i < server_count; ++i) {
                        if (strcmp(servers[i].ip, ip) == 0 && servers[i].client_port == cport) {
                            server_idx = i;
                            break;
                        }
                    }
                    pthread_mutex_unlock(&servers_lock);
                    
                    if (server_idx >= 0) {
                        char* filename = strtok_r(NULL, "|", &saveptr);
                        while (filename != NULL) {
                            map_file_to_server(filename, server_idx);
                            filename = strtok_r(NULL, "|", &saveptr);
                        }
                    }
                }
            }
        }
        close(client_sock);
        return NULL;
    }

    // Otherwise treat as binary request from client
    request_t req;
    int received = recv(client_sock, &req, sizeof(req), 0);
    if (received <= 0) {
        close(client_sock);
        return NULL;
    }
    handle_binary_request(client_sock, &req);

    close(client_sock);
    return NULL;
}

int main(int argc, char** argv) {
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket");
        return 1;
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(NS_PORT);

    if (bind(server_fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("bind");
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, 16) < 0) {
        perror("listen");
        close(server_fd);
        return 1;
    }

    log_msg("Name Server listening on port %d", NS_PORT);

    while (1) {
        int* client_sock = malloc(sizeof(int));
        *client_sock = accept(server_fd, NULL, NULL);
        if (*client_sock < 0) {
            free(client_sock);
            perror("accept");
            continue;
        }
        pthread_t th;
        pthread_create(&th, NULL, client_thread, client_sock);
        pthread_detach(th);
    }

    close(server_fd);
    return 0;
}

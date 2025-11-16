#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <dirent.h>
#include <sys/stat.h>
#include <errno.h>

#define MAX_FILENAME_LEN 256
#define MAX_USERNAME_LEN 64
#define MAX_CONTENT_LEN 4096
#define MAX_SENTENCES 1000
#define MAX_WORDS_PER_SENTENCE 100
#define MAX_USERS 100
#define UNDO_HISTORY_SIZE 100

// error codes
#define SUCCESS 0
#define ERROR_FILE_NOT_FOUND -1
#define ERROR_ACCESS_DENIED -2
#define ERROR_FILE_EXISTS -3
#define ERROR_LOCKED -4
#define ERROR_INVALID_OPERATION -5
#define ERROR_SYSTEM -6
#define ERROR_NETWORK -7

// operation types
#define OP_CREATE 1
#define OP_READ 2
#define OP_WRITE_BEGIN 3
#define OP_WRITE_EXECUTE 4
#define OP_WRITE_END 5
#define OP_UNDO 6
#define OP_DELETE 7
#define OP_INFO 8
#define OP_STREAM 9
#define OP_ADD_ACCESS 10
#define OP_REMOVE_ACCESS 11


typedef struct {
    char word[MAX_CONTENT_LEN];
} word_t;

typedef struct {
    word_t words[MAX_WORDS_PER_SENTENCE];
    int word_count;
    pthread_mutex_t lock;
    int is_locked;
} sentence_t;

typedef struct {
    char username[MAX_USERNAME_LEN];
    int read_access;
    int write_access;
} user_access_t;

typedef struct {
    char content[MAX_CONTENT_LEN];
    time_t timestamp;
} undo_entry_t;

typedef struct {
    char filename[MAX_FILENAME_LEN];
    char owner[MAX_USERNAME_LEN];
    time_t created_at;
    time_t modified_at;
    time_t accessed_at;
    user_access_t access_list[MAX_USERS];
    int access_count;
    int word_count;
    int char_count;
    int sentence_count;
    undo_entry_t undo_history[UNDO_HISTORY_SIZE];
    int undo_index;
    int undo_count;
} file_metadata_t;

typedef struct {
    char filename[MAX_FILENAME_LEN];
    int sentence_index;
    int word_index;
    char content[MAX_CONTENT_LEN];
} write_operation_t;

typedef struct {
    int operation;
    char filename[MAX_FILENAME_LEN];
    char username[MAX_USERNAME_LEN];
    write_operation_t write_op;
    int sentence_index;
    char content[MAX_CONTENT_LEN];
} request_t;

typedef struct {
    int status;
    char message[MAX_CONTENT_LEN];
    char content[MAX_CONTENT_LEN];
    file_metadata_t info;
} response_t;

#endif
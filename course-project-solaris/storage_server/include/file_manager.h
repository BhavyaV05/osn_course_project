#ifndef FILE_MANAGER_H
#define FILE_MANAGER_H

#include "common.h"
#include "locking.h"

typedef struct file_manager_t file_manager_t;

file_manager_t* file_manager_create(const char* storage_path);
void file_manager_destroy(file_manager_t* fm);

int file_manager_create_file(file_manager_t* fm, const char* filename, const char* owner);
int file_manager_read_file(file_manager_t* fm, const char* filename, char* content, size_t max_len);
int file_manager_write_begin(file_manager_t* fm, const char* filename, int sentence_index);
int file_manager_write_execute(file_manager_t* fm, const char* filename, int sentence_index, int word_index, const char* content);
int file_manager_write_end(file_manager_t* fm, const char* filename, int sentence_index);
int file_manager_undo_change(file_manager_t* fm, const char* filename);
int file_manager_delete_file(file_manager_t* fm, const char* filename);
int file_manager_get_info(file_manager_t* fm, const char* filename, file_metadata_t* info);
int file_manager_add_access(file_manager_t* fm, const char* filename, const char* username, int read_access, int write_access);
int file_manager_remove_access(file_manager_t* fm, const char* filename, const char* username);
int file_manager_has_write_access(file_manager_t* fm, const char* filename, const char* username);
int file_manager_has_read_access(file_manager_t* fm, const char* filename, const char* username);
int file_manager_list_files(file_manager_t* fm, char* buffer, size_t buffer_size);

#endif
#include "../include/file_manager.h"
#include "../include/locking.h"
#include <dirent.h>
#include <sys/stat.h>
#include <ctype.h>

// Define the actual structure here (not in header)
struct file_manager_t {
    char storage_path[MAX_CONTENT_LEN];
    file_metadata_t* files;
    int file_count;
    int max_files;
    pthread_mutex_t metadata_lock;
};

// Static helper functions
static void save_metadata(file_manager_t* fm);
static void load_metadata(file_manager_t* fm);
static int split_into_sentences(const char* content, char sentences[MAX_SENTENCES][MAX_CONTENT_LEN], int* sentence_count);
static void join_sentences(char sentences[MAX_SENTENCES][MAX_CONTENT_LEN], int count, char* result);
static int count_sentences(const char* content);
static int count_words(const char* content);
static void save_undo_state(file_manager_t* fm, const char* filename, const char* content);
static char* load_undo_state(file_manager_t* fm, const char* filename);
static file_metadata_t* find_file_metadata(file_manager_t* fm, const char* filename);
static int update_file_content(file_manager_t* fm, const char* filename, const char* content);

file_manager_t* file_manager_create(const char* storage_path) {
    file_manager_t* fm = malloc(sizeof(file_manager_t));
    if (!fm) return NULL;
    
    strncpy(fm->storage_path, storage_path, MAX_CONTENT_LEN - 1);
    fm->file_count = 0;
    fm->max_files = 100;
    fm->files = malloc(sizeof(file_metadata_t) * fm->max_files);
    if (!fm->files) {
        free(fm);
        return NULL;
    }
    
    pthread_mutex_init(&fm->metadata_lock, NULL);
    
    // Create storage directory
    mkdir(storage_path, 0755);
    
    load_metadata(fm);
    return fm;
}

void file_manager_destroy(file_manager_t* fm) {
    if (fm) {
        save_metadata(fm);
        free(fm->files);
        pthread_mutex_destroy(&fm->metadata_lock);
        free(fm);
    }
}

static void save_metadata(file_manager_t* fm) {
    char metadata_path[MAX_CONTENT_LEN];
    snprintf(metadata_path, sizeof(metadata_path), "%s/metadata.bin", fm->storage_path);
    
    FILE* file = fopen(metadata_path, "wb");
    if (file) {
        fwrite(&fm->file_count, sizeof(int), 1, file);
        fwrite(fm->files, sizeof(file_metadata_t), fm->file_count, file);
        fclose(file);
    }
}

static void load_metadata(file_manager_t* fm) {
    char metadata_path[MAX_CONTENT_LEN];
    snprintf(metadata_path, sizeof(metadata_path), "%s/metadata.bin", fm->storage_path);
    
    FILE* file = fopen(metadata_path, "rb");
    if (file) {
        size_t read_count = fread(&fm->file_count, sizeof(int), 1, file);
        if (read_count != 1) {
            fclose(file);
            return;
        }
        
        if (fm->file_count > fm->max_files) {
            fm->max_files = fm->file_count * 2;
            file_metadata_t* new_files = realloc(fm->files, sizeof(file_metadata_t) * fm->max_files);
            if (new_files) {
                fm->files = new_files;
            } else {
                fm->file_count = 0;
                fclose(file);
                return;
            }
        }
        
        read_count = fread(fm->files, sizeof(file_metadata_t), fm->file_count, file);
        if (read_count != (size_t)fm->file_count) {
            fm->file_count = 0;
        }
        fclose(file);
    }
}

static file_metadata_t* find_file_metadata(file_manager_t* fm, const char* filename) {
    for (int i = 0; i < fm->file_count; i++) {
        if (strcmp(fm->files[i].filename, filename) == 0) {
            return &fm->files[i];
        }
    }
    return NULL;
}

int file_manager_create_file(file_manager_t* fm, const char* filename, const char* owner) {
    pthread_mutex_lock(&fm->metadata_lock);
    
    // Check if file exists
    if (find_file_metadata(fm, filename)) {
        pthread_mutex_unlock(&fm->metadata_lock);
        return ERROR_FILE_EXISTS;
    }
    
    // Add new file metadata
    if (fm->file_count >= fm->max_files) {
        fm->max_files *= 2;
        file_metadata_t* new_files = realloc(fm->files, sizeof(file_metadata_t) * fm->max_files);
        if (!new_files) {
            pthread_mutex_unlock(&fm->metadata_lock);
            return ERROR_SYSTEM;
        }
        fm->files = new_files;
    }
    
    file_metadata_t* meta = &fm->files[fm->file_count];
    strncpy(meta->filename, filename, MAX_FILENAME_LEN - 1);
    strncpy(meta->owner, owner, MAX_USERNAME_LEN - 1);
    meta->created_at = time(NULL);
    meta->modified_at = meta->created_at;
    meta->accessed_at = meta->created_at;
    meta->word_count = 0;
    meta->char_count = 0;
    meta->sentence_count = 0;
    meta->access_count = 1;
    meta->undo_index = 0;
    meta->undo_count = 0;
    
    // Add owner to access list
    strncpy(meta->access_list[0].username, owner, MAX_USERNAME_LEN - 1);
    meta->access_list[0].read_access = 1;
    meta->access_list[0].write_access = 1;
    
    fm->file_count++;
    
    // Create empty file
    char filepath[MAX_CONTENT_LEN];
    snprintf(filepath, sizeof(filepath), "%s/%s.txt", fm->storage_path, filename);
    FILE* file = fopen(filepath, "w");
    if (file) {
        fclose(file);
    } else {
        pthread_mutex_unlock(&fm->metadata_lock);
        return ERROR_SYSTEM;
    }
    
    save_metadata(fm);
    pthread_mutex_unlock(&fm->metadata_lock);
    return SUCCESS;
}

int file_manager_read_file(file_manager_t* fm, const char* filename, char* content, size_t max_len) {
    char filepath[MAX_CONTENT_LEN];
    snprintf(filepath, sizeof(filepath), "%s/%s.txt", fm->storage_path, filename);
    
    FILE* file = fopen(filepath, "r");
    if (!file) {
        return ERROR_FILE_NOT_FOUND;
    }
    
    // Read file content
    size_t bytes_read = fread(content, 1, max_len - 1, file);
    content[bytes_read] = '\0';
    fclose(file);
    
    // Update access time
    pthread_mutex_lock(&fm->metadata_lock);
    file_metadata_t* meta = find_file_metadata(fm, filename);
    if (meta) {
        meta->accessed_at = time(NULL);
        save_metadata(fm);
    }
    pthread_mutex_unlock(&fm->metadata_lock);
    
    return SUCCESS;
}

static int split_into_sentences(const char* content, char sentences[MAX_SENTENCES][MAX_CONTENT_LEN], int* sentence_count) {
    *sentence_count = 0;
    if (!content || strlen(content) == 0) {
        return SUCCESS;
    }
    
    const char* start = content;
    const char* current = content;
    int in_sentence = 0;
    
    while (*current && *sentence_count < MAX_SENTENCES - 1) {
        if (*current == '.' || *current == '!' || *current == '?') {
            // Found sentence delimiter
            int length = current - start + 1;
            if (length > 0 && length < MAX_CONTENT_LEN) {
                strncpy(sentences[*sentence_count], start, length);
                sentences[*sentence_count][length] = '\0';
                (*sentence_count)++;
            }
            start = current + 1;
            in_sentence = 0;
        } else if (!isspace(*current)) {
            in_sentence = 1;
        }
        current++;
    }
    
    // Handle remaining text (if any)
    if (in_sentence && *sentence_count < MAX_SENTENCES - 1) {
        int length = strlen(start);
        if (length > 0 && length < MAX_CONTENT_LEN) {
            strncpy(sentences[*sentence_count], start, length);
            sentences[*sentence_count][length] = '\0';
            (*sentence_count)++;
        }
    }
    
    return SUCCESS;
}

static void join_sentences(char sentences[MAX_SENTENCES][MAX_CONTENT_LEN], int count, char* result) {
    result[0] = '\0';
    for (int i = 0; i < count; i++) {
        if (i > 0) {
            strcat(result, " ");
        }
        strcat(result, sentences[i]);
    }
}

static int count_sentences(const char* content) {
    if (!content || strlen(content) == 0) return 0;
    
    int count = 0;
    int in_sentence = 0;
    
    for (const char* c = content; *c; c++) {
        if (*c == '.' || *c == '!' || *c == '?') {
            count++;
            in_sentence = 0;
        } else if (!isspace(*c)) {
            in_sentence = 1;
        }
    }
    
    // Count last sentence if it doesn't end with delimiter
    if (in_sentence) {
        count++;
    }
    
    return count;
}

static int count_words(const char* content) {
    if (!content || strlen(content) == 0) return 0;
    
    int count = 0;
    int in_word = 0;
    
    for (const char* c = content; *c; c++) {
        if (isspace(*c)) {
            if (in_word) {
                count++;
                in_word = 0;
            }
        } else {
            in_word = 1;
        }
    }
    
    if (in_word) {
        count++;
    }
    
    return count;
}

static void save_undo_state(file_manager_t* fm, const char* filename, const char* content) {
    file_metadata_t* meta = find_file_metadata(fm, filename);
    if (!meta) return;
    
    int index = meta->undo_index;
    strncpy(meta->undo_history[index].content, content, MAX_CONTENT_LEN - 1);
    meta->undo_history[index].timestamp = time(NULL);
    
    meta->undo_index = (meta->undo_index + 1) % UNDO_HISTORY_SIZE;
    if (meta->undo_count < UNDO_HISTORY_SIZE) {
        meta->undo_count++;
    }
}

static char* load_undo_state(file_manager_t* fm, const char* filename) {
    file_metadata_t* meta = find_file_metadata(fm, filename);
    if (!meta || meta->undo_count == 0) return NULL;
    
    int index = (meta->undo_index - 1 + UNDO_HISTORY_SIZE) % UNDO_HISTORY_SIZE;
    return meta->undo_history[index].content;
}

static int update_file_content(file_manager_t* fm, const char* filename, const char* content) {
    char filepath[MAX_CONTENT_LEN];
    snprintf(filepath, sizeof(filepath), "%s/%s.txt", fm->storage_path, filename);
    
    FILE* file = fopen(filepath, "w");
    if (!file) {
        return ERROR_SYSTEM;
    }
    
    fputs(content, file);
    fclose(file);
    
    // Update metadata
    file_metadata_t* meta = find_file_metadata(fm, filename);
    if (meta) {
        meta->modified_at = time(NULL);
        meta->word_count = count_words(content);
        meta->char_count = strlen(content);
        meta->sentence_count = count_sentences(content);
        save_metadata(fm);
    }
    
    return SUCCESS;
}

int file_manager_write_begin(file_manager_t* fm, const char* filename, int sentence_index) {
    // This function is mainly for locking, which is handled by the sentence_lock module
    // We just validate that the file exists
    (void)sentence_index; // Unused parameter for now
    return find_file_metadata(fm, filename) ? SUCCESS : ERROR_FILE_NOT_FOUND;
}

int file_manager_write_execute(file_manager_t* fm, const char* filename, int sentence_index, 
                              int word_index, const char* content) {
    pthread_mutex_lock(&fm->metadata_lock);
    
    file_metadata_t* meta = find_file_metadata(fm, filename);
    if (!meta) {
        pthread_mutex_unlock(&fm->metadata_lock);
        return ERROR_FILE_NOT_FOUND;
    }
    
    // Read current content
    char current_content[MAX_CONTENT_LEN];
    char filepath[MAX_CONTENT_LEN];
    snprintf(filepath, sizeof(filepath), "%s/%s.txt", fm->storage_path, filename);
    
    FILE* file = fopen(filepath, "r");
    if (!file) {
        pthread_mutex_unlock(&fm->metadata_lock);
        return ERROR_FILE_NOT_FOUND;
    }
    
    size_t bytes_read = fread(current_content, 1, MAX_CONTENT_LEN - 1, file);
    current_content[bytes_read] = '\0';
    fclose(file);
    
    // Save undo state
    save_undo_state(fm, filename, current_content);
    
    // Split into sentences
    char sentences[MAX_SENTENCES][MAX_CONTENT_LEN];
    int sentence_count = 0;
    split_into_sentences(current_content, sentences, &sentence_count);
    
    // Check if sentence index is valid
    if (sentence_index < 0 || sentence_index >= sentence_count) {
        pthread_mutex_unlock(&fm->metadata_lock);
        return ERROR_INVALID_OPERATION;
    }
    
    // Split target sentence into words
    char* target_sentence = sentences[sentence_index];
    char words[MAX_WORDS_PER_SENTENCE][MAX_CONTENT_LEN];
    int word_count = 0;
    
    char temp_sentence[MAX_CONTENT_LEN];
    strncpy(temp_sentence, target_sentence, sizeof(temp_sentence) - 1);
    
    char* token = strtok(temp_sentence, " ");
    while (token && word_count < MAX_WORDS_PER_SENTENCE) {
        strncpy(words[word_count], token, MAX_CONTENT_LEN - 1);
        word_count++;
        token = strtok(NULL, " ");
    }
    
    // Update or add word
    if (word_index >= 0 && word_index < MAX_WORDS_PER_SENTENCE) {
        if (word_index >= word_count) {
            // Add new words if needed
            for (int i = word_count; i <= word_index; i++) {
                words[i][0] = '\0';
            }
            word_count = word_index + 1;
        }
        strncpy(words[word_index], content, MAX_CONTENT_LEN - 1);
    } else {
        pthread_mutex_unlock(&fm->metadata_lock);
        return ERROR_INVALID_OPERATION;
    }
    
    // Rebuild sentence
    sentences[sentence_index][0] = '\0';
    for (int i = 0; i < word_count; i++) {
        if (i > 0) strcat(sentences[sentence_index], " ");
        strcat(sentences[sentence_index], words[i]);
    }
    
    // Handle sentence delimiters in content
    char temp_sentences[MAX_SENTENCES][MAX_CONTENT_LEN];
    int temp_count = 0;
    split_into_sentences(sentences[sentence_index], temp_sentences, &temp_count);
    
    if (temp_count > 1) {
        // Replace the single sentence with multiple sentences
        for (int i = 0; i < temp_count; i++) {
            if (sentence_index + i < MAX_SENTENCES) {
                strcpy(sentences[sentence_index + i], temp_sentences[i]);
            }
        }
        sentence_count = sentence_count - 1 + temp_count;
    }
    
    // Join all sentences back
    char new_content[MAX_CONTENT_LEN];
    join_sentences(sentences, sentence_count, new_content);
    
    // Write back to file
    int result = update_file_content(fm, filename, new_content);
    pthread_mutex_unlock(&fm->metadata_lock);
    
    return result;
}

int file_manager_write_end(file_manager_t* fm, const char* filename, int sentence_index) {
    // Lock release is handled by sentence_lock module
    (void)fm; // Unused parameters
    (void)filename;
    (void)sentence_index;
    return SUCCESS;
}

int file_manager_undo_change(file_manager_t* fm, const char* filename) {
    pthread_mutex_lock(&fm->metadata_lock);
    
    file_metadata_t* meta = find_file_metadata(fm, filename);
    if (!meta || meta->undo_count == 0) {
        pthread_mutex_unlock(&fm->metadata_lock);
        return ERROR_INVALID_OPERATION;
    }
    
    char* previous_content = load_undo_state(fm, filename);
    if (!previous_content) {
        pthread_mutex_unlock(&fm->metadata_lock);
        return ERROR_INVALID_OPERATION;
    }
    
    // Update undo history
    meta->undo_count--;
    meta->undo_index = (meta->undo_index - 1 + UNDO_HISTORY_SIZE) % UNDO_HISTORY_SIZE;
    
    // Restore previous content
    int result = update_file_content(fm, filename, previous_content);
    pthread_mutex_unlock(&fm->metadata_lock);
    
    return result;
}

int file_manager_delete_file(file_manager_t* fm, const char* filename) {
    pthread_mutex_lock(&fm->metadata_lock);
    
    file_metadata_t* meta = find_file_metadata(fm, filename);
    if (!meta) {
        pthread_mutex_unlock(&fm->metadata_lock);
        return ERROR_FILE_NOT_FOUND;
    }
    
    // Delete physical file
    char filepath[MAX_CONTENT_LEN];
    snprintf(filepath, sizeof(filepath), "%s/%s.txt", fm->storage_path, filename);
    
    if (remove(filepath) != 0) {
        pthread_mutex_unlock(&fm->metadata_lock);
        return ERROR_SYSTEM;
    }
    
    // Remove from metadata
    int index = -1;
    for (int i = 0; i < fm->file_count; i++) {
        if (strcmp(fm->files[i].filename, filename) == 0) {
            index = i;
            break;
        }
    }
    
    if (index != -1) {
        // Shift remaining files
        for (int i = index; i < fm->file_count - 1; i++) {
            fm->files[i] = fm->files[i + 1];
        }
        fm->file_count--;
    }
    
    save_metadata(fm);
    pthread_mutex_unlock(&fm->metadata_lock);
    return SUCCESS;
}

int file_manager_get_info(file_manager_t* fm, const char* filename, file_metadata_t* info) {
    pthread_mutex_lock(&fm->metadata_lock);
    
    file_metadata_t* meta = find_file_metadata(fm, filename);
    if (!meta) {
        pthread_mutex_unlock(&fm->metadata_lock);
        return ERROR_FILE_NOT_FOUND;
    }
    
    // Copy metadata
    memcpy(info, meta, sizeof(file_metadata_t));
    
    pthread_mutex_unlock(&fm->metadata_lock);
    return SUCCESS;
}

int file_manager_add_access(file_manager_t* fm, const char* filename, const char* username, 
                           int read_access, int write_access) {
    pthread_mutex_lock(&fm->metadata_lock);
    
    file_metadata_t* meta = find_file_metadata(fm, filename);
    if (!meta) {
        pthread_mutex_unlock(&fm->metadata_lock);
        return ERROR_FILE_NOT_FOUND;
    }
    
    // Check if user already exists
    for (int i = 0; i < meta->access_count; i++) {
        if (strcmp(meta->access_list[i].username, username) == 0) {
            // Update existing access
            meta->access_list[i].read_access = read_access;
            meta->access_list[i].write_access = write_access;
            save_metadata(fm);
            pthread_mutex_unlock(&fm->metadata_lock);
            return SUCCESS;
        }
    }
    
    // Add new user
    if (meta->access_count >= MAX_USERS) {
        pthread_mutex_unlock(&fm->metadata_lock);
        return ERROR_SYSTEM;
    }
    
    strncpy(meta->access_list[meta->access_count].username, username, MAX_USERNAME_LEN - 1);
    meta->access_list[meta->access_count].read_access = read_access;
    meta->access_list[meta->access_count].write_access = write_access;
    meta->access_count++;
    
    save_metadata(fm);
    pthread_mutex_unlock(&fm->metadata_lock);
    return SUCCESS;
}

int file_manager_remove_access(file_manager_t* fm, const char* filename, const char* username) {
    pthread_mutex_lock(&fm->metadata_lock);
    
    file_metadata_t* meta = find_file_metadata(fm, filename);
    if (!meta) {
        pthread_mutex_unlock(&fm->metadata_lock);
        return ERROR_FILE_NOT_FOUND;
    }
    
    // Find and remove user
    int index = -1;
    for (int i = 0; i < meta->access_count; i++) {
        if (strcmp(meta->access_list[i].username, username) == 0) {
            index = i;
            break;
        }
    }
    
    if (index == -1) {
        pthread_mutex_unlock(&fm->metadata_lock);
        return ERROR_INVALID_OPERATION;
    }
    
    // Shift remaining users
    for (int i = index; i < meta->access_count - 1; i++) {
        meta->access_list[i] = meta->access_list[i + 1];
    }
    meta->access_count--;
    
    save_metadata(fm);
    pthread_mutex_unlock(&fm->metadata_lock);
    return SUCCESS;
}

int file_manager_has_write_access(file_manager_t* fm, const char* filename, const char* username) {
    pthread_mutex_lock(&fm->metadata_lock);
    
    file_metadata_t* meta = find_file_metadata(fm, filename);
    if (!meta) {
        pthread_mutex_unlock(&fm->metadata_lock);
        return 0;
    }
    
    // Check if user is owner
    if (strcmp(meta->owner, username) == 0) {
        pthread_mutex_unlock(&fm->metadata_lock);
        return 1;
    }
    
    // Check access list
    for (int i = 0; i < meta->access_count; i++) {
        if (strcmp(meta->access_list[i].username, username) == 0) {
            int result = meta->access_list[i].write_access;
            pthread_mutex_unlock(&fm->metadata_lock);
            return result;
        }
    }
    
    pthread_mutex_unlock(&fm->metadata_lock);
    return 0;
}

int file_manager_list_files(file_manager_t* fm, char* buffer, size_t buffer_size) {
    pthread_mutex_lock(&fm->metadata_lock);
    
    buffer[0] = '\0';
    for (int i = 0; i < fm->file_count; i++) {
        size_t current_len = strlen(buffer);
        size_t filename_len = strlen(fm->files[i].filename);
        
        if (current_len + filename_len + 2 < buffer_size) {
            if (i > 0) {
                strcat(buffer, "|");
            }
            strcat(buffer, fm->files[i].filename);
        }
    }
    
    pthread_mutex_unlock(&fm->metadata_lock);
    return fm->file_count;
}

int file_manager_has_read_access(file_manager_t* fm, const char* filename, const char* username) {
    pthread_mutex_lock(&fm->metadata_lock);
    
    file_metadata_t* meta = find_file_metadata(fm, filename);
    if (!meta) {
        pthread_mutex_unlock(&fm->metadata_lock);
        return 0;
    }
    
    // Check if user is owner
    if (strcmp(meta->owner, username) == 0) {
        pthread_mutex_unlock(&fm->metadata_lock);
        return 1;
    }
    
    // Check access list
    for (int i = 0; i < meta->access_count; i++) {
        if (strcmp(meta->access_list[i].username, username) == 0) {
            int result = meta->access_list[i].read_access || meta->access_list[i].write_access;
            pthread_mutex_unlock(&fm->metadata_lock);
            return result;
        }
    }
    
    pthread_mutex_unlock(&fm->metadata_lock);
    return 0;
}
#include "../include/locking.h"
#include <pthread.h>

typedef struct lock_entry_t {
    char filename[MAX_FILENAME_LEN];
    int sentence_index;
    pthread_mutex_t lock;
    int is_locked;
    struct lock_entry_t* next;
} lock_entry_t;

struct sentence_lock_t {
    lock_entry_t* entries;
    pthread_mutex_t table_lock;
};


sentence_lock_t* sentence_lock_create() {
    sentence_lock_t* sl = malloc(sizeof(sentence_lock_t));
    if (!sl) return NULL;

    sl->entries = NULL;
    pthread_mutex_init(&sl->table_lock, NULL);

    return sl;
}

void sentence_lock_destroy(sentence_lock_t* sl) {
    if (!sl) return;

    lock_entry_t* current = sl->entries;
    while (current) {
        lock_entry_t* next = current->next;
        pthread_mutex_destroy(&current->lock);
        free(current);
        current = next;
    }

    pthread_mutex_destroy(&sl->table_lock);
    free(sl);
}

lock_entry_t* find_or_create_lock(sentence_lock_t* sl, const char* filename, int sentence_index) {
    lock_entry_t* current = sl->entries;
    lock_entry_t* prev = NULL;

    while (current) {
        if (strcmp(current->filename, filename) == 0 && current->sentence_index == sentence_index) return current;

        prev = current;
        current = current->next;
    }

    lock_entry_t* new_entry = malloc(sizeof(lock_entry_t));
    if(!new_entry) return NULL;

    strncpy(new_entry->filename, filename, MAX_FILENAME_LEN - 1);
    new_entry->sentence_index = sentence_index;
    new_entry->is_locked = 0;
    new_entry->next = NULL;
    pthread_mutex_init(&new_entry->lock, NULL);

    if (prev) prev->next = new_entry;
    else sl->entries = new_entry;

    return new_entry;
}

int sentence_lock_acquire(sentence_lock_t* sl, const char* filename, int sentence_index) {
    pthread_mutex_lock(&sl->table_lock);

    lock_entry_t* entry = find_or_create_lock(sl, filename, sentence_index);
    if (!entry) {
        pthread_mutex_unlock(&sl->table_lock);
        return ERROR_SYSTEM;
    }

    int result = pthread_mutex_trylock(&entry->lock);
    if (result == 0) entry->is_locked = 1;

    pthread_mutex_unlock(&sl->table_lock);
    return (result == 0) ? SUCCESS : ERROR_LOCKED;
}

void sentence_lock_release(sentence_lock_t* sl, const char* filename, int sentence_index) {
    pthread_mutex_lock(&sl->table_lock);

    lock_entry_t* current = sl->entries;
    while(current) {
        if (strcmp(current->filename, filename) == 0 && current->sentence_index == sentence_index) {
            current->is_locked = 0;
            pthread_mutex_unlock(&current->lock);
            break;
        }
        current = current->next;
    }
    pthread_mutex_unlock(&sl->table_lock);
}
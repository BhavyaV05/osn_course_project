#ifndef LOCKING_H
#define LOCKING_H

#include "common.h"

typedef struct sentence_lock_t sentence_lock_t;

sentence_lock_t* sentence_lock_create();
void sentence_lock_destroy(sentence_lock_t* sl);
int sentence_lock_acquire(sentence_lock_t* sl, const char* filename, int sentence_index);
void sentence_lock_release(sentence_lock_t* sl, const char* filename, int sentence_index);
int sentence_lock_is_locked(sentence_lock_t* sl, const char* filename, int sentence_index);

#endif
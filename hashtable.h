/**
 *
 * hashtable.h - A headeronly simple hashtable implementation in C
 *
 * The best way to use this library especially if you're planning on
 * using to create multiple hashtable with the same key and value type
 * is to have a macro like this
 *
 * #define INIT_TABLE() (Hashtable){ .hashkeyfn = hashkeyfn, .iskeyequalfn = iskeyequalfn }
 *
 */
#ifndef HASHTABLE_H_
#define HASHTABLE_H_

#include <stdint.h>
#include <stdbool.h>

typedef uint64_t ht_size_t;
typedef int64_t  ht_ssize_t;

#ifndef HASHTABLE_INIT_CAP
#define HASHTABLE_INIT_CAP 32
#endif

#if !defined(HT_MALLOC) && !defined(HT_FREE)
#include <stdlib.h>
#define HT_MALLOC malloc
#define HT_FREE   free
#endif
#if !defined(HT_MALLOC) || !defined(HT_FREE)
#error "Please define both HT_MALLOC and HT_FREE macros"
#endif
#ifndef HT_ASSERT
#include <assert.h>
#define HT_ASSERT assert
#endif

typedef enum HashtableEntryState {
    HT_ENTRY_UNUSED = 0,
    HT_ENTRY_REMOVED,
    HT_ENTRY_OCCUPIED
} HashtableEntryState;

typedef struct HashtableEntry {
    void *key;
    void *value;
    HashtableEntryState state;
} HashtableEntry;

typedef struct Hashtable {
    HashtableEntry *items;
    ht_size_t count;
    ht_size_t capacity;

    ht_size_t (*keyhashfn)(void *key);
    bool      (*keyequalfn)(void *a, void *b);
} Hashtable;

void hashtable_reset(Hashtable *T);
void hashtable_set(Hashtable *T, void *key, void *value);
ht_ssize_t hashtable_geti(Hashtable *T, void *key);
void hashtable_remove(Hashtable *T, void *key);

#endif // HASHTABLE_H_

#ifdef HASHTABLE_IMPLEMENTATION
#include <string.h>

void hashtable_reset(Hashtable *T)
{
    for(ht_size_t i = 0; i < T->capacity; ++i) {
        T->items[i].state = HT_ENTRY_UNUSED;
        T->items[i].key   = NULL;
        T->items[i].value = NULL;
    }
    T->count = 0;
}
#include <stdio.h>

void hashtable_set(Hashtable *T, void *key, void *value)
{
    if(!T->items) {
        T->capacity = HASHTABLE_INIT_CAP;
        T->items    = (void*)HT_MALLOC(T->capacity * sizeof(*T->items));
        memset(T->items, 0, T->capacity * sizeof(*T->items));
        T->count    = 0;
    }

    // Upsizing 
    if(T->count >= T->capacity * 0.7) {
        HashtableEntry *old  = T->items;
        size_t old_capacity = T->capacity;
        while(T->count >= T->capacity * 0.7) T->capacity *= 2;
        T->items = (void*)HT_MALLOC(T->capacity * sizeof(*T->items));
        T->count = 0;
        memset(T->items, 0, T->capacity * sizeof(*T->items));
        for(size_t i = 0; i < old_capacity; ++i) {
            if(old[i].state == HT_ENTRY_OCCUPIED) hashtable_set(T, old[i].key, old[i].value);
        }
        HT_FREE(old);
    }

    uint64_t hash = T->keyhashfn(key);
    uint64_t begin = hash % T->capacity;
    uint64_t slot = begin;

    // Linear addressing
    for(;;) {
        HashtableEntry *entry = &T->items[slot];
        if(entry->state == HT_ENTRY_UNUSED || entry->state == HT_ENTRY_REMOVED) {
            entry->key   = key;
            entry->value = value;
            entry->state = HT_ENTRY_OCCUPIED;
            T->count += 1;
            return;
        } 
        if(entry->state == HT_ENTRY_OCCUPIED && T->keyequalfn(entry->key, key)) {
            entry->value = value;
            return;
        }
        slot = (slot + 1) % T->capacity;
        HT_ASSERT(slot != begin);
    }
}

ht_ssize_t hashtable_geti(Hashtable *T, void *key)
{
    if(T->capacity == 0) return -1;

    uint64_t hash = T->keyhashfn(key);
    uint64_t begin = hash % T->capacity;
    uint64_t slot  = begin;
    for(;;) {
        HashtableEntry *entry = &T->items[slot];
        if(entry->state == HT_ENTRY_UNUSED) 
            return -1;
        if(entry->state == HT_ENTRY_OCCUPIED && T->keyequalfn(entry->key, key)) 
            return slot;
        slot = (slot + 1) % T->capacity;
        if(slot == begin) break;
    }
    return -1;
}

void hashtable_remove(Hashtable *T, void *key)
{
    int64_t index = hashtable_geti(T, key);
    if(index < 0) return;
    HashtableEntry *entry = &T->items[index];
    entry->key   = 0;
    entry->value = 0;
    entry->state = HT_ENTRY_REMOVED;
    T->count -= 1;
    return;
}
#endif

/*
 * Concurrent Mark-and-Sweep Garbage Collector
 *
 * Same algorithm as mark-sweep, but collection runs in a dedicated GC thread.
 * When the mutator triggers GC (e.g. at allocation over threshold), it signals
 * the GC thread and blocks until the thread finishes mark and sweep.
 */

#ifndef GC_H
#define GC_H

#include <stddef.h>
#include <stdbool.h>

#define MAX_ROOTS 64

typedef enum {
    OBJ_INT,
    OBJ_PAIR
} ObjectType;

typedef struct Object {
    struct Object* next;
    bool marked;
    ObjectType type;
    union {
        int value;
        struct { struct Object* head; struct Object* tail; } pair;
    } data;
} Object;

typedef struct Heap Heap;

struct Heap {
    Object* objects;
    int num_objects;
    int max_objects;
    Object* roots[MAX_ROOTS];
    int num_roots;
    /* Concurrent GC: lock and GC thread state (opaque in header) */
    void* gc_mutex;
    void* gc_cond_request;
    void* gc_cond_done;
    void* gc_thread;
    volatile int gc_requested;
    volatile int gc_shutdown;
};

Heap* heap_create(int max_objects);
void heap_destroy(Heap* heap);
Object* heap_alloc(Heap* heap, ObjectType type);
void heap_add_root(Heap* heap, Object* obj);
void heap_remove_root(Heap* heap, Object* obj);
void heap_collect(Heap* heap);

Object* new_int(Heap* heap, int value);
Object* new_pair(Heap* heap, Object* head, Object* tail);

#endif /* GC_H */

/*
 * Copying / Generational Garbage Collector
 *
 * Uses a semi-space (from-space / to-space) for the nursery with Cheney's
 * copying algorithm. Surviving objects are promoted to the old generation,
 * which uses a simple mark-sweep collector.
 *
 * Key ideas:
 * - Copying: Move live objects to a fresh space; eliminates fragmentation
 * - Generational: Young objects die fast; collect nursery often, old rarely
 */

#ifndef GC_H
#define GC_H

#include <stddef.h>
#include <stdbool.h>

#define MAX_ROOTS 64
#define NURSERY_SIZE (1 << 14)   /* 16KB nursery */
#define OLD_GEN_MAX_OBJECTS 256  /* Old generation object limit */

typedef enum {
    OBJ_INT,
    OBJ_PAIR
} ObjectType;

typedef struct Object Object;

struct Object {
    Object* next;
    bool marked;
    bool in_old_gen;  /* true if promoted to old generation */
    ObjectType type;
    union {
        int value;
        struct { Object* head; Object* tail; } pair;
    } data;
};

/* Nursery: semi-space with bump pointer allocation */
typedef struct {
    char* from_space;
    char* to_space;
    size_t size;
    char* alloc_ptr;   /* Bump pointer in from_space */
    char* alloc_limit;
} Nursery;

/* Old generation: mark-sweep for promoted objects */
typedef struct {
    Object* objects;
    int num_objects;
    int max_objects;
} OldGen;

typedef struct {
    Nursery nursery;
    OldGen old_gen;
    Object* roots[MAX_ROOTS];
    int num_roots;
} Heap;

Heap* heap_create(void);
void heap_destroy(Heap* heap);
Object* heap_alloc(Heap* heap, ObjectType type);
void heap_add_root(Heap* heap, Object* obj);
void heap_remove_root(Heap* heap, Object* obj);
void heap_collect(Heap* heap);

Object* new_int(Heap* heap, int value);
Object* new_pair(Heap* heap, Object* head, Object* tail);

#endif /* GC_H */

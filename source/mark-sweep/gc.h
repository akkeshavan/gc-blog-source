/*
 * Mark-and-Sweep Garbage Collector
 * 
 * A simple, non-compacting stop-the-world GC.
 * Objects are marked as live during the mark phase,
 * then unmarked objects are reclaimed during the sweep phase.
 */

#ifndef GC_H
#define GC_H

#include <stddef.h>
#include <stdbool.h>

/* Maximum number of roots (stack slots, globals) we can track */
#define MAX_ROOTS 64

/* Object types for our minimal object model */
typedef enum {
    OBJ_INT,
    OBJ_PAIR   /* A pair of (obj*, obj*) - represents references */
} ObjectType;

/*
 * Object header - every allocated object has this.
 * - marked: set during mark phase, indicates object is reachable
 * - type: discriminator for the object's payload
 */
typedef struct Object {
    struct Object* next;   /* For linking in the heap's object list */
    bool marked;
    ObjectType type;
    union {
        int value;                    /* OBJ_INT */
        struct { struct Object* head; struct Object* tail; } pair;  /* OBJ_PAIR */
    } data;
} Object;

/*
 * The heap: owns all allocated objects.
 * - objects: linked list of every object we've ever allocated
 * - num_objects: count for stats
 * - max_objects: trigger GC when we exceed this (simulates heap pressure)
 */
typedef struct {
    Object* objects;
    int num_objects;
    int max_objects;
    Object* roots[MAX_ROOTS];
    int num_roots;
} Heap;

/* Create a fresh heap. max_objects triggers GC when exceeded. */
Heap* heap_create(int max_objects);

/* Destroy heap and free all memory */
void heap_destroy(Heap* heap);

/* Allocate a new object. May trigger GC. Returns NULL on OOM. */
Object* heap_alloc(Heap* heap, ObjectType type);

/* Register a root - a pointer the mutator holds that we must trace */
void heap_add_root(Heap* heap, Object* obj);

/* Remove a root (e.g., when a local goes out of scope) */
void heap_remove_root(Heap* heap, Object* obj);

/* Run garbage collection: mark all reachable objects, sweep the rest */
void heap_collect(Heap* heap);

/* Convenience: allocate an integer object */
Object* new_int(Heap* heap, int value);

/* Convenience: allocate a pair (head, tail) */
Object* new_pair(Heap* heap, Object* head, Object* tail);

#endif /* GC_H */

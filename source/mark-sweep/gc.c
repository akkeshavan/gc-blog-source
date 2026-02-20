/*
 * Mark-and-Sweep Garbage Collector - Implementation
 */

#include "gc.h"
#include <stdlib.h>
#include <stdio.h>

/* Forward declaration - mark_phase needs to traverse object graph */
static void mark_object(Object* obj);
static void mark_phase(Heap* heap);
static void sweep_phase(Heap* heap);

Heap* heap_create(int max_objects) {
    Heap* h = (Heap*)malloc(sizeof(Heap));
    if (!h) return NULL;
    h->objects = NULL;
    h->num_objects = 0;
    h->max_objects = max_objects;
    h->num_roots = 0;
    return h;
}

void heap_destroy(Heap* heap) {
    /* Free all objects (in a real GC, we'd just free the heap block) */
    Object* curr = heap->objects;
    while (curr) {
        Object* next = curr->next;
        free(curr);
        curr = next;
    }
    free(heap);
}

/*
 * Mark phase: Starting from each root, recursively mark every reachable object.
 * This is a depth-first traversal of the object graph.
 */
static void mark_object(Object* obj) {
    if (!obj || obj->marked) return;
    obj->marked = true;

    if (obj->type == OBJ_PAIR) {
        mark_object(obj->data.pair.head);
        mark_object(obj->data.pair.tail);
    }
}

static void mark_phase(Heap* heap) {
    for (int i = 0; i < heap->num_roots; i++) {
        mark_object(heap->roots[i]);
    }
}

/*
 * Sweep phase: Walk the list of all objects. Unmarked objects are dead;
 * free them and unlink from the list. Marked objects are kept; clear their
 * marked bit for the next collection.
 */
static void sweep_phase(Heap* heap) {
    Object** curr = &heap->objects;
    while (*curr) {
        if (!(*curr)->marked) {
            Object* unreached = *curr;
            *curr = unreached->next;
            free(unreached);
            heap->num_objects--;
        } else {
            (*curr)->marked = false;
            curr = &(*curr)->next;
        }
    }
}

void heap_collect(Heap* heap) {
    mark_phase(heap);
    sweep_phase(heap);
}

void heap_add_root(Heap* heap, Object* obj) {
    if (heap->num_roots >= MAX_ROOTS) {
        fprintf(stderr, "Too many roots!\n");
        return;
    }
    heap->roots[heap->num_roots++] = obj;
}

void heap_remove_root(Heap* heap, Object* obj) {
    for (int i = 0; i < heap->num_roots; i++) {
        if (heap->roots[i] == obj) {
            heap->roots[i] = heap->roots[--heap->num_roots];
            return;
        }
    }
}

/*
 * Allocate a new object. If we're at capacity, run GC first.
 * After GC, if still at capacity, we're out of memory.
 */
Object* heap_alloc(Heap* heap, ObjectType type) {
    if (heap->num_objects >= heap->max_objects) {
        heap_collect(heap);
    }
    if (heap->num_objects >= heap->max_objects) {
        return NULL; /* Out of memory */
    }

    Object* obj = (Object*)malloc(sizeof(Object));
    if (!obj) return NULL;

    obj->marked = false;
    obj->type = type;
    obj->next = heap->objects;
    heap->objects = obj;
    heap->num_objects++;
    return obj;
}

Object* new_int(Heap* heap, int value) {
    Object* obj = heap_alloc(heap, OBJ_INT);
    if (obj) obj->data.value = value;
    return obj;
}

Object* new_pair(Heap* heap, Object* head, Object* tail) {
    Object* obj = heap_alloc(heap, OBJ_PAIR);
    if (obj) {
        obj->data.pair.head = head;
        obj->data.pair.tail = tail;
    }
    return obj;
}

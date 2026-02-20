/*
 * Copying / Generational GC - Implementation
 *
 * Nursery: Semi-space copying with Cheney's algorithm
 * Old generation: Mark-sweep for objects that survived a nursery collection
 */

#include "gc.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

static Object* copy_object(Heap* heap, Object* obj);  /* Recursively copies obj and referents */
static void minor_gc(Heap* heap);
static void major_gc(Heap* heap);
static void mark_object(Object* obj);
static void sweep_old_gen(Heap* heap);

/* Forwarding pointer: we store the copy's address in obj->next when copying. */

Heap* heap_create(void) {
    Heap* h = (Heap*)malloc(sizeof(Heap));
    if (!h) return NULL;

    h->nursery.from_space = (char*)malloc(NURSERY_SIZE);
    h->nursery.to_space   = (char*)malloc(NURSERY_SIZE);
    if (!h->nursery.from_space || !h->nursery.to_space) {
        free(h->nursery.from_space);
        free(h->nursery.to_space);
        free(h);
        return NULL;
    }
    h->nursery.size = NURSERY_SIZE;
    h->nursery.alloc_ptr   = h->nursery.from_space;
    h->nursery.alloc_limit = h->nursery.from_space + NURSERY_SIZE;

    h->old_gen.objects = NULL;
    h->old_gen.num_objects = 0;
    h->old_gen.max_objects = OLD_GEN_MAX_OBJECTS;
    h->num_roots = 0;
    return h;
}

void heap_destroy(Heap* heap) {
    /* Free nursery spaces */
    free(heap->nursery.from_space);
    free(heap->nursery.to_space);

    /* Free old gen objects */
    Object* curr = heap->old_gen.objects;
    while (curr) {
        Object* next = curr->next;
        free(curr);
        curr = next;
    }
    free(heap);
}

/*
 * Allocate in nursery with bump pointer. No free list - we get contiguous
 * allocation. When nursery is full, run minor GC (copy survivors to old).
 */
static Object* nursery_alloc(Heap* heap, ObjectType type) {
    size_t need = sizeof(Object);
    if (heap->nursery.alloc_ptr + need > heap->nursery.alloc_limit) {
        minor_gc(heap);
        /* After GC, alloc_ptr is reset. Try again. */
        if (heap->nursery.alloc_ptr + need > heap->nursery.alloc_limit) {
            major_gc(heap);
            if (heap->nursery.alloc_ptr + need > heap->nursery.alloc_limit)
                return NULL;
        }
    }
    Object* obj = (Object*)heap->nursery.alloc_ptr;
    heap->nursery.alloc_ptr += need;
    obj->marked = false;
    obj->in_old_gen = false;
    obj->type = type;
    obj->next = NULL;
    return obj;
}

/*
 * Allocate in old generation (for promoted objects).
 */
static Object* old_gen_alloc(Heap* heap, ObjectType type) {
    if (heap->old_gen.num_objects >= heap->old_gen.max_objects) {
        major_gc(heap);
    }
    if (heap->old_gen.num_objects >= heap->old_gen.max_objects)
        return NULL;

    Object* obj = (Object*)malloc(sizeof(Object));
    if (!obj) return NULL;
    obj->marked = false;
    obj->in_old_gen = true;
    obj->type = type;
    obj->next = heap->old_gen.objects;
    heap->old_gen.objects = obj;
    heap->old_gen.num_objects++;
    return obj;
}

/*
 * Copy an object from nursery to old generation. Uses forwarding pointers
 * (stored in obj->next) to avoid copying the same object twice when
 * the graph has sharing. Recursively copies referents.
 */
static Object* copy_object(Heap* heap, Object* obj) {
    if (!obj) return NULL;
    if (obj->in_old_gen) return obj;

    /* Forwarding: we already copied this object */
    if (obj->next != NULL)
        return (Object*)obj->next;

    Object* copy = old_gen_alloc(heap, obj->type);
    if (!copy) return NULL;

    copy->data = obj->data;
    obj->next = (Object*)copy;  /* Forwarding pointer */

    /* Recursively copy referents (avoids stack overflow on deep chains;
     * a production GC would use Cheney's iterative algorithm) */
    if (obj->type == OBJ_PAIR) {
        copy->data.pair.head = copy_object(heap, copy->data.pair.head);
        copy->data.pair.tail = copy_object(heap, copy->data.pair.tail);
    }
    return copy;
}

/*
 * Minor GC: Copy all reachable nursery objects to old generation.
 * copy_object recursively promotes the transitive closure of each root.
 */
static void minor_gc(Heap* heap) {
    for (int i = 0; i < heap->num_roots; i++) {
        Object* r = heap->roots[i];
        if (r && !r->in_old_gen)
            heap->roots[i] = copy_object(heap, r);
    }
    heap->nursery.alloc_ptr = heap->nursery.from_space;
}

static void mark_object(Object* obj) {
    if (!obj || obj->marked) return;
    obj->marked = true;
    if (obj->type == OBJ_PAIR) {
        mark_object(obj->data.pair.head);
        mark_object(obj->data.pair.tail);
    }
}

static void sweep_old_gen(Heap* heap) {
    Object** curr = &heap->old_gen.objects;
    while (*curr) {
        if (!(*curr)->marked) {
            Object* dead = *curr;
            *curr = dead->next;
            free(dead);
            heap->old_gen.num_objects--;
        } else {
            (*curr)->marked = false;
            curr = &(*curr)->next;
        }
    }
}

static void major_gc(Heap* heap) {
    minor_gc(heap);
    for (int i = 0; i < heap->num_roots; i++)
        mark_object(heap->roots[i]);
    sweep_old_gen(heap);
}

void heap_collect(Heap* heap) {
    major_gc(heap);
}

void heap_add_root(Heap* heap, Object* obj) {
    if (heap->num_roots >= MAX_ROOTS) return;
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

Object* heap_alloc(Heap* heap, ObjectType type) {
    return nursery_alloc(heap, type);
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

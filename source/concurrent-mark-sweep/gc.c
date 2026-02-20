/*
 * Concurrent Mark-and-Sweep GC - Implementation
 *
 * A dedicated GC thread waits for collection requests. When the mutator
 * triggers GC (e.g. in heap_alloc when over threshold), it signals the
 * GC thread and blocks. The GC thread runs mark_phase and sweep_phase,
 * then signals the mutator to continue.
 */

#define _POSIX_C_SOURCE 200809L
#include "gc.h"
#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>

static void mark_object(Object* obj);
static void mark_phase(Heap* heap);
static void sweep_phase(Heap* heap);
static void* gc_thread_fn(void* arg);

Heap* heap_create(int max_objects) {
    Heap* h = (Heap*)malloc(sizeof(Heap));
    if (!h) return NULL;
    h->objects = NULL;
    h->num_objects = 0;
    h->max_objects = max_objects;
    h->num_roots = 0;
    h->gc_requested = 0;
    h->gc_shutdown = 0;

    h->gc_mutex = malloc(sizeof(pthread_mutex_t));
    h->gc_cond_request = malloc(sizeof(pthread_cond_t));
    h->gc_cond_done = malloc(sizeof(pthread_cond_t));
    if (!h->gc_mutex || !h->gc_cond_request || !h->gc_cond_done) {
        free(h->gc_mutex);
        free(h->gc_cond_request);
        free(h->gc_cond_done);
        free(h);
        return NULL;
    }
    pthread_mutex_init((pthread_mutex_t*)h->gc_mutex, NULL);
    pthread_cond_init((pthread_cond_t*)h->gc_cond_request, NULL);
    pthread_cond_init((pthread_cond_t*)h->gc_cond_done, NULL);

    h->gc_thread = malloc(sizeof(pthread_t));
    if (!h->gc_thread) {
        pthread_mutex_destroy((pthread_mutex_t*)h->gc_mutex);
        pthread_cond_destroy((pthread_cond_t*)h->gc_cond_request);
        pthread_cond_destroy((pthread_cond_t*)h->gc_cond_done);
        free(h->gc_mutex);
        free(h->gc_cond_request);
        free(h->gc_cond_done);
        free(h);
        return NULL;
    }
    if (pthread_create((pthread_t*)h->gc_thread, NULL, gc_thread_fn, h) != 0) {
        free(h->gc_thread);
        pthread_mutex_destroy((pthread_mutex_t*)h->gc_mutex);
        pthread_cond_destroy((pthread_cond_t*)h->gc_cond_request);
        pthread_cond_destroy((pthread_cond_t*)h->gc_cond_done);
        free(h->gc_mutex);
        free(h->gc_cond_request);
        free(h->gc_cond_done);
        free(h);
        return NULL;
    }
    return h;
}

void heap_destroy(Heap* heap) {
    pthread_mutex_lock((pthread_mutex_t*)heap->gc_mutex);
    heap->gc_shutdown = 1;
    pthread_cond_signal((pthread_cond_t*)heap->gc_cond_request);
    pthread_mutex_unlock((pthread_mutex_t*)heap->gc_mutex);

    pthread_join(*(pthread_t*)heap->gc_thread, NULL);

    pthread_mutex_lock((pthread_mutex_t*)heap->gc_mutex);
    Object* curr = heap->objects;
    while (curr) {
        Object* next = curr->next;
        free(curr);
        curr = next;
    }
    pthread_mutex_unlock((pthread_mutex_t*)heap->gc_mutex);

    pthread_mutex_destroy((pthread_mutex_t*)heap->gc_mutex);
    pthread_cond_destroy((pthread_cond_t*)heap->gc_cond_request);
    pthread_cond_destroy((pthread_cond_t*)heap->gc_cond_done);
    free(heap->gc_mutex);
    free(heap->gc_cond_request);
    free(heap->gc_cond_done);
    free(heap->gc_thread);
    free(heap);
}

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

static void* gc_thread_fn(void* arg) {
    Heap* heap = (Heap*)arg;
    pthread_mutex_t* mutex = (pthread_mutex_t*)heap->gc_mutex;
    pthread_cond_t* cond_req = (pthread_cond_t*)heap->gc_cond_request;
    pthread_cond_t* cond_done = (pthread_cond_t*)heap->gc_cond_done;

    for (;;) {
        pthread_mutex_lock(mutex);
        while (!heap->gc_requested && !heap->gc_shutdown) {
            pthread_cond_wait(cond_req, mutex);
        }
        if (heap->gc_shutdown) {
            pthread_mutex_unlock(mutex);
            return NULL;
        }
        mark_phase(heap);
        sweep_phase(heap);
        heap->gc_requested = 0;
        pthread_cond_signal(cond_done);
        pthread_mutex_unlock(mutex);
    }
}

static void request_gc(Heap* heap) {
    pthread_mutex_t* mutex = (pthread_mutex_t*)heap->gc_mutex;
    pthread_cond_t* cond_req = (pthread_cond_t*)heap->gc_cond_request;
    pthread_cond_t* cond_done = (pthread_cond_t*)heap->gc_cond_done;

    pthread_mutex_lock(mutex);
    heap->gc_requested = 1;
    pthread_cond_signal(cond_req);
    while (heap->gc_requested) {
        pthread_cond_wait(cond_done, mutex);
    }
    pthread_mutex_unlock(mutex);
}

void heap_collect(Heap* heap) {
    request_gc(heap);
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

Object* heap_alloc(Heap* heap, ObjectType type) {
    pthread_mutex_t* mutex = (pthread_mutex_t*)heap->gc_mutex;
    pthread_mutex_lock(mutex);
    if (heap->num_objects >= heap->max_objects) {
        pthread_mutex_unlock(mutex);
        request_gc(heap);
        pthread_mutex_lock(mutex);
    }
    if (heap->num_objects >= heap->max_objects) {
        pthread_mutex_unlock(mutex);
        return NULL;
    }

    Object* obj = (Object*)malloc(sizeof(Object));
    if (!obj) {
        pthread_mutex_unlock(mutex);
        return NULL;
    }
    obj->marked = false;
    obj->type = type;
    obj->next = heap->objects;
    heap->objects = obj;
    heap->num_objects++;
    pthread_mutex_unlock(mutex);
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

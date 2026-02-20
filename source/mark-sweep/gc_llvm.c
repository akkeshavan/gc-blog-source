/*
 * Mark-and-Sweep GC: LLVM Runtime API implementation.
 * Maps the generic gc_* functions to our heap_* / gc_* implementation.
 */

#include "gc.h"
#include "../../include/gc_llvm.h"

gc_heap_t gc_create(int max_objects) {
    if (max_objects <= 0) max_objects = 256;
    return (gc_heap_t)heap_create(max_objects);
}

void gc_destroy(gc_heap_t heap) {
    heap_destroy((Heap*)heap);
}

gc_object_t gc_alloc(gc_heap_t heap, gc_obj_type_t type) {
    ObjectType t = (type == GC_OBJ_PAIR) ? OBJ_PAIR : OBJ_INT;
    return (gc_object_t)heap_alloc((Heap*)heap, t);
}

void gc_add_root(gc_heap_t heap, gc_object_t obj) {
    heap_add_root((Heap*)heap, (Object*)obj);
}

void gc_remove_root(gc_heap_t heap, gc_object_t obj) {
    heap_remove_root((Heap*)heap, (Object*)obj);
}

void gc_collect(gc_heap_t heap) {
    heap_collect((Heap*)heap);
}

gc_object_t gc_new_int(gc_heap_t heap, int value) {
    return (gc_object_t)new_int((Heap*)heap, value);
}

gc_object_t gc_new_pair(gc_heap_t heap, gc_object_t head, gc_object_t tail) {
    return (gc_object_t)new_pair((Heap*)heap, (Object*)head, (Object*)tail);
}

/*
 * GC Runtime API for LLVM Integration
 *
 * This header defines the contract between LLVM-compiled code and the
 * garbage collector runtime. A language frontend targeting LLVM would
 * emit calls to these functions. Link your LLVM output with the
 * appropriate GC library (libgc_mark_sweep.a or libgc_copying.a).
 *
 * Integration with LLVM:
 *   1. Compile your program to LLVM IR: clang -S -emit-llvm program.c -o program.ll
 *   2. Compile IR to object: llc program.ll -o program.o  (or use clang -c)
 *   3. Link with GC runtime: clang program.o -L./source/mark-sweep -lgc_mark_sweep -o program
 *
 * For statepoint/stack-map based precise GC, you would additionally use
 * LLVM's gc.statepoint intrinsic and a custom GC plugin. This API uses
 * explicit root registration (simpler, suitable for many use cases).
 */

#ifndef GC_LLVM_H
#define GC_LLVM_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Opaque heap handle. Implementation-specific; cast to Heap* when using
 * the concrete GC headers (gc.h from mark-sweep or copying-generational).
 */
typedef void* gc_heap_t;

/*
 * Opaque object reference. In our implementation this is Object*.
 */
typedef void* gc_object_t;

/*
 * Object type tag for allocation. Must match ObjectType in gc.h.
 */
typedef enum {
    GC_OBJ_INT  = 0,
    GC_OBJ_PAIR = 1
} gc_obj_type_t;

/* Create heap. max_objects: 0 = use default (mark-sweep); ignored for copying GC. */
gc_heap_t gc_create(int max_objects);

/* Destroy heap and reclaim all memory */
void gc_destroy(gc_heap_t heap);

/* Allocate object. Returns NULL on OOM. */
gc_object_t gc_alloc(gc_heap_t heap, gc_obj_type_t type);

/* Register root for tracing. Call when a reference enters a root (e.g. local var). */
void gc_add_root(gc_heap_t heap, gc_object_t obj);

/* Unregister root. Call when reference leaves scope. */
void gc_remove_root(gc_heap_t heap, gc_object_t obj);

/* Run garbage collection */
void gc_collect(gc_heap_t heap);

/* Convenience: allocate integer object */
gc_object_t gc_new_int(gc_heap_t heap, int value);

/* Convenience: allocate pair (head, tail) */
gc_object_t gc_new_pair(gc_heap_t heap, gc_object_t head, gc_object_t tail);

#ifdef __cplusplus
}
#endif

#endif /* GC_LLVM_H */

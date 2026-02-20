/*
 * Example: Using the GC runtime with LLVM-compiled code
 *
 * This simulates what a language frontend would emit when targeting LLVM.
 * The program uses the gc_* API; the same C can be compiled to LLVM IR
 * and linked with our GC runtime.
 *
 * Build with Mark-and-Sweep:
 *   make -C ../source/mark-sweep
 *   clang -I../include -c llvm_integration.c -o llvm_integration.o
 *   clang llvm_integration.o -L../source/mark-sweep -lgc_mark_sweep -o llvm_integration_ms
 *
 * Build with Copying GC:
 *   make -C ../source/copying-generational
 *   clang llvm_integration.o -L../source/copying-generational -lgc_copying -o llvm_integration_cg
 */

#include "gc_llvm.h"
#include <stdio.h>
#include <assert.h>

/* Access Object fields - our gc.h uses Object* with data.pair etc.
   For the opaque API we need helpers or we cast. This example uses the
   opaque API and only checks we can allocate/collect. */
typedef struct { void* head; void* tail; } pair_fields;

static void test_with_api(gc_heap_t heap) {
    gc_object_t a = gc_new_int(heap, 42);
    gc_object_t b = gc_new_int(heap, 100);
    assert(a && b);

    gc_object_t p = gc_new_pair(heap, a, b);
    assert(p);

    gc_add_root(heap, p);
    gc_collect(heap);
    /* p and its children are still live */
    gc_remove_root(heap, p);

    /* Orphan allocation - will be collected */
    (void)gc_new_pair(heap, gc_new_int(heap, 1), gc_new_int(heap, 2));
    gc_collect(heap);

    printf("LLVM integration test OK\n");
}

int main(void) {
    gc_heap_t heap = gc_create(64);
    if (!heap) {
        fprintf(stderr, "gc_create failed\n");
        return 1;
    }
    test_with_api(heap);
    gc_destroy(heap);
    return 0;
}

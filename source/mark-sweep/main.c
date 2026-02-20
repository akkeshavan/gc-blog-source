/*
 * Test program for the Mark-and-Sweep GC.
 *
 * Build: make
 * Run:   ./gc_test
 *
 * This creates a small object graph, triggers GC, and verifies
 * that reachable objects are kept and unreachable ones are collected.
 */

#include "gc.h"
#include <stdio.h>
#include <assert.h>

static void test_basic_allocation(Heap* heap) {
    printf("Test 1: Basic allocation\n");
    Object* a = new_int(heap, 42);
    Object* b = new_int(heap, 100);
    assert(a && b);
    assert(a->type == OBJ_INT && a->data.value == 42);
    assert(b->type == OBJ_INT && b->data.value == 100);
    printf("  OK: Allocated two integers\n");
}

static void test_pair_and_roots(Heap* heap) {
    printf("Test 2: Pairs and roots\n");
    Object* a = new_int(heap, 1);
    Object* b = new_int(heap, 2);
    Object* p = new_pair(heap, a, b);
    assert(p && p->data.pair.head == a && p->data.pair.tail == b);

    heap_add_root(heap, p);
    heap_collect(heap);
    /* All three should still exist - p is a root, a and b are reachable from p */
    assert(p->type == OBJ_PAIR);
    assert(p->data.pair.head->data.value == 1);
    assert(p->data.pair.tail->data.value == 2);
    printf("  OK: Pair and referenced objects preserved after GC\n");
    heap_remove_root(heap, p);
}

static void test_reclamation(Heap* heap) {
    printf("Test 3: Reclamation of unreachable objects\n");
    int before = heap->num_objects;
    (void)new_pair(heap, new_int(heap, 99), new_int(heap, 88)); /* orphan: NOT a root */
    heap_collect(heap);
    int after = heap->num_objects;
    /* We should have collected the orphan pair and its two ints */
    assert(after < before);
    printf("  OK: Collected %d unreachable objects\n", before - after);
}

static void test_nested_structure(Heap* heap) {
    printf("Test 4: Nested pairs (list-like structure)\n");
    Object* last = new_int(heap, 3);
    Object* mid  = new_pair(heap, new_int(heap, 2), last);
    Object* list = new_pair(heap, new_int(heap, 1), mid);

    heap_add_root(heap, list);
    heap_collect(heap);

    /* Traverse: list -> (1, (2, 3)) */
    assert(list->data.pair.head->data.value == 1);
    assert(list->data.pair.tail->data.pair.head->data.value == 2);
    assert(list->data.pair.tail->data.pair.tail->data.value == 3);
    printf("  OK: Nested structure preserved\n");
    heap_remove_root(heap, list);
}

int main(void) {
    /* Small heap to force GC to run frequently */
    Heap* heap = heap_create(8);
    if (!heap) {
        fprintf(stderr, "Failed to create heap\n");
        return 1;
    }

    printf("\n--- Mark-and-Sweep GC Tests ---\n\n");
    test_basic_allocation(heap);
    test_pair_and_roots(heap);
    test_reclamation(heap);
    test_nested_structure(heap);

    heap_destroy(heap);
    printf("\nAll tests passed!\n");
    return 0;
}

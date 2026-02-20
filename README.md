# GC Blog: Building Garbage Collectors

This repository contains three garbage collector implementations in C, designed to be integrable with the LLVM runtime.

## Blog Series

The multipart blog explains how all three GCs work, with embedded source and step-by-step explanations. Start here: [posts/README.md](posts/README.md)

## GC Implementations

| Directory | Type | Description |
|-----------|------|-------------|
| `source/mark-sweep/` | Mark-and-Sweep | Simple stop-the-world GC: mark reachable objects, sweep unmarked |
| `source/copying-generational/` | Copying / Generational | Nursery with bump allocation, promotion to mark-sweep old generation |
| `source/concurrent-mark-sweep/` | Concurrent Mark-and-Sweep | Same algorithm with a dedicated GC thread (requires pthreads) |

## Build & Test

```bash
# Build all three GCs
make

# Run tests
make test
```

## LLVM Runtime Integration

All three GCs implement the `gc_llvm.h` API, allowing them to be linked with LLVM-compiled code.

### Linking with your program

**Using Mark-and-Sweep:**
```bash
clang -Iinclude -c your_program.c -o your_program.o
clang your_program.o -Lsource/mark-sweep -lgc_mark_sweep -o your_program
```

**Using Copying/Generational:**
```bash
clang your_program.o -Lsource/copying-generational -lgc_copying -o your_program
```

**Using Concurrent Mark-and-Sweep:**
```bash
clang your_program.o -Lsource/concurrent-mark-sweep -lgc_concurrent -o your_program -pthread
```

### API (see `include/gc_llvm.h`)

- `gc_create(max_objects)` / `gc_destroy(heap)`
- `gc_alloc(heap, type)` / `gc_new_int` / `gc_new_pair`
- `gc_add_root` / `gc_remove_root`
- `gc_collect(heap)`

### Example

```bash
make llvm-example
./examples/llvm_integration_ms         # Mark-and-Sweep
./examples/llvm_integration_cg         # Copying/Generational
./examples/llvm_integration_concurrent # Concurrent Mark-and-Sweep
```

## Integration with LLVM

1. **Explicit roots**: Your compiler emits calls to `gc_add_root` / `gc_remove_root` at scope entry/exit.
2. **Compile to IR**: `clang -S -emit-llvm your_program.c -o your_program.ll`
3. **Link runtime**: Link the resulting object with `-lgc_mark_sweep`, `-lgc_copying`, or `-lgc_concurrent` (and `-pthread` for concurrent).

For precise GC with stack maps, you would use LLVM's `gc.statepoint` intrinsic and a custom GC plugin; this implementation uses explicit root registration.

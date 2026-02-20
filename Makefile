# Top-level Makefile for GC Blog
# Builds all three GC implementations and LLVM integration example

.PHONY: all clean test llvm-example

all:
	$(MAKE) -C source/mark-sweep
	$(MAKE) -C source/copying-generational
	$(MAKE) -C source/concurrent-mark-sweep

clean:
	$(MAKE) -C source/mark-sweep clean
	$(MAKE) -C source/copying-generational clean
	$(MAKE) -C source/concurrent-mark-sweep clean
	rm -f examples/llvm_integration.o examples/llvm_integration_ms examples/llvm_integration_cg examples/llvm_integration_concurrent

test: all
	$(MAKE) -C source/mark-sweep test
	$(MAKE) -C source/copying-generational test
	$(MAKE) -C source/concurrent-mark-sweep test

# Build LLVM integration example (links with any GC runtime)
llvm-example: all
	$(CC) -Iinclude -c examples/llvm_integration.c -o examples/llvm_integration.o
	$(CC) examples/llvm_integration.o -Lsource/mark-sweep -lgc_mark_sweep -o examples/llvm_integration_ms
	$(CC) examples/llvm_integration.o -Lsource/copying-generational -lgc_copying -o examples/llvm_integration_cg
	$(CC) examples/llvm_integration.o -Lsource/concurrent-mark-sweep -lgc_concurrent -o examples/llvm_integration_concurrent -pthread
	@echo "Run: ./examples/llvm_integration_ms  or  ./examples/llvm_integration_cg  or  ./examples/llvm_integration_concurrent"

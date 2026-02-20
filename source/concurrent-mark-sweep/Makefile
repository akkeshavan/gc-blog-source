# Concurrent Mark-and-Sweep GC
# Builds: gc_test (standalone), libgc_concurrent.a (for LLVM linking)
# Requires: pthreads

CC = gcc
CFLAGS = -Wall -Wextra -g -std=c11 -D_POSIX_C_SOURCE=200809L -I../../include -pthread

TARGET = gc_test
LIB = libgc_concurrent.a
LIB_OBJS = gc.o gc_llvm.o

all: $(TARGET) $(LIB)

$(TARGET): main.o gc.o
	$(CC) $(CFLAGS) -o $@ main.o gc.o -pthread

$(LIB): $(LIB_OBJS)
	ar rcs $@ $(LIB_OBJS)
	ranlib $@

%.o: %.c gc.h
	$(CC) $(CFLAGS) -c -o $@ $<

gc_llvm.o: gc_llvm.c gc.h
	$(CC) $(CFLAGS) -c -o $@ gc_llvm.c

clean:
	rm -f *.o $(TARGET) $(LIB)

test: $(TARGET)
	./$(TARGET)

.PHONY: all clean test

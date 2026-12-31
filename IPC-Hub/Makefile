CC = gcc
CPPFLAGS = -Iinclude
CFLAGS = -std=c11 -O2 -g -Wall -Wextra -Wpedantic -Werror
SOURCES := $(wildcard src/*.c)
TARGET := bin/ipc_hub

.PHONY: all run test dashboard clean
all: $(TARGET)
$(TARGET): $(SOURCES) include/ipc.h
	mkdir -p bin
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) -o $(TARGET)
run: $(TARGET)
	./$(TARGET) all
test: $(TARGET)
	python3 tests/test_ipc.py
dashboard:
	python3 -m http.server 8000 --bind 127.0.0.1 --directory dashboard
clean:
	rm -rf bin dashboard/activity.jsonl

CC = gcc
CFLAGS = -Wall -Wextra -O2 -fPIC -Isrc
PREFIX = /usr/local

LIB_NAME = binary_formatter
BUILD_DIR = build

SRCS = $(wildcard src/*.c)
OBJS = $(patsubst src/%.c, $(BUILD_DIR)/%.o, $(SRCS))
HEADERS = $(wildcard src/*.h)

STATIC_LIB = $(BUILD_DIR)/lib$(LIB_NAME).a
SHARED_LIB = $(BUILD_DIR)/lib$(LIB_NAME).so

.PHONY: all static shared install uninstall clean

all: static shared

static: $(STATIC_LIB)

shared: $(SHARED_LIB)

$(STATIC_LIB): $(OBJS)
	ar rcs $@ $^

$(SHARED_LIB): $(OBJS)
	$(CC) -shared -o $@ $^

$(BUILD_DIR)/%.o: src/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

install: all
	install -d $(PREFIX)/include/$(LIB_NAME)
	install -d $(PREFIX)/lib
	install -m 644 $(HEADERS) $(PREFIX)/include/$(LIB_NAME)/
	install -m 644 $(STATIC_LIB) $(PREFIX)/lib/
	install -m 755 $(SHARED_LIB) $(PREFIX)/lib/
	ldconfig

uninstall:
	rm -rf $(PREFIX)/include/$(LIB_NAME)
	rm -f $(PREFIX)/lib/lib$(LIB_NAME).a
	rm -f $(PREFIX)/lib/lib$(LIB_NAME).so
	ldconfig

clean:
	rm -rf $(BUILD_DIR)

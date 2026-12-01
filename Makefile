CC ?= cc
CFLAGS ?= -O2
BUILD_DIR ?= build
PREFIX ?= /usr/local
BINDIR ?= $(PREFIX)/bin

COMMANDS = pwd ls stat find readlink tree df du file \
	mkdir rmdir cp mv rm ln touch chmod chown chgrp unlink truncate \
	basename dirname realpath mktemp install \
	cat head tail wc grep cut sort uniq tr printf tee paste join split \
	sed awk comm fold fmt nl cmp diff sha256sum base64 \
	env timeout xargs date sleep seq yes id whoami uname which
BINARIES = $(addprefix $(BUILD_DIR)/,$(COMMANDS))
HEADERS = $(wildcard src/*.h)

.PHONY: all install check
all: $(BINARIES)

$(BUILD_DIR):
	mkdir -p "$@"

$(BUILD_DIR)/%: src/%.c $(HEADERS) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=c17 -Wall -Wextra -Wpedantic \
		-D_POSIX_C_SOURCE=200809L -D_XOPEN_SOURCE=700 -D_FILE_OFFSET_BITS=64 \
		$(LDFLAGS) -o "$@" "$<" $(LDLIBS)

install: all
	install -d "$(DESTDIR)$(BINDIR)"
	install -m 0755 $(BINARIES) "$(DESTDIR)$(BINDIR)"

check: all
	python3 check.py "$(BUILD_DIR)"

# SPDX-License-Identifier: MIT
CC ?= cc
PKG_CONFIG ?= pkg-config
PREFIX ?= /usr
BINDIR ?= $(PREFIX)/bin
DATADIR ?= $(PREFIX)/share
LIBDIR ?= $(PREFIX)/lib
BUILD_DIR ?= build
VERSION := 0.2.0-alpha.4

BASE_CPPFLAGS = -D_FORTIFY_SOURCE=3 \
	-DSYNAPSE_SHORTCUTS_VERSION='"$(VERSION)"' \
	-DSYNAPSE_SHORTCUTS_DATA_DEFAULT='"$(DATADIR)/synapse-shortcuts/defaults.tsv"'
BASE_CFLAGS = -O2 -g -std=c17 -Wall -Wextra -Wpedantic -Werror \
	-fstack-protector-strong -fPIE -march=x86-64 -mtune=generic
BASE_LDFLAGS = -Wl,-z,relro,-z,now -pie
REPRO_FLAGS = -ffile-prefix-map=$(abspath $(BUILD_DIR))=build \
	-fdebug-prefix-map=$(abspath $(BUILD_DIR))=build \
	-fmacro-prefix-map=$(abspath $(BUILD_DIR))=build \
	-ffile-prefix-map=$(CURDIR)=. -fdebug-prefix-map=$(CURDIR)=. \
	-fmacro-prefix-map=$(CURDIR)=.

CORE_ROOT ?=
ifeq ($(strip $(CORE_ROOT)),)
CORE_CFLAGS = $(shell $(PKG_CONFIG) --cflags synapse-core)
CORE_LIBS = $(shell $(PKG_CONFIG) --libs synapse-core)
TEST_ENV =
else
CORE_CFLAGS = -I$(CORE_ROOT)$(PREFIX)/include
CORE_LIBS = -L$(CORE_ROOT)$(LIBDIR) -lsynapse-core
TEST_ENV = LD_LIBRARY_PATH=$(CORE_ROOT)$(LIBDIR)
endif

CPPFLAGS ?=
CFLAGS ?=
LDFLAGS ?=
LDLIBS ?=
TARGET = $(BUILD_DIR)/synapse-shortcuts
OBJECTS = $(BUILD_DIR)/synapse_shortcuts.o $(BUILD_DIR)/actions.o

.PHONY: all clean test install
all: $(TARGET)

$(BUILD_DIR):
	install -d -m 0755 "$@"

$(BUILD_DIR)/%.o: src/%.c | $(BUILD_DIR)
	$(CC) $(BASE_CPPFLAGS) $(CPPFLAGS) $(BASE_CFLAGS) $(CFLAGS) \
		$(REPRO_FLAGS) $(CORE_CFLAGS) -c -o "$@" "$<"

$(TARGET): $(OBJECTS)
	$(CC) -o "$@" $^ $(BASE_LDFLAGS) $(LDFLAGS) $(CORE_LIBS) $(LDLIBS)

test: $(TARGET)
	python3 -B tests/test_distribution.py
	$(TEST_ENV) ./tests/run.sh "$(abspath $(TARGET))"
	$(TEST_ENV) python3 -B tests/test_cli_locale.py "$(abspath $(TARGET))"

install: $(TARGET)
	install -D -m 0755 "$(TARGET)" "$(DESTDIR)$(BINDIR)/synapse-shortcuts"
	install -D -m 0644 data/defaults.tsv \
		"$(DESTDIR)$(DATADIR)/synapse-shortcuts/defaults.tsv"
	install -D -m 0644 README.md \
		"$(DESTDIR)$(DATADIR)/doc/synapse-shortcuts/README.md"
	install -D -m 0644 CHANGELOG.md \
		"$(DESTDIR)$(DATADIR)/doc/synapse-shortcuts/CHANGELOG.md"
	install -D -m 0644 docs/architecture.md \
		"$(DESTDIR)$(DATADIR)/doc/synapse-shortcuts/architecture.md"
	install -D -m 0644 docs/json-contracts.md \
		"$(DESTDIR)$(DATADIR)/doc/synapse-shortcuts/json-contracts.md"
	install -D -m 0644 LICENSE \
		"$(DESTDIR)$(DATADIR)/licenses/synapse-shortcuts/LICENSE"
	install -D -m 0644 docs/LICENSE-AUTHORITY.md \
		"$(DESTDIR)$(DATADIR)/doc/synapse-shortcuts/LICENSE-AUTHORITY.md"

clean:
	rm -rf "$(BUILD_DIR)"

CC      := gcc
CFLAGS  := -std=c11 -Wall -Wextra -O2 -Iinclude -D_POSIX_C_SOURCE=200809L
LDFLAGS := -lpthread

SRCDIR   := src
BUILDDIR := build
TARGET   := $(BUILDDIR)/sync

SRCS := $(wildcard $(SRCDIR)/*.c)
OBJS := $(patsubst $(SRCDIR)/%.c, $(BUILDDIR)/%.o, $(SRCS))

.PHONY: all clean run demo test

all: $(TARGET)

$(TARGET): $(OBJS) | $(BUILDDIR)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(BUILDDIR)/%.o: $(SRCDIR)/%.c | $(BUILDDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILDDIR):
	@mkdir -p $@

run: $(TARGET)
	./$(TARGET)

demo: $(TARGET)
	./$(TARGET) --all

test: $(TARGET)
	@echo "==> 同步演示(--all)"
	@./$(TARGET) --all > /tmp/sync_test.log 2>&1 \
	    && grep -q "一致 ✓" /tmp/sync_test.log \
	    && echo "OK: sync demo passed" \
	    || (echo "FAIL: see /tmp/sync_test.log"; exit 1)

clean:
	@rm -rf $(BUILDDIR)

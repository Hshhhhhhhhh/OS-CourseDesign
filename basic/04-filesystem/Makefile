CC      := gcc
CFLAGS  := -std=c11 -Wall -Wextra -O2 -Iinclude -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE
LDFLAGS :=

SRCDIR   := src
BUILDDIR := build
TARGET   := $(BUILDDIR)/myfs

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
	@rm -f /tmp/myfs_demo.img
	./$(TARGET) /tmp/myfs_demo.img --demo

test: $(TARGET)
	@echo "==> 文件系统演示(--demo)"
	@rm -f /tmp/myfs_test.img
	@./$(TARGET) /tmp/myfs_test.img --demo > /tmp/myfs_test.log 2>&1 \
	    && echo "OK: filesystem demo passed" \
	    || (echo "FAIL: see /tmp/myfs_test.log"; exit 1)

clean:
	@rm -rf $(BUILDDIR) disk.img

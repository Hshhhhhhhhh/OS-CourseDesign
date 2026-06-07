CC      := gcc
CFLAGS  := -std=c11 -Wall -Wextra -O2 -Iinclude
LDFLAGS := -lm

SRCDIR   := src
BUILDDIR := build
TARGET   := $(BUILDDIR)/bench

SRCS := $(wildcard $(SRCDIR)/*.c)
OBJS := $(patsubst $(SRCDIR)/%.c, $(BUILDDIR)/%.o, $(SRCS))

.PHONY: all clean run demo test plot

all: $(TARGET)

$(TARGET): $(OBJS) | $(BUILDDIR)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(BUILDDIR)/%.o: $(SRCDIR)/%.c | $(BUILDDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILDDIR):
	@mkdir -p $@

run: $(TARGET)
	@mkdir -p results
	./$(TARGET) --csv results/results.csv --seed 42 --n 16

demo: run plot

plot: results/results.csv
	@python3 plots/plot_results.py results/results.csv --outdir results

results/results.csv: $(TARGET)
	@mkdir -p results
	./$(TARGET) --csv results/results.csv --seed 42 --n 16

test: $(TARGET)
	@mkdir -p results
	@./$(TARGET) --csv /tmp/adv_test.csv --seed 1 --n 8 > /tmp/adv_test.log 2>&1 \
	    && grep -q "^FCFS\|^RR\|^MLFQ\|^CFS\|^EDF" /tmp/adv_test.csv \
	    && echo "OK: advanced bench passed" \
	    || (echo "FAIL: see /tmp/adv_test.log"; exit 1)

clean:
	@rm -rf $(BUILDDIR)

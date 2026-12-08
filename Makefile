SEAL_DIR = deps/seal
SEAL     = $(SEAL_DIR)/seal

CC     ?= gcc
CFLAGS  = -O2 -Wall -Wextra -fPIC -I$(SEAL_DIR)/src

all: $(SEAL) termio.so

$(SEAL):
	$(MAKE) -C $(SEAL_DIR)

SRCS = $(wildcard src/*.c)

termio.so: $(SRCS) $(wildcard src/*.h)
	$(CC) $(CFLAGS) -shared $(SRCS) -o $@

EX ?= 00
run: all
	$(SEAL) $(wildcard examples/$(EX)_*.seal)

top: all
	$(SEAL) apps/sealtop/sealtop.seal

fm: all
	$(SEAL) apps/sealfm/sealfm.seal

test: all
	$(SEAL) examples/00_hello.seal
	$(SEAL) tests/keys.seal < tests/keys.in | diff -u tests/keys.expected -
	$(SEAL) tests/utf8.seal | diff -u tests/utf8.expected -
	$(SEAL) tests/wide.seal | diff -u tests/wide.expected -
	$(SEAL) tests/widget.seal | diff -u tests/widget.expected -
	$(SEAL) tests/layout.seal | diff -u tests/layout.expected -
	$(SEAL) tests/focus.seal | diff -u tests/focus.expected -
	$(SEAL) tests/input.seal | diff -u tests/input.expected -
	$(SEAL) tests/mouse.seal | diff -u tests/mouse.expected -
	$(SEAL) tests/pixels.seal | diff -u tests/pixels.expected -
	$(SEAL) tests/dots.seal | diff -u tests/dots.expected -
	$(SEAL) tests/chart.seal | diff -u tests/chart.expected -
	$(SEAL) tests/table.seal | diff -u tests/table.expected -
	$(SEAL) tests/sort.seal | diff -u tests/sort.expected -
	$(SEAL) tests/textarea.seal | diff -u tests/textarea.expected -
	$(SEAL) tests/syntax.seal | diff -u tests/syntax.expected -
	$(SEAL) tests/palette.seal | diff -u tests/palette.expected -
	$(SEAL) tests/color.seal | diff -u tests/color.expected -
	$(SEAL) tests/anim.seal | diff -u tests/anim.expected -
	@echo ok

clean:
	rm -f termio.so

distclean: clean
	$(MAKE) -C $(SEAL_DIR) clean

.PHONY: all run top fm test clean distclean

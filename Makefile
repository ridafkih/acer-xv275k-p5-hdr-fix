CFLAGS := -std=c17 -O2 -Wall -Wextra -Werror
LDFLAGS := -framework IOKit -framework CoreFoundation -framework CoreGraphics

build/unband: $(wildcard src/*.c src/*.h)
	mkdir -p build
	$(CC) $(CFLAGS) $(filter %.c,$^) $(LDFLAGS) -o $@

.PHONY: clean
clean:
	rm -rf build

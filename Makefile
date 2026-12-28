CFLAGS := -std=c17 -O2 -Wall -Wextra -Werror
LDFLAGS := -framework IOKit -framework CoreFoundation -framework CoreGraphics
LABEL := dev.rida.unband
BINARY := $(HOME)/.local/bin/unband
PLIST := $(HOME)/Library/LaunchAgents/$(LABEL).plist
LOG := $(HOME)/Library/Logs/unband.log
DOMAIN := gui/$(shell id -u)

build/unband: $(wildcard src/*.c src/*.h)
	mkdir -p build
	$(CC) $(CFLAGS) $(filter %.c,$^) $(LDFLAGS) -o $@

.PHONY: install uninstall clean
install: build/unband
	mkdir -p $(dir $(BINARY)) $(dir $(PLIST))
	-launchctl bootout --wait $(DOMAIN)/$(LABEL) 2>/dev/null
	install -m 755 build/unband $(BINARY)
	sed -e 's|@BINARY@|$(BINARY)|' -e 's|@LOG@|$(LOG)|g' launchd/$(LABEL).plist > $(PLIST)
	launchctl bootstrap $(DOMAIN) $(PLIST)

uninstall:
	-launchctl bootout $(DOMAIN)/$(LABEL)
	rm -f $(PLIST) $(BINARY)

clean:
	rm -rf build

# ElfCacheLimit: cross-build with ppc-amigaos-gcc and the AmigaOS 4 SDK.
#   make          the program
#   make tests    the test programs
#   make lha      the release archive (needs lha)

CC      := ppc-amigaos-gcc
STRIP   := ppc-amigaos-strip
CFLAGS  := -mcrt=newlib -O2 -Wall -Wextra -Wno-pointer-sign
BUILD   := build
VERSION := 0.1
ARCHIVE := ElfCacheLimit-$(VERSION).lha

.PHONY: all tests lha clean

all: $(BUILD)/ElfCacheLimit

tests: $(BUILD)/cachetest $(BUILD)/bigprog

$(BUILD)/ElfCacheLimit: src/ElfCacheLimit.c src/elfcache.h Makefile
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -o $@ $<
	$(STRIP) $@

$(BUILD)/cachetest: tests/cachetest.c src/elfcache.h Makefile
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -o $@ $<

$(BUILD)/bigprog: tests/bigprog.c Makefile
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -o $@ $<
	$(STRIP) $@

lha: $(BUILD)/ElfCacheLimit
	rm -rf $(BUILD)/release $(BUILD)/$(ARCHIVE)
	mkdir -p $(BUILD)/release/ElfCacheLimit
	cp $(BUILD)/ElfCacheLimit README.md LICENSE $(BUILD)/release/ElfCacheLimit/
	cd $(BUILD)/release && lha -c ../$(ARCHIVE) ElfCacheLimit

clean:
	rm -rf $(BUILD)

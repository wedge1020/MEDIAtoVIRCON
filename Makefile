# MEDIAtoVIRCON: all-in-one media converter for Vircon32 (images -> VTEX, sounds -> VSND)
#
#   make            build bin/MEDIAtoVIRCON
#   make debug      build with -g and no optimization
#   make test       run the regression tests (tests/run_tests.sh; needs the ffmpeg
#                   program to make the more exotic inputs)
#   make install    install the program, the format-named aliases (PNGtoVTEX, WAVtoVSND, ...), man page and documents
#                   (default: ~/bin, ~/man and ~/share/doc/MEDIAtoVIRCON; PREFIX, DESTDIR,
#                   BINDIR, MANDIR and DOCDIR are honoured; DEST_LANG=en|es|fr)
#   make uninstall  remove what install put there
#   make sysinstall make install PREFIX=/usr/local (or the PREFIX you give)
#   make sysuninstall  the reverse
#   make mancheck   lint the man pages
#   make version    stamp the version of inc/MEDIAtoVIRCON.h everywhere it appears;
#                   VERSION=YYYYMMDD-status (or V=) writes that one first [VDATE=YYYY-MM-DD]
#   make archive    zip the sources to ../MEDIAtoVIRCON-project-YYYYMMDD.zip
#
# Requires: a C compiler, pkg-config and FFmpeg 5.1 or later (libavformat,
# libavcodec, libswscale, libswresample, libavutil).
# ALIASES= (empty) installs no <FMT>toVTEX / <FMT>toVSND aliases.

CC         ?= gcc
PKG_CONFIG ?= pkg-config
CFLAGS     ?= -O2
PROJ        = MEDIAtoVIRCON
SRC         = src
INC         = inc
BUILD       = build
PKGS        = libavformat libavcodec libswscale libswresample libavutil
OBJ         = $(addprefix $(BUILD)/,main.o formats.o util.o image.o sound.o)
HDRS        = $(wildcard $(INC)/*.h)
ALIASES    ?= PNGtoVTEX JPGtoVTEX JPEGtoVTEX GIFtoVTEX BMPtoVTEX TGAtoVTEX \
              WAVtoVSND MP3toVSND OGGtoVSND FLACtoVSND M4AtoVSND

PKG_CFLAGS  = $(shell $(PKG_CONFIG) --cflags $(PKGS))
PKG_LIBS    = $(shell $(PKG_CONFIG) --libs $(PKGS)) -lm
override CFLAGS += -Wall -Wextra -std=gnu11 -I$(INC)
ifneq ($(filter MINGW% MSYS%,$(shell uname -s)),)
  EXE = .exe
  override LIBS += -lshell32
endif
BIN = bin/$(PROJ)$(EXE)

all: $(BIN)

debug: override CFLAGS += -g -O0 -DDEBUG
debug: all

deps:
	@$(PKG_CONFIG) --exists $(PKGS) || { echo "$(PROJ): missing development libraries:" >&2; \
	    $(PKG_CONFIG) --print-errors --exists $(PKGS); exit 1; }

$(BIN): $(OBJ)
	@mkdir -p bin
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(OBJ) $(PKG_LIBS) $(LIBS)

$(BUILD)/%.o: $(SRC)/%.c $(HDRS) | deps
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(PKG_CFLAGS) -c -o $@ $<

test: all
	@sh tests/run_tests.sh $(BIN)

mancheck:
	@sh tests/mancheck.sh $(ALLMAN)

# ---- installation ------------------------------------------------------------
ifdef PREFIX
  BINDIR ?= $(PREFIX)/bin
  MANDIR ?= $(PREFIX)/share/man
  DOCDIR ?= $(PREFIX)/share/doc/$(PROJ)
else
  BINDIR ?= $(HOME)/bin
  MANDIR ?= $(HOME)/man
  DOCDIR ?= $(HOME)/share/doc/$(PROJ)
endif
DEST_LANG ?= en
ifeq ($(filter $(DEST_LANG),en es fr),)
$(error DEST_LANG must be en, es or fr (got '$(DEST_LANG)'))
endif
ifeq ($(DEST_LANG),en)
  MANSRC = man/man1/$(PROJ).1
  README = README.md
else
  MANSRC = man/$(DEST_LANG)/man1/$(PROJ).1
  README = README.$(DEST_LANG).md
endif

install: all
	install -d $(DESTDIR)$(BINDIR) $(DESTDIR)$(MANDIR)/man1 $(DESTDIR)$(DOCDIR)
	install -m 755 $(BIN) $(DESTDIR)$(BINDIR)/
	@for a in $(ALIASES); do \
	    if [ -n "$(EXE)" ]; then cp -f $(BIN) "$(DESTDIR)$(BINDIR)/$${a}$(EXE)"; \
	    else ln -sf $(PROJ) "$(DESTDIR)$(BINDIR)/$${a}"; fi || exit 1; \
	done
	install -m 644 $(MANSRC) $(DESTDIR)$(MANDIR)/man1/$(PROJ).1
	install -m 644 $(README) $(DESTDIR)$(DOCDIR)/README.md
	install -m 644 CHANGES.md LICENSE $(DESTDIR)$(DOCDIR)/
	@echo "installed: $(DESTDIR)$(BINDIR)/$(PROJ)$(EXE) (aliases: $(ALIASES))"

uninstall:
	rm -f $(DESTDIR)$(BINDIR)/$(PROJ)$(EXE) $(foreach a,$(ALIASES),$(DESTDIR)$(BINDIR)/$(a)$(EXE))
	rm -f $(DESTDIR)$(MANDIR)/man1/$(PROJ).1
	rm -f $(addprefix $(DESTDIR)$(DOCDIR)/,README.md CHANGES.md LICENSE)
	-@rmdir $(DESTDIR)$(DOCDIR) 2>/dev/null; true

SYSPREFIX = $(if $(PREFIX),$(PREFIX),/usr/local)

sysinstall: all
	$(MAKE) install PREFIX=$(SYSPREFIX)

sysuninstall:
	$(MAKE) uninstall PREFIX=$(SYSPREFIX)

clean:
	@rm -rvf $(BUILD) bin .*.sw[op] *~ core *.zip *.patch ../$(PROJ)-project.zip ../$(PROJ)-project-[0-9]*.zip

# ---- version and archive -----------------------------------------------------
VERSION := $(shell sed -n 's/^\#define[[:space:]]*VERSION[[:space:]]*"\(.*\)".*/\1/p' $(INC)/$(PROJ).h | head -n 1)
ifeq ($(origin V),command line)
  VERSION := $(V)
endif
ARCHDATE := $(shell echo '$(VERSION)' | sed 's/^\([0-9]\{8\}\).*/\1/')
ARCHIVE  ?= ../$(PROJ)-project-$(ARCHDATE).zip
VDATE ?= $(shell date +%Y-%m-%d)
ALLMAN   = man/man1/$(PROJ).1 man/es/man1/$(PROJ).1 man/fr/man1/$(PROJ).1

version:
	@v='$(VERSION)'; \
	if [ -z "$$v" ]; then echo "make version: no version in $(INC)/$(PROJ).h" >&2; exit 1; fi; \
	case "$$v" in *[!A-Za-z0-9._+-]*) echo "make version: '$$v' is not a valid version" >&2; exit 1 ;; esac
	@f=$(INC)/$(PROJ).h; \
	sed 's/^\(#define  *VERSION  *\)"[^"]*"/\1"$(VERSION)"/' $$f > $$f.tmp && mv $$f.tmp $$f
	@for f in $(ALLMAN); do \
	    sed "s/^\(\.TH [^\"]*\)\"[^\"]*\" \"$(PROJ) [^\"]*\"/\1\"$(VDATE)\" \"$(PROJ) $(VERSION)\"/" $$f > $$f.tmp && mv $$f.tmp $$f; \
	done
	@echo "$(PROJ) $(VERSION)"
	@grep -n '^#define  *VERSION' $(INC)/$(PROJ).h; for f in $(ALLMAN); do grep -Hn '^\.TH' $$f; done

archive: clean
	@zip -r $(ARCHIVE) . -x '.git/*' 'build/*' 'build-cmake/*' 'bin/*' '*.zip' '*.patch'

.PHONY: all debug deps test mancheck install uninstall sysinstall sysuninstall clean version archive

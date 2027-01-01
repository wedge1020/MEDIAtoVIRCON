# MEDIAtoVIRCON: all-in-one media converter for Vircon32 (images -> VTEX, sounds -> VSND, music -> TONE/VSND/WAV/MP3, maps -> VMAP)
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
#   make version    stamp the version of inc/MEDIAtoVIRCON.h everywhere it appears (the header, the .TH line of the
#                   man pages, the version line of the three READMEs and of CHANGES.md);
#                   VERSION=YYYYMMDD-status (or V=) writes that one first [VDATE=YYYY-MM-DD]
#   make dist       pack what is built (run make first) into MEDIAtoVIRCON-<version>-<os>-<arch>.zip, laid out for
#                   unpacking into <Program Files>/Vircon32/v32tools (DISTZIP=name, DIST_OS=, DIST_ARCH=; needs zip)
#   make release-build   this system's release zip, in build/dist; make release-upload puts it into the release
#   make archive    zip the sources to ../MEDIAtoVIRCON-project-YYYYMMDD.zip
#
# Requires: a C compiler, pkg-config and FFmpeg 5.1 or later (libavformat,
# libavcodec, libswscale, libswresample, libavutil).
# ALIASES= (empty) installs no <FMT>toVTEX / <FMT>toVSND / MIDtoTONE aliases.

CC         ?= gcc
PKG_CONFIG ?= pkg-config
CFLAGS     ?= -O2
PROJ        = MEDIAtoVIRCON
SRC         = src
INC         = inc
BUILD       = build
PKGS        = libavformat libavcodec libswscale libswresample libavutil
OBJ         = $(addprefix $(BUILD)/,main.o formats.o util.o image.o sound.o tone.o mp3.o v32synth.o map.o tmx.o)
HDRS        = $(wildcard $(INC)/*.h)
ALIASES    ?= PNGtoVTEX JPGtoVTEX JPEGtoVTEX GIFtoVTEX BMPtoVTEX TGAtoVTEX \
              WAVtoVSND MP3toVSND OGGtoVSND FLACtoVSND M4AtoVSND \
              MIDtoTONE MIDtoVSND TONEtoVSND TONEtoWAV TONEtoMP3 \
              TMXtoVMAP

PKG_CFLAGS  = $(shell $(PKG_CONFIG) --cflags $(PKGS))
PKG_LIBS    = $(shell $(PKG_CONFIG) --libs $(PKGS)) -lm
override CFLAGS += -Wall -Wextra -std=gnu11 -I$(INC)
ifneq ($(or $(filter Windows_NT,$(OS)),$(filter MINGW% MSYS% CLANG% UCRT%,$(shell uname -s))),)
  EXE = .exe
  override LIBS += -lshell32
endif
BIN ?= bin/$(PROJ)$(EXE)

all: $(BIN)

debug: override CFLAGS += -g -O0 -DDEBUG
debug: all

deps:
	@$(PKG_CONFIG) --exists $(PKGS) || { echo "$(PROJ): missing development libraries:" >&2; \
	    $(PKG_CONFIG) --print-errors --exists $(PKGS); exit 1; }

$(BIN): $(OBJ)
	@mkdir -p $(dir $@)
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
	@rm -rvf $(BUILD) bin dist .*.sw[op] *~ core *.zip *.patch ../$(PROJ)-project.zip ../$(PROJ)-project-[0-9]*.zip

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
	@for f in README.md README.es.md README.fr.md; do \
	    [ -f "$$f" ] || continue; \
	    sed '/MEDIAtoVIRCON --version/s/`[0-9]\{8\}-[A-Za-z0-9._]*`/`$(VERSION)`/' "$$f" > "$$f.tmp" && mv "$$f.tmp" "$$f"; \
	done
	@sed '/^The version string/s/) is `[^`]*`/) is `$(VERSION)`/' CHANGES.md > CHANGES.md.tmp && mv CHANGES.md.tmp CHANGES.md
	@echo "$(PROJ) $(VERSION)"
	@grep -n '^#define  *VERSION' $(INC)/$(PROJ).h; for f in $(ALLMAN); do grep -Hn '^\.TH' $$f; done
	@grep -Hn 'MEDIAtoVIRCON --version' README.md README.es.md README.fr.md; grep -Hn '^The version string' CHANGES.md

# make release-build: this system's release zip, as the release workflow makes it, tried out; into build/dist. It builds a copy of the sources, so
# bin/ stays as it is. make release-upload: into that release on GitHub, with its checksum (needs gh). For when GitHub has no Mac, for example; on a
# Mac, MAC_ARCH=x86_64 or arm64 is the other kind. See scripts/release-build.sh and scripts/release-upload.sh
.PHONY: release-build release-upload keep-release
release-build:
	@MAKE="$(MAKE)" sh scripts/release-build.sh
release-upload:
	@sh scripts/release-upload.sh $(FILES)
# for make archive: this version's release zips go beside the archive, before `make clean` deletes them
keep-release: | $(filter release-build,$(MAKECMDGOALS))
	@for z in build/dist/MEDIAtoVIRCON-$(VERSION)-*.zip; do \
	    [ -f "$$z" ] || continue; n=$${z##*/}; \
	    cp -p "$$z" "../$$n.part" && mv -f "../$$n.part" "../$$n" || exit 1; echo "copied ../$$n"; \
	done

archive: keep-release
	@$(MAKE) --no-print-directory clean
	@zip -r $(ARCHIVE) . -x '.git/*' 'build/*' 'build-cmake/*' 'bin/*' 'dist/*' '*.zip' '*.patch'

# make dist [DIST_OS=linux DIST_ARCH=x86_64]: a release zip, laid out for unpacking into <Program Files>/Vircon32/v32tools
# (or /usr/local/Vircon32/v32tools), like the other v32 tools:
#     MEDIAtoVIRCON[.exe]       the program (stripped by the release workflow)
#     PNGtoVTEX, WAVtoVSND, ... the format-named aliases: symbolic links (copies of the program on Windows)
#     LICENSE
#     docs/MEDIAtoVIRCON/       README.md, README.es.md, README.fr.md, CHANGES.md
#     docs/MEDIAtoVIRCON/man/   man1/MEDIAtoVIRCON.1 and the Spanish and French pages in es/man1, fr/man1
# DISTKEEP=1 leaves the staging folder dist/ in place (for a host with no unzip to test the layout in).
# It packs what is built and does not build anything. The FFmpeg libraries are not in it: the program uses the system's.
DIST_OS   ?= $(shell uname -s | tr 'A-Z' 'a-z' | sed -e 's/^darwin$$/macos/' -e 's/^mingw.*/windows/' -e 's/^msys.*/windows/' -e 's/^ucrt.*/windows/' -e 's/^clang.*/windows/')
DIST_ARCH ?= $(shell uname -m | sed 's/^aarch64$$/arm64/;s/^amd64$$/x86_64/')
DISTZIP   ?= $(PROJ)-$(VERSION)-$(DIST_OS)-$(DIST_ARCH).zip

dist:
	@test -f $(BIN) || { echo "make dist: $(BIN) is not built (run make first)" >&2; exit 1; }
	@test -n "$(VERSION)" || { echo "make dist: no version in $(INC)/$(PROJ).h" >&2; exit 1; }
	rm -rf dist $(DISTZIP)
	mkdir -p dist/docs/$(PROJ)/man/man1 dist/docs/$(PROJ)/man/es/man1 dist/docs/$(PROJ)/man/fr/man1
	cp $(BIN) dist/
	@for a in $(ALIASES); do \
	    if [ -n "$(EXE)" ]; then cp $(BIN) "dist/$${a}$(EXE)"; else ln -s $(PROJ) "dist/$$a"; fi || exit 1; \
	done
	cp LICENSE dist/
	cp README.md README.es.md README.fr.md CHANGES.md dist/docs/$(PROJ)/
	cp man/man1/$(PROJ).1 dist/docs/$(PROJ)/man/man1/
	cp man/es/man1/$(PROJ).1 dist/docs/$(PROJ)/man/es/man1/
	cp man/fr/man1/$(PROJ).1 dist/docs/$(PROJ)/man/fr/man1/
	cd dist && zip -qry $(abspath $(DISTZIP)) .
	@if [ -z "$(DISTKEEP)" ]; then rm -rf dist; fi
	@echo "built $(DISTZIP)"

.PHONY: all debug deps test mancheck install uninstall sysinstall sysuninstall clean version dist archive

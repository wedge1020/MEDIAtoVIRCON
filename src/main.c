/* MEDIAtoVIRCON: the command line. */
#include <errno.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "MEDIAtoVIRCON.h"
#include "v32synth.h"
#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#endif

static void usage(void)
{
    puts("USAGE: " PROGNAME " [options] file...\n"
         "Converts images to Vircon32 textures (.vtex), sounds to Vircon32 sounds (.vsnd),\n"
         "and MIDI files to V32SYNTH tone files (.tone), which it can also play into sounds.\n"
         "Tiled maps (.tmx) become tile map files (.vmap), one for each tile layer.\n"
         "Options:\n"
         "  -h, --help           Displays this information\n"
         "  --version            Displays program and library versions\n"
         "  -o <file>            Output file (one input only); default: the input's name\n"
         "                       with the extension .vtex, .vsnd or .tone (maps: see below)\n"
         "  -f, --format <fmt>   Read the input as <fmt> instead of detecting it\n"
         "                       (\"auto\" detects); --png, --jpeg, --wav ... do the same\n"
         "  --list-formats       Lists the input formats\n"
         "  --identify           Only report each input's detected format\n"
         "  -v                   Displays additional information (verbose)\n"
         "Images:\n"
         "  -s <W>x<H>           Resize to exactly W by H pixels\n"
         "  --fit                Shrink, keeping proportions, anything over 1024x1024\n"
         "  --filter <f>         Resizing filter: lanczos (default) or point\n"
         "  --frame <n>          Frame of a GIF, ICO or animated WebP, from 0 (default 0)\n"
         "Sounds:\n"
         "  --bios               Enforce the BIOS sound limit: 1048576 samples\n"
         "  -r <rate>            Output sample rate, 1000-100000 Hz (default 44100,\n"
         "                       Vircon32's own); 0 keeps the input's rate\n"
         "Music (MIDI files, V32SYNTH .tone files):\n"
         "  -t, --to <type>      What to make: tone (MIDI only), vsnd, wav or mp3; default: the\n"
         "                       extension of -o, else tone from MIDI and vsnd from .tone\n"
         "  --grid <n>           MIDI notes snap to 1/n notes: 1, 2, 4, 8, 16 (default), 32, 64\n"
         "  --voices <n>         Most MIDI notes at once, 1-8 (default 8); more are dropped\n"
         "  --song <name>        Song or sfx to play into a sound (default: the first song)\n"
         "  --loops <n>          Passes of a looping song in a sound, 1-100 (default 1)\n"
         "  --fade <s>           Then fade a looping song out over <s> seconds of the loop,\n"
         "                       0-60 (default: 8 for mp3, else 0)\n"
         "  --peak <dB>|off      Bring the loudest sample to <dB> dBFS, -60 to 0\n"
         "                       (default: -1 for mp3, else off)\n"
         "  --title <text>       Title tag of an mp3 (default: the song's name)\n"
         "Maps (.tmx): LAYER.vmap for every tile layer, beside the map; -o <folder> puts them\n"
         "in that folder (as tiled2vircon does), -o <file>.vmap writes one layer.\n"
         "  --layer <name>       Only this layer\n"
         "Run under the name <FMT>toVTEX or <FMT>toVSND (PNGtoVTEX, WAVtoVSND, ...) the\n"
         "input is read as <FMT> unless -f says otherwise; MIDtoTONE, MIDtoVSND, TONEtoVSND,\n"
         "TONEtoWAV and TONEtoMP3 also choose what to make; TMXtoVMAP reads maps.");
}

static void version(void)
{
    char snd[128];
    sound_library_version(snd, sizeof snd);
    printf(PROGNAME " " VERSION "\nVircon32 media converter by Matthew Haas\n%s\n", snd);
}

static const char *kind_name(media_kind k)
{
    return k == KIND_IMAGE ? "image" : k == KIND_SOUND ? "sound" : k == KIND_MUSIC ? "music" : "map";
}

static void list_formats(void)
{
    for (size_t i = 0; i < nformats; i++)
        printf("  %-5s %-6s %-30s %s\n", formats[i].name, kind_name(formats[i].kind),
               formats[i].desc, formats[i].aliases);
}

static int number(const char *s, long lo, long hi, long *v)
{
    char *end;
    errno = 0;
    *v = strtol(s, &end, 10);
    return !errno && end != s && !*end && *v >= lo && *v <= hi;
}

static int decimal(const char *s, double lo, double hi, double *v)
{
    char *end;
    errno = 0;
    *v = strtod(s, &end);
    return !errno && end != s && !*end && isfinite(*v) && *v >= lo && *v <= hi;
}

/* pick the format of one input: as forced, else by content, else by extension */
static const media_format *choose(const char *path, const media_format *forced, int verbose)
{
    unsigned char head[32];
    FILE *f = open_utf8(path, "rb");
    if (!f) { diag("cannot open input file \"%s\": %s", path, strerror(errno)); return NULL; }
    size_t n = fread(head, 1, sizeof head, f);
    fclose(f);
    const media_format *content = format_by_content(head, n);
    const media_format *ext = format_by_extension(path);
    if (forced) {
        /* MP3 and AAC magic numbers are too weak to overrule an explicit choice */
        if (content && content != forced && strcmp(content->name, "mp3") && strcmp(content->name, "aac")) {
            diag("\"%s\" is not a %s file (it looks like %s; use -f %s or -f auto)",
                 path, forced->name, content->name, content->name);
            return NULL;
        }
        return forced;
    }
    const media_format *got = content ? content : ext;
    if (!got) {
        diag("cannot tell the format of \"%s\" (name it with -f; see --list-formats)", path);
        return NULL;
    }
    if (content && ext && content != ext)
        warning("\"%s\" holds %s data despite its extension", path, content->name);
    if (verbose) printf("\"%s\": %s (by %s)\n", path, got->name, content ? "content" : "extension");
    return got;
}

static char *output_name(const char *in, const char *ext)
{
    size_t len = strlen(in), stem = len;
    for (size_t i = len; i-- > 0; ) {
        if (in[i] == '/' || in[i] == '\\') break;
        if (in[i] == '.') {
            if (i && in[i - 1] != '/' && in[i - 1] != '\\') stem = i;
            break;
        }
    }
    char *out = malloc(stem + strlen(ext) + 1);
    if (out) {
        memcpy(out, in, stem);
        strcpy(out + stem, ext);
    }
    return out;
}

static int run(int argc, char **argv)
{
    options o = { .rate = V32_NATIVE_RATE, .grid = 16, .voices = V32S_MAX_CH, .loops = 1, .fade = -1 };
    music_target to = TO_DEFAULT;
    const media_format *forced = format_by_program(argv[0], &to);
    const char *output = NULL;
    int identify = 0, ninputs = 0, endopts = 0, sound_opt = 0, image_opt = 0, music_opt = 0;
    char **inputs = calloc((size_t)argc + 1, sizeof *inputs);
    if (!inputs) { diag("out of memory"); return 1; }

#define NEXT() (++i < argc ? argv[i] : (diag("missing argument after '%s'", a), exit(1), (char *)0))
    for (int i = 1; i < argc; i++) {
        const char *a = argv[i], *v;
        long num;
        if (endopts || a[0] != '-' || !a[1]) { inputs[ninputs++] = argv[i]; continue; }
        if (!strcmp(a, "--")) endopts = 1;
        else if (!strcmp(a, "-h") || !strcmp(a, "--help")) { usage(); free(inputs); return 0; }
        else if (!strcmp(a, "--version")) { version(); free(inputs); return 0; }
        else if (!strcmp(a, "--list-formats")) { list_formats(); free(inputs); return 0; }
        else if (!strcmp(a, "--identify")) identify = 1;
        else if (!strcmp(a, "-v")) o.verbose = 1;
        else if (!strcmp(a, "--fit")) o.fit = image_opt = 1;
        else if (!strcmp(a, "--bios")) o.bios = 1;      /* textures: same limit as ever */
        else if (!strcmp(a, "-o")) output = NEXT();
        else if (!strcmp(a, "-f") || !strcmp(a, "--format")) {
            v = NEXT();
            forced = format_by_name(v);
            if (!forced && strcmp(v, "auto")) { diag("unknown format '%s' (see --list-formats)", v); goto fail; }
        } else if (!strcmp(a, "-r")) {
            v = NEXT();
            if (!number(v, 0, 100000, &num) || (num && num < 1000)) {
                diag("bad output rate '%s' (0, or 1000-100000 Hz)", v); goto fail;
            }
            o.rate = (int)num;
            sound_opt = 1;
        } else if (!strcmp(a, "-s")) {
            int used = 0;
            v = NEXT();
            if (sscanf(v, "%dx%d%n", &o.width, &o.height, &used) != 2 || v[used]
                || o.width < 1 || o.height < 1 || o.width > V32_TEXTURE_SIDE || o.height > V32_TEXTURE_SIDE) {
                diag("bad size '%s' (WIDTHxHEIGHT, each 1-%d)", v, V32_TEXTURE_SIDE); goto fail;
            }
            image_opt = 1;
        } else if (!strcmp(a, "--filter")) {
            v = NEXT();
            if (!strcmp(v, "point")) o.point = 1;
            else if (!strcmp(v, "lanczos")) o.point = 0;
            else { diag("unknown filter '%s' (lanczos or point)", v); goto fail; }
            image_opt = 1;
        } else if (!strcmp(a, "--frame")) {
            v = NEXT();
            if (!number(v, 0, 1000000, &o.frame)) { diag("bad frame number '%s'", v); goto fail; }
            image_opt = 1;
        } else if (!strcmp(a, "-t") || !strcmp(a, "--to")) {
            v = NEXT();
            if (!strcmp(v, "tone")) to = TO_TONE;
            else if (!strcmp(v, "vsnd")) to = TO_VSND;
            else if (!strcmp(v, "wav")) to = TO_WAV;
            else if (!strcmp(v, "mp3")) to = TO_MP3;
            else { diag("unknown output type '%s' (tone, vsnd, wav or mp3)", v); goto fail; }
            music_opt = 1;
        } else if (!strcmp(a, "--grid")) {
            v = NEXT();
            if (!number(v, 1, 64, &num) || 64 % num) { diag("bad grid '%s' (1, 2, 4, 8, 16, 32 or 64)", v); goto fail; }
            o.grid = (int)num;
            music_opt = 1;
        } else if (!strcmp(a, "--voices")) {
            v = NEXT();
            if (!number(v, 1, V32S_MAX_CH, &num)) { diag("bad voice count '%s' (1-%d)", v, V32S_MAX_CH); goto fail; }
            o.voices = (int)num;
            music_opt = 1;
        } else if (!strcmp(a, "--loops")) {
            v = NEXT();
            if (!number(v, 1, 100, &num)) { diag("bad loop count '%s' (1-100)", v); goto fail; }
            o.loops = (int)num;
            music_opt = 1;
        } else if (!strcmp(a, "--fade")) {
            v = NEXT();
            if (!decimal(v, 0, 60, &o.fade)) { diag("bad fade '%s' (0-60 seconds)", v); goto fail; }
            music_opt = 1;
        } else if (!strcmp(a, "--peak")) {
            v = NEXT();
            if (!strcmp(v, "off")) o.peak_set = PEAK_OFF;
            else if (decimal(v, -60, 0, &o.peak)) o.peak_set = PEAK_AT;
            else { diag("bad peak '%s' (-60 to 0 dB, or off)", v); goto fail; }
            music_opt = 1;
        } else if (!strcmp(a, "--title")) {
            o.title = NEXT();
            music_opt = 1;
        } else if (!strcmp(a, "--layer")) {
            o.layer = NEXT();
        } else if (!strcmp(a, "--song")) {
            o.song = NEXT();
            if (!v32s_valid_name(o.song)) { diag("bad song name '%s' (letters, digits and _)", o.song); goto fail; }
            music_opt = 1;
        } else if (a[1] == '-' && format_by_name(a + 2)) forced = format_by_name(a + 2);
        else { diag("unrecognized command line option '%s'", a); goto fail; }
    }
    if (!ninputs) { diag("no input file"); goto fail; }
    if (output && ninputs > 1) {
        /* several maps may share an output folder; nothing else shares -o */
        int maps = is_folder(output);
        for (int i = 0; maps && i < ninputs; i++) {
            const media_format *f = forced ? forced : format_by_extension(inputs[i]);
            maps = f && f->kind == KIND_MAP;
        }
        if (!maps) { diag("-o can only be used with a single input file"); goto fail; }
    }

    int status = 0;
    for (int i = 0; i < ninputs; i++) {
        const media_format *f = choose(inputs[i], forced, o.verbose);
        if (!f) { status = 1; continue; }
        if (identify) {
            printf("%s: %s %s\n", inputs[i], f->name, kind_name(f->kind));
            continue;
        }
        if (f->kind == KIND_IMAGE && sound_opt) warning("\"%s\" is an image: -r ignored", inputs[i]);
        if (f->kind != KIND_IMAGE && image_opt) warning("\"%s\" is not an image: image options ignored", inputs[i]);
        if (f->kind != KIND_MUSIC && music_opt) warning("\"%s\" is not music: music options ignored", inputs[i]);
        if (f->kind == KIND_MUSIC && sound_opt) warning("\"%s\" is music: it plays at %d Hz, -r ignored",
                                                       inputs[i], V32_NATIVE_RATE);
        if (f->kind == KIND_MAP && sound_opt) warning("\"%s\" is a map: -r ignored", inputs[i]);
        if (f->kind != KIND_MAP && o.layer) warning("\"%s\" is not a map: --layer ignored", inputs[i]);
        if (f->kind == KIND_MAP) { status |= convert_map(inputs[i], output, &o); continue; }
        music_target t = to;
        if (f->kind == KIND_MUSIC && t == TO_DEFAULT && output) t = music_target_of(output);
        if (f->kind == KIND_MUSIC && t == TO_DEFAULT) t = strcmp(f->name, "mid") ? TO_VSND : TO_TONE;
        const char *ext = f->kind == KIND_IMAGE ? ".vtex" : f->kind == KIND_SOUND ? ".vsnd"
                        : music_target_extension(t);
        char *made = output ? NULL : output_name(inputs[i], ext);
        const char *out = output ? output : made;
        if (!out) { diag("out of memory"); status = 1; continue; }
        if (same_file(inputs[i], out)) { diag("output would overwrite the input \"%s\"", inputs[i]); status = 1; }
        else if (f->kind == KIND_MUSIC) status |= convert_music(inputs[i], out, t, f, &o);
        else if (f->kind == KIND_IMAGE) status |= convert_image(inputs[i], out, f, &o);
        else status |= convert_sound(inputs[i], out, f, &o);
        free(made);
    }
    free(inputs);
    return status;
fail:
    free(inputs);
    return 1;
}

int main(int argc, char **argv)
{
#ifdef _WIN32
    /* take the command line as UTF-8, whatever the console's code page is */
    int n = 0;
    wchar_t **w = CommandLineToArgvW(GetCommandLineW(), &n);
    if (w) {
        char **u = calloc((size_t)n + 1, sizeof *u);
        if (!u) return 1;
        for (int i = 0; i < n; i++) {
            int len = WideCharToMultiByte(CP_UTF8, 0, w[i], -1, NULL, 0, NULL, NULL);
            u[i] = malloc((size_t)len);
            if (!u[i]) return 1;
            WideCharToMultiByte(CP_UTF8, 0, w[i], -1, u[i], len, NULL, NULL);
        }
        LocalFree(w);
        return run(n, u);
    }
#endif
    return run(argc, argv);
}

/* Images, through FFmpeg's decoders.  Single pictures are read whole and handed
 * to the decoder as one packet (so a file name is never taken for a pattern or a
 * protocol); multi-picture files (GIF, ICO, animated WebP) go through a named
 * demuxer.  Orientation and resizing are done here. */
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/avstring.h>
#include <libavutil/imgutils.h>
#include <libavutil/pixdesc.h>
#include <libswscale/swscale.h>
#include "MEDIAtoVIRCON.h"

#define MAX_FILE    (512u * 1024 * 1024)
#define MAX_PIXELS  (1 << 28)          /* largest input picture decoded */

typedef struct { uint8_t *p; int w, h; } picture;       /* 8-bit RGBA */

static unsigned char *slurp(const char *path, size_t *size)
{
    FILE *f = open_utf8(path, "rb");
    unsigned char *d = NULL;
    size_t n = 0, cap = 0, got;
    if (!f) { diag("cannot open input file \"%s\": %s", path, strerror(errno)); return NULL; }
    do {
        if (n == cap) {
            cap = cap ? cap * 2 : 1 << 16;
            unsigned char *p = cap <= 2 * (size_t)MAX_FILE ? realloc(d, cap) : NULL;
            if (!p) { diag("\"%s\" is too large to read", path); goto fail; }
            d = p;
        }
        got = fread(d + n, 1, cap - n, f);
        n += got;
    } while (got);
    if (ferror(f)) { diag("cannot read \"%s\"", path); goto fail; }
    if (!n || n > MAX_FILE) { diag("\"%s\" is %s", path, n ? "too large to be an image" : "empty"); goto fail; }
    fclose(f);
    *size = n;
    return d;
fail:
    fclose(f);
    free(d);
    return NULL;
}

/* ---- decoding ------------------------------------------------------------- */

static AVCodecContext *open_decoder(const AVCodec *codec, const AVCodecParameters *par)
{
    AVCodecContext *c = codec ? avcodec_alloc_context3(codec) : NULL;
    if (!c) return NULL;
    if (par && avcodec_parameters_to_context(c, par) < 0) goto fail;
    c->max_pixels = MAX_PIXELS;
    c->err_recognition = AV_EF_CRCCHECK;
    if (codec->id == AV_CODEC_ID_PNG || codec->id == AV_CODEC_ID_MJPEG)
        c->err_recognition |= AV_EF_EXPLODE;     /* damaged pictures fail (TIFF's decoder
                                                    would also fail on harmless tags) */
    c->thread_count = 1;
    if (avcodec_open2(c, codec, NULL) >= 0) return c;
fail:
    avcodec_free_context(&c);
    return NULL;
}

static const char *pnm_decoder(const unsigned char *d, size_t n)
{
    if (n < 2 || d[0] != 'P') return NULL;
    switch (d[1]) {
    case '1': case '4': return "pbm";
    case '2': case '5': return "pgm";
    case '3': case '6': return "ppm";
    case '7':           return "pam";
    default:            return NULL;
    }
}

static int decode_single(const unsigned char *d, size_t n, const char *name, AVFrame *frame)
{
    const AVCodec *codec = name ? avcodec_find_decoder_by_name(name) : NULL;
    AVCodecContext *c = open_decoder(codec, NULL);
    AVPacket *pkt = av_packet_alloc();
    int err = AVERROR_DECODER_NOT_FOUND;
    if (!name) err = AVERROR_INVALIDDATA;
    if (c && pkt && (err = av_new_packet(pkt, (int)n)) >= 0) {
        memcpy(pkt->data, d, n);
        pkt->flags |= AV_PKT_FLAG_KEY;
        err = avcodec_send_packet(c, pkt);
        if (err >= 0) err = avcodec_send_packet(c, NULL);
        if (err >= 0) err = avcodec_receive_frame(c, frame);
        if (err == AVERROR_EOF) err = AVERROR_INVALIDDATA;
    }
    av_packet_free(&pkt);
    avcodec_free_context(&c);
    return err;
}

/* picture number `want` of a multi-picture file.  An ICO holds its pictures as
 * separate streams, an animation as successive frames of one stream. */
static int decode_multi(const char *path, const char *demuxer_name, int per_stream,
                        long want, AVFrame *frame, long *found)
{
    AVFormatContext *fc = NULL;
    AVCodecContext *c = NULL;
    AVDictionary *opts = NULL;
    AVPacket *pkt = av_packet_alloc();
    const AVInputFormat *demuxer = av_find_input_format(demuxer_name);
    char *url = av_asprintf("file:%s", path);
    int err, stream = per_stream ? (int)want : 0, done = 0, eof = 0;
    *found = 0;
    if (!demuxer) { err = AVERROR_DEMUXER_NOT_FOUND; goto out; }
    if (!pkt || !url) { err = AVERROR(ENOMEM); goto out; }
    av_dict_set(&opts, "protocol_whitelist", "file", 0);
    if ((err = avformat_open_input(&fc, url, demuxer, &opts)) < 0) goto out;
    if ((err = avformat_find_stream_info(fc, NULL)) < 0) goto out;
    if (per_stream) *found = fc->nb_streams;
    if (want >= INT_MAX || stream >= (int)fc->nb_streams) { err = AVERROR_EOF; goto out; }
    c = open_decoder(avcodec_find_decoder(fc->streams[stream]->codecpar->codec_id),
                     fc->streams[stream]->codecpar);
    if (!c) { err = AVERROR_DECODER_NOT_FOUND; goto out; }
    while (!done) {
        if (!eof) {
            err = av_read_frame(fc, pkt);
            if (err == AVERROR_EOF) eof = 1;
            else if (err < 0) goto out;
            else if (pkt->stream_index != stream) { av_packet_unref(pkt); continue; }
            err = avcodec_send_packet(c, eof ? NULL : pkt);
            av_packet_unref(pkt);
            if (err < 0 && err != AVERROR_EOF) goto out;
        }
        while (!done) {
            err = avcodec_receive_frame(c, frame);
            if (err == AVERROR(EAGAIN) && !eof) break;
            if (err < 0) goto out;                     /* AVERROR_EOF: ran out */
            if (per_stream || (*found)++ == want) done = 1;
            else av_frame_unref(frame);
        }
    }
    err = 0;
out:
    av_packet_free(&pkt);
    avcodec_free_context(&c);
    avformat_close_input(&fc);
    av_dict_free(&opts);
    av_free(url);
    return err;
}

/* ---- pixels --------------------------------------------------------------- */

/* Grey and RGB pictures deeper than 8 bits keep each sample's high bits, as
 * png2vircon does; everything else is converted by libswscale. */
static int to_rgba(const AVFrame *f, picture *out)
{
    const AVPixFmtDescriptor *desc = av_pix_fmt_desc_get(f->format);
    int w = f->width, h = f->height;
    if (!desc || w <= 0 || h <= 0) return AVERROR_INVALIDDATA;
    uint8_t *p = malloc((size_t)w * h * 4);
    if (!p) return AVERROR(ENOMEM);
    int rgb = desc->flags & AV_PIX_FMT_FLAG_RGB;
    int odd = desc->flags & (AV_PIX_FMT_FLAG_PAL | AV_PIX_FMT_FLAG_FLOAT | AV_PIX_FMT_FLAG_BITSTREAM);
    if (!odd && desc->comp[0].depth > 8 && (rgb || desc->nb_components <= 2)) {
        uint16_t *line = malloc((size_t)w * sizeof *line);
        if (!line) { free(p); return AVERROR(ENOMEM); }
        memset(p, 255, (size_t)w * h * 4);
        for (int y = 0; y < h; y++)
            for (int c = 0; c < desc->nb_components; c++) {
                av_read_image_line(line, (const uint8_t **)f->data, f->linesize,
                                   desc, 0, y, c, w, 0);
                int shift = desc->comp[c].depth - 8;
                uint8_t *row = p + (size_t)y * w * 4;
                for (int x = 0; x < w; x++) {
                    uint8_t v = line[x] >> shift;
                    if (rgb)         row[4 * x + c] = v;
                    else if (c == 0) row[4 * x] = row[4 * x + 1] = row[4 * x + 2] = v;
                    else             row[4 * x + 3] = v;
                }
            }
        free(line);
    } else {
        enum AVPixelFormat src = f->format;
        int full = f->color_range == AVCOL_RANGE_JPEG;
        switch (src) {                       /* the old "full range" spellings */
        case AV_PIX_FMT_YUVJ420P: src = AV_PIX_FMT_YUV420P; full = 1; break;
        case AV_PIX_FMT_YUVJ422P: src = AV_PIX_FMT_YUV422P; full = 1; break;
        case AV_PIX_FMT_YUVJ444P: src = AV_PIX_FMT_YUV444P; full = 1; break;
        case AV_PIX_FMT_YUVJ440P: src = AV_PIX_FMT_YUV440P; full = 1; break;
        case AV_PIX_FMT_YUVJ411P: src = AV_PIX_FMT_YUV411P; full = 1; break;
        default: break;
        }
        struct SwsContext *s = sws_getContext(w, h, src, w, h, AV_PIX_FMT_RGBA,
            SWS_BICUBIC | SWS_FULL_CHR_H_INT | SWS_FULL_CHR_H_INP | SWS_ACCURATE_RND,
            NULL, NULL, NULL);
        if (!s) { free(p); return AVERROR_PATCHWELCOME; }
        if (!rgb && !(desc->flags & AV_PIX_FMT_FLAG_PAL) && desc->nb_components >= 3) {
            const int *bt601 = sws_getCoefficients(SWS_CS_ITU601);
            sws_setColorspaceDetails(s, bt601, full, bt601, 1, 0, 1 << 16, 1 << 16);
        }
        uint8_t *dst[4] = { p };
        int stride[4] = { w * 4 };
        sws_scale(s, (const uint8_t *const *)f->data, f->linesize, 0, h, dst, stride);
        sws_freeContext(s);
    }
    out->p = p; out->w = w; out->h = h;
    return 0;
}

/* ---- camera orientation (EXIF tag 0x0112) --------------------------------- */

static uint32_t rd(const unsigned char *d, int bytes, int le)
{
    uint32_t v = 0;
    for (int i = 0; i < bytes; i++) v = v << 8 | d[le ? bytes - 1 - i : i];
    return v;
}

static int tiff_orientation(const unsigned char *d, size_t n)
{
    if (n < 8 || (memcmp(d, "II", 2) && memcmp(d, "MM", 2))) return 1;
    int le = d[0] == 'I';
    size_t ifd = rd(d + 4, 4, le);
    if (ifd > n - 2) return 1;
    unsigned count = rd(d + ifd, 2, le);
    for (unsigned i = 0; i < count; i++) {
        size_t e = ifd + 2 + 12 * (size_t)i;
        if (e + 12 > n) break;
        if (rd(d + e, 2, le) == 0x0112) {
            unsigned v = rd(d + e + 8, 2, le);
            return v >= 1 && v <= 8 ? (int)v : 1;
        }
    }
    return 1;
}

static int jpeg_orientation(const unsigned char *d, size_t n)
{
    for (size_t i = 2; i + 4 <= n && d[i] == 0xff && d[i + 1] != 0xda; ) {
        size_t len = rd(d + i + 2, 2, 0);
        if (len < 2 || i + 2 + len > n) break;
        if (d[i + 1] == 0xe1 && len >= 8 && !memcmp(d + i + 4, "Exif\0\0", 6))
            return tiff_orientation(d + i + 10, len - 8);
        i += 2 + len;
    }
    return 1;
}

static int orient(picture *im, int how)
{
    if (how <= 1) return 0;
    int w = im->w, h = im->h, dw = how > 4 ? h : w, dh = how > 4 ? w : h;
    uint8_t *p = malloc((size_t)w * h * 4);
    if (!p) return AVERROR(ENOMEM);
    for (int y = 0; y < dh; y++)
        for (int x = 0; x < dw; x++) {
            int sx, sy;
            switch (how) {
            case 2:  sx = w - 1 - x; sy = y;         break;
            case 3:  sx = w - 1 - x; sy = h - 1 - y; break;
            case 4:  sx = x;         sy = h - 1 - y; break;
            case 5:  sx = y;         sy = x;         break;
            case 6:  sx = y;         sy = h - 1 - x; break;
            case 7:  sx = w - 1 - y; sy = h - 1 - x; break;
            default: sx = w - 1 - y; sy = x;         break;
            }
            memcpy(p + ((size_t)y * dw + x) * 4, im->p + ((size_t)sy * w + sx) * 4, 4);
        }
    free(im->p);
    im->p = p; im->w = dw; im->h = dh;
    return 0;
}

/* ---- resizing ------------------------------------------------------------- */

static double lanczos3(double x)
{
    const double pi = 3.14159265358979323846;
    if (x < 0) x = -x;
    if (x < 1e-9) return 1.0;
    if (x >= 3.0) return 0.0;
    return 3.0 * sin(pi * x) * sin(pi * x / 3.0) / (pi * pi * x * x);
}

/* resample one line of n premultiplied RGBA pixels to m; strides are in floats */
static void resample_line(const float *src, size_t sstep, int n, float *dst, size_t dstep, int m)
{
    double scale = (double)n / m, wide = scale > 1 ? scale : 1;
    for (int x = 0; x < m; x++) {
        double centre = (x + 0.5) * scale - 0.5, sum = 0, acc[4] = { 0 };
        int lo = (int)ceil(centre - 3 * wide), hi = (int)floor(centre + 3 * wide);
        for (int i = lo; i <= hi; i++) {
            double k = lanczos3((i - centre) / wide);
            int j = i < 0 ? 0 : i >= n ? n - 1 : i;
            for (int c = 0; c < 4; c++) acc[c] += k * src[j * sstep + c];
            sum += k;
        }
        for (int c = 0; c < 4; c++) dst[x * dstep + c] = (float)(acc[c] / sum);
    }
}

static uint8_t to_byte(double v)
{
    return v <= 0 ? 0 : v >= 255 ? 255 : (uint8_t)(v + 0.5);
}

static int resize(picture *im, int w, int h, int point)
{
    int sw = im->w, sh = im->h;
    uint8_t *out = malloc((size_t)w * h * 4);
    if (!out) return AVERROR(ENOMEM);
    if (point) {
        for (int y = 0; y < h; y++) {
            size_t sy = (size_t)(((2 * (int64_t)y + 1) * sh) / (2 * (int64_t)h));
            for (int x = 0; x < w; x++) {
                size_t sx = (size_t)(((2 * (int64_t)x + 1) * sw) / (2 * (int64_t)w));
                memcpy(out + ((size_t)y * w + x) * 4, im->p + (sy * sw + sx) * 4, 4);
            }
        }
    } else {
        /* colours are weighted by alpha, so transparent pixels do not bleed */
        float *line = malloc((size_t)sw * 4 * sizeof *line);
        float *mid = malloc((size_t)w * sh * 4 * sizeof *mid);
        float *col = malloc((size_t)h * 4 * sizeof *col);
        if (!line || !mid || !col) { free(line); free(mid); free(col); free(out); return AVERROR(ENOMEM); }
        for (int y = 0; y < sh; y++) {
            const uint8_t *s = im->p + (size_t)y * sw * 4;
            for (int x = 0; x < sw; x++) {
                float a = s[4 * x + 3] / 255.0f;
                for (int c = 0; c < 3; c++) line[4 * x + c] = s[4 * x + c] * a;
                line[4 * x + 3] = s[4 * x + 3];
            }
            resample_line(line, 4, sw, mid + (size_t)y * w * 4, 4, w);
        }
        for (int x = 0; x < w; x++) {
            resample_line(mid + (size_t)x * 4, (size_t)w * 4, sh, col, 4, h);
            for (int y = 0; y < h; y++) {
                uint8_t *d = out + ((size_t)y * w + x) * 4;
                double a = col[4 * y + 3];
                for (int c = 0; c < 3; c++) d[c] = a > 0.5 ? to_byte(col[4 * y + c] * 255.0 / a) : 0;
                d[3] = to_byte(a);
            }
        }
        free(line); free(mid); free(col);
    }
    free(im->p);
    im->p = out; im->w = w; im->h = h;
    return 0;
}

/* ---- the conversion ------------------------------------------------------- */

int convert_image(const char *in, const char *out, const media_format *f, const options *o)
{
    size_t size;
    unsigned char *data = slurp(in, &size);
    AVFrame *frame = NULL;
    picture im = { 0 };
    int rc = 1, err;
    long found = 1;
    if (!data) return 1;
    av_log_set_level(o->verbose ? AV_LOG_WARNING : AV_LOG_QUIET);
    if (!(frame = av_frame_alloc())) { diag("out of memory"); goto done; }

    int gif = !strcmp(f->name, "gif"), ico = !strcmp(f->name, "ico");
    int anim = !strcmp(f->name, "webp") && size > 20 && !memcmp(data + 12, "VP8X", 4) && (data[20] & 2);
    if (anim && !av_find_input_format("webp_anim")) {
        diag("\"%s\" is an animated WebP, which needs FFmpeg 9.0 or later", in);
        goto done;
    }
    if (gif || ico || anim) {
        err = decode_multi(in, anim ? "webp_anim" : f->decoder, ico, o->frame, frame, &found);
        if (err == AVERROR_EOF && found && o->frame >= found) {
            diag("\"%s\" has no frame %ld (it has %ld, numbered from 0)", in, o->frame, found);
            goto done;
        }
    } else {
        if (o->frame) { diag("\"%s\" has no frame %ld (%s files give only frame 0)", in, o->frame, f->name); goto done; }
        const char *name = !strcmp(f->name, "pnm") ? pnm_decoder(data, size) : f->decoder;
        err = decode_single(data, size, name, frame);
    }
    if (err >= 0 && (frame->flags & AV_FRAME_FLAG_CORRUPT || frame->decode_error_flags))
        err = AVERROR_INVALIDDATA;
    if (err >= 0) err = to_rgba(frame, &im);
    if (err >= 0 && !strcmp(f->name, "jpeg")) err = orient(&im, jpeg_orientation(data, size));
    if (err >= 0 && !strcmp(f->name, "tiff")) err = orient(&im, tiff_orientation(data, size));
    if (err < 0) { av_fail("read image", in, err); goto done; }

    int w = im.w, h = im.h, nw = w, nh = h;
    if (o->width) { nw = o->width; nh = o->height; }
    else if (o->fit && (w > V32_TEXTURE_SIDE || h > V32_TEXTURE_SIDE)) {
        if (w >= h) { nw = V32_TEXTURE_SIDE; nh = (int)(((int64_t)h * V32_TEXTURE_SIDE + w / 2) / w); }
        else        { nh = V32_TEXTURE_SIDE; nw = (int)(((int64_t)w * V32_TEXTURE_SIDE + h / 2) / h); }
        if (!nw) nw = 1;
        if (!nh) nh = 1;
    }
    if (nw > V32_TEXTURE_SIDE || nh > V32_TEXTURE_SIDE) {
        diag("\"%s\" is %dx%d: a Vircon32 texture is at most %dx%d (see --fit and -s)",
             in, nw, nh, V32_TEXTURE_SIDE, V32_TEXTURE_SIDE);
        goto done;
    }
    if (nw != w || nh != h) {
        if ((err = resize(&im, nw, nh, o->point)) < 0) { av_fail("resize", in, err); goto done; }
        if (o->verbose) printf("resized %dx%d to %dx%d\n", w, h, nw, nh);
    }
    uint32_t fields[2] = { (uint32_t)im.w, (uint32_t)im.h };
    rc = write_output(out, "V32-VTEX", fields, 2, im.p, (size_t)im.w * im.h * 4);
    if (!rc && o->verbose) printf("wrote \"%s\": texture %dx%d\n", out, im.w, im.h);
done:
    free(im.p);
    free(data);
    av_frame_free(&frame);
    return rc;
}

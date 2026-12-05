/* Sounds, through FFmpeg's libraries (5.1 or later): demux and decode the first
 * audio stream, then resample to signed 16-bit stereo. */
#include <inttypes.h>
#include <stdlib.h>
#include <string.h>
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/avstring.h>
#include <libavutil/channel_layout.h>
#include <libavutil/opt.h>
#include <libswresample/swresample.h>
#include "MEDIAtoVIRCON.h"

void sound_library_version(char *buf, size_t n)
{
    snprintf(buf, n, "FFmpeg %s (libavformat %u.%u)", av_version_info(),
             avformat_version() >> 16, (avformat_version() >> 8) & 255);
}

typedef struct {
    SwrContext *swr;
    int         channels;      /* channels swresample produces: 1 (mono input) or 2 */
    int         in_rate, out_rate, in_format, in_channels;
    int16_t    *s;             /* output, always interleaved stereo */
    size_t      n, cap;        /* in sample pairs */
    size_t      limit;         /* most sample pairs allowed */
} resampler;

/* convert one decoded frame (NULL: flush) and append it as stereo */
static int resample(resampler *r, const AVFrame *frame)
{
    if (!r->swr) return 0;
    int in = frame ? frame->nb_samples : 0;
    int room = swr_get_out_samples(r->swr, in);
    if (room <= 0) return room;
    if (r->n + (size_t)room > r->cap) {
        size_t cap = (r->n + (size_t)room) * 2;
        size_t most = r->limit + (size_t)room;
        if (cap > most && r->n + (size_t)room <= most) cap = most;
        int16_t *p = realloc(r->s, cap * 4);
        if (!p) return AVERROR(ENOMEM);
        r->s = p;
        r->cap = cap;
    }
    int16_t *dst = r->s + r->n * 2;
    uint8_t *out[1] = { (uint8_t *)dst };
    int got = swr_convert(r->swr, out, room,
                          frame ? (const uint8_t **)frame->extended_data : NULL, in);
    if (got < 0) return got;
    if (r->channels == 1)      /* mono goes to both sides at full volume, in place */
        for (int i = got - 1; i >= 0; i--) dst[2 * i] = dst[2 * i + 1] = dst[i];
    r->n += (size_t)got;
    return r->n > r->limit ? AVERROR(EFBIG) : 0;
}

static int setup(resampler *r, const AVFrame *frame, int want_rate)
{
    AVChannelLayout in = { 0 }, out = { 0 };
    int ch = frame->ch_layout.nb_channels;
    if (ch <= 0 || frame->sample_rate <= 0) return AVERROR_INVALIDDATA;
    if (r->swr) {
        if (frame->sample_rate == r->in_rate && frame->format == r->in_format
            && ch == r->in_channels) return 0;
        return AVERROR_INPUT_CHANGED;
    }
    if (frame->ch_layout.order == AV_CHANNEL_ORDER_UNSPEC) av_channel_layout_default(&in, ch);
    else if (av_channel_layout_copy(&in, &frame->ch_layout) < 0) return AVERROR(ENOMEM);
    r->in_rate = frame->sample_rate;
    r->in_format = frame->format;
    r->in_channels = ch;
    r->out_rate = want_rate ? want_rate : frame->sample_rate;
    r->channels = ch == 1 ? 1 : 2;
    if (ch == 1) av_channel_layout_copy(&out, &in);
    else         av_channel_layout_default(&out, 2);
    int err = swr_alloc_set_opts2(&r->swr, &out, AV_SAMPLE_FMT_S16, r->out_rate,
                                  &in, (enum AVSampleFormat)frame->format, frame->sample_rate,
                                  0, NULL);
    if (err >= 0) err = swr_init(r->swr);
    av_channel_layout_uninit(&in);
    av_channel_layout_uninit(&out);
    return err;
}

/* send one packet (NULL: drain) and resample every frame that comes out */
static int decode(AVCodecContext *dec, const AVPacket *pkt, AVFrame *frame,
                  resampler *r, int want_rate)
{
    int err = avcodec_send_packet(dec, pkt);
    if (err < 0 && err != AVERROR_EOF) return err;
    for (;;) {
        err = avcodec_receive_frame(dec, frame);
        if (err == AVERROR(EAGAIN) || err == AVERROR_EOF) return 0;
        if (err < 0) return err;
        err = setup(r, frame, want_rate);
        if (err >= 0) err = resample(r, frame);
        av_frame_unref(frame);
        if (err < 0) return err;
    }
}

int convert_sound(const char *in, const char *out, const media_format *f, const options *o)
{
    AVFormatContext *fc = NULL;
    AVCodecContext *dec = NULL;
    AVPacket *pkt = NULL;
    AVFrame *frame = NULL;
    AVDictionary *opts = NULL;
    resampler r = { .limit = o->bios ? V32_BIOS_SAMPLES : V32_MAX_SAMPLES };
    const AVCodec *codec = NULL;
    char *url = NULL;
    int err, rc = 1, stream, bad = 0;

    av_log_set_level(o->verbose ? AV_LOG_WARNING : AV_LOG_ERROR);
    /* "file:" so a name with a colon is never taken for a protocol */
    url = av_asprintf("file:%s", in);
    const AVInputFormat *demuxer = av_find_input_format(f->decoder);
    if (!demuxer) { diag("this FFmpeg build cannot read %s files", f->name); goto done; }
    av_dict_set(&opts, "protocol_whitelist", "file", 0);
    if (!url || (err = avformat_open_input(&fc, url, demuxer, &opts)) < 0) {
        av_fail("open sound", in, url ? err : AVERROR(ENOMEM));
        goto done;
    }
    if ((err = avformat_find_stream_info(fc, NULL)) < 0) { av_fail("read", in, err); goto done; }
    stream = av_find_best_stream(fc, AVMEDIA_TYPE_AUDIO, -1, -1, &codec, 0);
    if (stream < 0 || !codec) { diag("\"%s\" has no audio stream that can be decoded", in); goto done; }
    dec = avcodec_alloc_context3(codec);
    pkt = av_packet_alloc();
    frame = av_frame_alloc();
    if (!dec || !pkt || !frame) { diag("out of memory"); goto done; }
    err = avcodec_parameters_to_context(dec, fc->streams[stream]->codecpar);
    if (err >= 0) {
        dec->pkt_timebase = fc->streams[stream]->time_base;
        err = avcodec_open2(dec, codec, NULL);
    }
    if (err < 0) { av_fail("start the decoder for", in, err); goto done; }

    while ((err = av_read_frame(fc, pkt)) >= 0) {
        if (pkt->stream_index == stream) {
            err = decode(dec, pkt, frame, &r, o->rate);
            if (err == AVERROR_INVALIDDATA) { bad++; err = 0; }    /* skip damaged packets */
        }
        av_packet_unref(pkt);
        if (err < 0) break;
    }
    if (err == AVERROR_EOF || err >= 0) err = decode(dec, NULL, frame, &r, o->rate);
    if (err >= 0) err = resample(&r, NULL);
    if (err == AVERROR(EFBIG)) {
        diag("\"%s\" is longer than %s (%zu samples)", in,
             o->bios ? "a BIOS sound may be" : "a whole cartridge's sound memory", r.limit);
        goto done;
    }
    if (err < 0) { av_fail("decode", in, err); goto done; }
    if (!r.n) { diag("\"%s\" holds no audio samples", in); goto done; }
    if (bad) warning("\"%s\": skipped %d damaged packet(s)", in, bad);
    if (o->verbose)
        printf("%s, %d Hz, %d channel(s) -> %d Hz stereo, 16-bit\n",
               codec->name, r.in_rate, r.in_channels, r.out_rate);
    if (r.out_rate != V32_NATIVE_RATE)
        warning("output rate is %d Hz; Vircon32 plays %d Hz at normal speed", r.out_rate, V32_NATIVE_RATE);

    /* samples are stored little-endian */
    for (size_t i = 0; i < r.n * 2; i++) {
        uint16_t v = (uint16_t)r.s[i];
        unsigned char *b = (unsigned char *)&r.s[i];
        b[0] = v & 255;
        b[1] = v >> 8;
    }
    uint32_t fields[1] = { (uint32_t)r.n };
    rc = write_output(out, "V32-VSND", fields, 1, r.s, r.n * 4);
    if (!rc && o->verbose) printf("wrote \"%s\": %zu samples\n", out, r.n);
done:
    free(r.s);
    swr_free(&r.swr);
    av_frame_free(&frame);
    av_packet_free(&pkt);
    avcodec_free_context(&dec);
    avformat_close_input(&fc);
    av_dict_free(&opts);
    av_free(url);
    return rc;
}

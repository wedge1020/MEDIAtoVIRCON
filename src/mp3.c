/* MP3 output for music, through FFmpeg's encoder (libmp3lame, or whatever
 * other MP3 encoder the FFmpeg build has) and its mp3 muxer. */
#include <stdlib.h>
#include <string.h>
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/avstring.h>
#include <libavutil/channel_layout.h>
#include "MEDIAtoVIRCON.h"

/* an opened encoder for 44100 Hz stereo in the given sample format, or NULL */
static AVCodecContext *open_encoder(const AVCodec *codec, enum AVSampleFormat fmt, int global_header)
{
    AVCodecContext *enc = avcodec_alloc_context3(codec);
    if (!enc) return NULL;
    enc->sample_fmt = fmt;
    enc->sample_rate = V32_NATIVE_RATE;
    enc->time_base = (AVRational){ 1, V32_NATIVE_RATE };
    av_channel_layout_default(&enc->ch_layout, 2);
    if (!strcmp(codec->name, "libmp3lame")) {      /* variable bit rate, lame -V 2 */
        enc->flags |= AV_CODEC_FLAG_QSCALE;
        enc->global_quality = 2 * FF_QP2LAMBDA;
    } else {
        enc->bit_rate = 192000;
    }
    if (global_header) enc->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;
    if (avcodec_open2(enc, codec, NULL) < 0) avcodec_free_context(&enc);
    return enc;
}

/* send one frame (NULL: drain) and write every packet that comes out */
static int encode(AVCodecContext *enc, const AVFrame *frame, AVPacket *pkt,
                  AVFormatContext *fc, const AVStream *stream)
{
    int err = avcodec_send_frame(enc, frame);
    if (err < 0) return err;
    for (;;) {
        err = avcodec_receive_packet(enc, pkt);
        if (err == AVERROR(EAGAIN) || err == AVERROR_EOF) return 0;
        if (err < 0) return err;
        av_packet_rescale_ts(pkt, enc->time_base, stream->time_base);
        pkt->stream_index = stream->index;
        err = av_interleaved_write_frame(fc, pkt);
        if (err < 0) return err;
    }
}

/* s: n pairs of signed 16-bit samples, left then right, in the host's order */
int write_mp3(const char *out, const int16_t *s, long n, const char *title)
{
    AVFormatContext *fc = NULL;
    AVCodecContext *enc = NULL;
    AVStream *stream = NULL;
    AVFrame *frame = NULL;
    AVPacket *pkt = NULL;
    char *url = NULL;
    int err = 0, rc = 1, opened = 0, planar = 1;

    av_log_set_level(AV_LOG_ERROR);
    const AVCodec *codec = avcodec_find_encoder_by_name("libmp3lame");
    if (!codec) codec = avcodec_find_encoder(AV_CODEC_ID_MP3);
    if (!codec) {
        diag("this FFmpeg build has no MP3 encoder (make a .wav instead)");
        return 1;
    }
    /* "file:" so a name with a colon is never taken for a protocol */
    url = av_asprintf("file:%s", out);
    if (!url) { diag("out of memory"); return 1; }
    err = avformat_alloc_output_context2(&fc, NULL, "mp3", url);
    if (err < 0) { av_fail("set up", out, err); goto done; }
    int global = fc->oformat->flags & AVFMT_GLOBALHEADER;
    enc = open_encoder(codec, AV_SAMPLE_FMT_S16P, global);
    if (!enc) { planar = 0; enc = open_encoder(codec, AV_SAMPLE_FMT_S16, global); }
    if (!enc) { diag("cannot start the MP3 encoder \"%s\"", codec->name); goto done; }

    stream = avformat_new_stream(fc, NULL);
    frame = av_frame_alloc();
    pkt = av_packet_alloc();
    if (!stream || !frame || !pkt) { diag("out of memory"); goto done; }
    stream->time_base = enc->time_base;
    err = avcodec_parameters_from_context(stream->codecpar, enc);
    if (err < 0) { av_fail("set up", out, err); goto done; }
    if (title) av_dict_set(&fc->metadata, "title", title, 0);

    int size = enc->frame_size > 0 ? enc->frame_size : 1152;
    frame->nb_samples = size;
    frame->format = enc->sample_fmt;
    frame->sample_rate = enc->sample_rate;
    if (av_channel_layout_copy(&frame->ch_layout, &enc->ch_layout) < 0
        || av_frame_get_buffer(frame, 0) < 0) { diag("out of memory"); goto done; }

    err = avio_open(&fc->pb, url, AVIO_FLAG_WRITE);
    if (err < 0) { av_fail("open output file", out, err); goto done; }
    opened = 1;
    err = avformat_write_header(fc, NULL);

    for (long at = 0; err >= 0 && at < n; at += size) {
        int count = n - at < size ? (int)(n - at) : size;
        /* the last frame may be short if the encoder says so; else pad with silence */
        int len = (codec->capabilities & AV_CODEC_CAP_SMALL_LAST_FRAME) ? count : size;
        frame->nb_samples = size;
        if ((err = av_frame_make_writable(frame)) < 0) break;
        frame->nb_samples = len;
        frame->pts = at;
        for (int i = 0; i < len; i++)
            for (int c = 0; c < 2; c++) {
                int16_t v = i < count ? s[(at + i) * 2 + c] : 0;
                if (planar) ((int16_t *)frame->data[c])[i] = v;
                else ((int16_t *)frame->data[0])[i * 2 + c] = v;
            }
        err = encode(enc, frame, pkt, fc, stream);
    }
    if (err >= 0) err = encode(enc, NULL, pkt, fc, stream);
    if (err >= 0) err = av_write_trailer(fc);
    if (err >= 0) err = avio_closep(&fc->pb);
    if (err < 0) { av_fail("write", out, err); goto done; }
    rc = 0;
done:
    if (fc && fc->pb) avio_closep(&fc->pb);
    if (rc && opened) remove(out);
    av_packet_free(&pkt);
    av_frame_free(&frame);
    avcodec_free_context(&enc);
    avformat_free_context(fc);
    av_free(url);
    return rc;
}

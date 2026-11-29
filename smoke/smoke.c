#include <libavcodec/avcodec.h>
#include <libavfilter/avfilter.h>
#include <libavformat/avformat.h>
#include <libavutil/imgutils.h>
#include <libavutil/opt.h>
#include <stdio.h>

static int test_vp9_encode(enum AVPixelFormat pix_fmt, const char *name) {
    const AVCodec *codec = avcodec_find_encoder_by_name("libvpx-vp9");
    if (!codec) {
        fprintf(stderr, "libvpx-vp9 encoder not found\n");
        return 1;
    }
    AVCodecContext *ctx = avcodec_alloc_context3(codec);
    if (!ctx) return 1;
    ctx->width = 64;
    ctx->height = 64;
    ctx->time_base = (AVRational){1, 30};
    ctx->framerate = (AVRational){30, 1};
    ctx->pix_fmt = pix_fmt;
    ctx->bit_rate = 100000;
    if (avcodec_open2(ctx, codec, NULL) < 0) {
        fprintf(stderr, "failed to open libvpx-vp9 with %s\n", name);
        avcodec_free_context(&ctx);
        return 1;
    }

    AVFrame *frame = av_frame_alloc();
    frame->format = pix_fmt;
    frame->width = 64;
    frame->height = 64;
    if (av_frame_get_buffer(frame, 0) < 0) return 1;
    frame->pts = 0;

    if (avcodec_send_frame(ctx, frame) < 0) return 1;
    if (avcodec_send_frame(ctx, NULL) < 0) return 1;

    AVPacket *pkt = av_packet_alloc();
    int got_pkt = 0;
    while (avcodec_receive_packet(ctx, pkt) == 0) {
        got_pkt += pkt->size > 0;
        av_packet_unref(pkt);
    }

    av_packet_free(&pkt);
    av_frame_free(&frame);
    avcodec_free_context(&ctx);

    if (!got_pkt) {
        fprintf(stderr, "no packet produced for %s\n", name);
        return 1;
    }
    printf("smoke ok: libvpx-vp9 %s\n", name);
    return 0;
}

int main(void) {
    if (test_vp9_encode(AV_PIX_FMT_YUV420P10LE, "yuv420p10le") != 0) return 1;
    if (test_vp9_encode(AV_PIX_FMT_YUVA420P, "yuva420p") != 0) return 1;

    if (!avcodec_find_encoder_by_name("png")) {
        fprintf(stderr, "png encoder not found\n");
        return 1;
    }
    if (!avfilter_get_by_name("scale") || !avfilter_get_by_name("fps") ||
        !avfilter_get_by_name("format")) {
        fprintf(stderr, "required filters missing\n");
        return 1;
    }
    printf("smoke ok: png + filters\n");
    return 0;
}

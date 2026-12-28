// Synchronous decoding keeps the demuxer and both codecs in the guest snapshot.
#include "movie.h"
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <math.h>

static AVFormatContext *fmt;
static AVCodecContext *vc, *ac;
static AVFrame *vf, *af;
static AVPacket *pkt;
static int vi, ai;
static double clock_s, gain = 1;
static MovieFrame pic;
static int64_t pos, written, video_no;
#define RING 65536
static s16 pcm[RING][2];

bool movie_available(void) { return true; }
bool movie_is_open(void) { return fmt != NULL; }
double movie_time(void) { return clock_s; }
void movie_gain(double g) { gain = g; }
const MovieFrame *movie_frame(void) { return clock_s >= 0 && pic.w ? &pic : NULL; }

static AVCodecContext *decoder(int i, enum AVCodecID id) {
    if (i < 0 || fmt->streams[i]->codecpar->codec_id != id) return NULL;
    const AVCodec *codec = avcodec_find_decoder(id);
    if (!codec) return NULL;
    AVCodecContext *c = avcodec_alloc_context3(codec);
    if (!c || avcodec_parameters_to_context(c, fmt->streams[i]->codecpar) < 0) goto fail;
    c->thread_count = 1;
    c->max_pixels = 4096 * 2304;
    if (avcodec_open2(c,codec,NULL) == 0) return c;
fail:
    avcodec_free_context(&c);
    return NULL;
}

void movie_close(void) {
    av_frame_free(&vf); av_frame_free(&af);
    av_packet_free(&pkt);
    avcodec_free_context(&vc);
    avcodec_free_context(&ac);
    avformat_close_input(&fmt);
    pic = (MovieFrame){0};
}

bool movie_open(const char *path) {
    av_log_set_level(AV_LOG_ERROR);
    if (avformat_open_input(&fmt,path,av_find_input_format("matroska"),NULL) < 0) return false;
    vi = ai = -1;
    for (unsigned i=0; i<fmt->nb_streams; ++i) {
        enum AVMediaType t = fmt->streams[i]->codecpar->codec_type;
        if (t == AVMEDIA_TYPE_VIDEO) vi=i;
        if (t == AVMEDIA_TYPE_AUDIO) ai=i;
    }
    vc=decoder(vi,AV_CODEC_ID_VP9);
    ac=decoder(ai,AV_CODEC_ID_OPUS);
    pkt=av_packet_alloc();
    vf=av_frame_alloc(); af=av_frame_alloc();
    if (vc && ac && pkt && vf && af && ac->ch_layout.nb_channels==2) return true;
    fprintf(stderr,"Little Planet: intro requires VP9 and stereo Opus. Using disc video.\n");
    movie_close();
    return false;
}

void movie_seek(double t) {
    if (video_no || written) {
        av_seek_frame(fmt,vi,0,AVSEEK_FLAG_BACKWARD);
        avcodec_flush_buffers(vc);
        avcodec_flush_buffers(ac);
    }
    pic=(MovieFrame){0};
    clock_s=t;
    pos=llround(t*MOVIE_RATE);
    video_no=written=0;
    memset(pcm,0,sizeof pcm);
}

static void decode(void) {
    AVCodecContext *c = pkt->stream_index==vi ? vc : pkt->stream_index==ai ? ac : NULL;
    if (!c || avcodec_send_packet(c,pkt)<0) return;
    AVFrame *frame = c==vc ? vf : af;
    while (avcodec_receive_frame(c,frame)==0) {
        if (c==vc) {
            if (!video_no) fprintf(stderr,"Little Planet: video %dx%d, pixel format %d\n",frame->width,frame->height,frame->format);
            video_no++;
            if (frame->format!=AV_PIX_FMT_YUV420P) continue;
            pic.w=frame->width; pic.h=frame->height;
            for (int i=0;i<3;++i) {
                pic.plane[i]=frame->data[i];
                pic.stride[i]=frame->linesize[i];
            }
            // The video decoder retains this picture until the next video packet.
            break;
        }
        if (!written) fprintf(stderr,"Little Planet: audio %d Hz, sample format %d\n",frame->sample_rate,frame->format);
        if (frame->format!=AV_SAMPLE_FMT_FLTP || frame->ch_layout.nb_channels!=2) continue;
        for (int j=0;j<frame->nb_samples;j++,written++)
            for (int k=0;k<2;k++) {
                double s=((float*)frame->data[k])[j]*gain*32768;
                pcm[written%RING][k]=(s16)fmax(-32768,fmin(32767,s));
            }
    }
}

int movie_advance(double dt,s16 *out,int max) {
    int64_t start=pos;
    clock_s+=dt;
    pos=llround(clock_s*MOVIE_RATE);
    int n=(int)(pos-start);
    if (n>max) n=max;
    while (video_no < (int64_t)ceil(clock_s*60) && av_read_frame(fmt,pkt)>=0) {
        decode();
        av_packet_unref(pkt);
    }
    memset(out,0,n*4);
    for (int i=0;i<n;i++) {
        int64_t j=start+i-2400;
        if (j>=0 && j<written && written-j<=RING) memcpy(out+2*i,pcm[j%RING],4);
    }
    return n;
}



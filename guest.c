#include <emulibc.h>
#include <waterbox_settings.h>
#include <waterbox_slots.h>
#include "app.h"
#include "audio.h"
#include "io.h"
#include "wide.h"
#include "vdp.h"
#include "build/font.h"

Settings cfg;
char intro_path[1024];
static char error[1024];
static int buttons, samples, width, height;
static u32 screen[1792*960];
static s16 audio[8192];
extern bool machine_start(const char *,char *,int);

static int option(const char *key, int def, int max) {
    char s[32];
    if (wbx_setting_str(key,s,sizeof s)<0) return def;
    int n=atoi(s);
    return n>=0 && n<=max ? n : def;
}

ECL_EXPORT const char *GetLoadError(void) { return error; }
ECL_EXPORT int Init(void) {
    char cue[1024];
    if (!wbx_slot_name("disc",0,cue,sizeof cue)) {
        strcpy(error,"Select the Japanese CUE and keep all BIN tracks beside it.");
        return 0;
    }
    cfg.filter=option("filter",0,3);
    cfg.crt_mask=option("mask",0,2);
    cfg.crt_scanlines=option("scan",7,10);
    cfg.crt_glow=option("glow",4,10);
    cfg.crt_curvature=wbx_setting_bool("curve",1);
    cfg.screen=option("aspect",2,2);
    cfg.wide_fill=option("fill",1,1);
    cfg.integer_scale=wbx_setting_bool("integer",1);
    cfg.sound=option("sound",1,1);
    cfg.volume=option("volume",10,10);
    cfg.show_fps=wbx_setting_bool("fps",0);
    cfg.ff_speed=option("speed",2,6)+2;
    cfg.intro=option("introMode",0,1);
    cfg.six_button=option("pad",0,1);
    if (!wbx_slot_name("intro",0,intro_path,sizeof intro_path)) cfg.intro=INTRO_ORIGINAL;
    wide_enable(cfg.screen==ASPECT_WIDE);
    if (!machine_start(cue,error,sizeof error)) return 0;
    audio_lowpass=cfg.sound==SOUND_ACCURATE;
    io_six_button=cfg.six_button;
    intro_reset(true);
    width=cfg.screen ? 800 : 600;
    height=450;
    return 1;
}

#include "render.h"

ECL_EXPORT void SetButton(int i,int down) {
    if (i<0 || i>12) return;
    if (down) buttons|=1<<i; else buttons&=~(1<<i);
}

static void step(void) {
    static bool swallow;
    static u16 prev=0xffff;
    static s16 mv[8192];
    const double dt=(double)MCLK_PER_LINE*LINES_PER_FRAME/MCLK_HZ;
    u16 pad=buttons&4095;
    if (intro_holding()) {
        int press=pad & ~prev & (PAD_START|PAD_A|PAD_B|PAD_C);
        prev=pad;
        samples=intro_hold_step(dt,press!=0,audio,4096);
        swallow=true;
        return;
    }
    if (!pad) swallow=false;
    io_set_pad(0,swallow ? 0 : pad);
    mcd_run_frame();
    int n=0;
    bool movie=intro_step(dt,mv,&n,4096);
    samples=audio_fetch(audio,4096);
    if (movie) {
        samples=n;
        memcpy(audio,mv,n*4);
    }
}
ECL_EXPORT void FrameAdvance(uint64_t flags) {
    int speed=(buttons&4096) ? cfg.ff_speed : 1;
    for (int j=0;j<speed;j++) step();
    for (int i=0;i<samples*2;i++) audio[i]=speed>1 ? 0 : audio[i]*cfg.volume/10;
    if (intro_active()) {
        width=1280; height=720;
        memset(screen,0,width*height*4);
        intro_draw((Rect){0,0,width,height});
    } else draw_game();
    if (cfg.show_fps) {
        char label[32];
        snprintf(label,sizeof label,"%.2f FPS",speed*(double)MCLK_HZ/(MCLK_PER_LINE*LINES_PER_FRAME));
        caption(label,8,8,1);
    }
}
ECL_EXPORT u32 *GetVideoBgra(void) { return screen; }
ECL_EXPORT int GetVideoWidth(void) { return width; }
ECL_EXPORT int GetVideoHeight(void) { return height; }
ECL_EXPORT s16 *GetAudio(void) { return audio; }
ECL_EXPORT int GetAudioSampleCount(void) { return samples; }
ECL_EXPORT int GetMemoryDomainCount(void) { return 4; }
static u8 *regions[]={mcd.work_ram,mcd.prg_ram,mcd.word_ram,vdp.vram};
static const char *names[]={"RAM","PRG RAM","Word RAM","VRAM"};
static const int sizes[]={sizeof mcd.work_ram,sizeof mcd.prg_ram,sizeof mcd.word_ram,sizeof vdp.vram};
ECL_EXPORT const char *GetMemoryDomainName(int i) { return (unsigned)i<4 ? names[i] : NULL; }
ECL_EXPORT u8 *GetMemoryDomainPtr(int i) { return (unsigned)i<4 ? regions[i] : NULL; }
ECL_EXPORT int64_t GetMemoryDomainSize(int i) { return (unsigned)i<4 ? sizes[i] : 0; }
ECL_EXPORT int GetMemoryDomainWritable(int i) { return (unsigned)i<4; }


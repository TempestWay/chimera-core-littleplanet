#include "build/scale.h"
static int clamp(int v,int hi) { return v<0 ? 0 : v>hi ? hi : v; }
static u32 rgb(int r,int g,int b) {
    return 0xff000000u | clamp(r,255)<<16 | clamp(g,255)<<8 | clamp(b,255);
}
static u32 mix(u32 a,u32 b,int w) {
    unsigned rb=0xff00ff,g=0xff00;
    return 0xff000000u | ((((a&rb)*(256-w)+(b&rb)*w)>>8)&rb) |
           ((((a&g)*(256-w)+(b&g)*w)>>8)&g);
}
static void caption(const char *s,int x,int y,float opacity) {
    for (;*s;s++,x+=14) for (int j=0;j<32;j++) for (int i=0;i<14;i++) {
        if ((unsigned)(x+i)>=width || (unsigned)(y+j)>=height) continue;
        u32 *at=&screen[(y+j)*width+x+i];
        *at=mix(*at,(glyphs[*s&127][j/2]>>(i/2))&1 ? 0xffffff : 0,(int)(opacity*245));
    }
}
void osd_caption(const char *s,float alpha,Rect r) {
    caption(s,r.x+r.w-14*(int)strlen(s)-18,r.y+r.h-54,alpha);
}
bool video_can_draw_movie(void) { return true; }
void video_draw_movie(const MovieFrame *f,Rect r,float fade) {
    for (int y=0;y<height;y++) {
        int sy=(2*y+1)*f->h/(2*height);
        for (int x=0;x<width;x++) {
            int sx=(2*x+1)*f->w/(2*width);
            int l=298*(f->plane[0][sy*f->stride[0]+sx]-16);
            int u=f->plane[1][(sy/2)*f->stride[1]+sx/2]-128;
            int v=f->plane[2][(sy/2)*f->stride[2]+sx/2]-128;
            screen[y*width+x]=rgb((l+459*v)*fade/256,(l-55*u-136*v)*fade/256,(l+541*u)*fade/256);
        }
    }
}

static u32 source[GAME_W*240],tmp2[GAME_W*240*4],tmp4[GAME_W*240*16];
static u32 blur[32*24];
static void make_blur(int w,int h) {
    for (int j=0;j<24;j++) for (int i=0;i<32;i++) {
        int r=0,g=0,b=0;
        for (int dy=0;dy<8;dy++) for (int dx=0;dx<8;dx++) {
            int y=clamp(j*h/24+dy*3-8,h-1),x=clamp(i*w/32+dx*3-8,w-1);
            u32 c=source[y*w+x];
            r+=(c>>16)&255; g+=(c>>8)&255; b+=c&255;
        }
        blur[j*32+i]=rgb(r/100,g/100,b/100);
    }
}
static u32 linear(const u32 *src,int w,int h,int fx,int fy) {
    fx=clamp(fx,(w-1)*256); fy=clamp(fy,(h-1)*256);
    int x=fx>>8,y=fy>>8;
    const u32 *a=src+y*w+x,*b=a+(y<h-1?w:0);
    return mix(mix(a[0],a[x<w-1],fx&255),mix(b[0],b[x<w-1],fx&255),fy&255);
}
static void draw_game(void) {
    int w,h;
    game_picture(source,&w,&h);
    if (h<=0 || w<=0) return;
    bool wide=w>320 && cfg.screen==ASPECT_WIDE;
    bool fill=!wide && (cfg.screen==ASPECT_16_9_AMBIENT || (cfg.screen==ASPECT_WIDE && cfg.wide_fill));
    if (fill) make_blur(w,h);
    bool crt=cfg.filter==FILT_CRT;
    int factor=cfg.filter==FILT_PIXELART ? 4 : crt ? 3 : 2;
    height=cfg.integer_scale ? h*factor : (factor==4 ? 960 : 540);
    width=(height*(cfg.screen ? 16 : 12)+4)/9;
    int inner=wide ? width : (height*4+1)/3, left=(width-inner)/2;
    u32 *src=source;
    if (cfg.filter==FILT_PIXELART) {
        scale2x(source,w,h,tmp2);
        scale2x(tmp2,2*w,2*h,tmp4);
        w*=4; h*=4; src=tmp4;
    }
    for (int y=0;y<height;y++) for (int x=0;x<width;x++) {
        int px=x-left,py=y;
        u32 *out=&screen[y*width+x];
        if (px<0 || px>=inner) {
            *out=fill ? linear(blur,32,24,x*8192/width,y*6144/height) : 0xff000000;
            continue;
        }
        if (crt && cfg.crt_curvature) {
            float a=2.f*px/inner-1,b=2.f*py/height-1;
            px+=(int)(a*b*b*inner*.027f);
            py+=(int)(b*a*a*height*.027f);
            if ((unsigned)px>=inner || (unsigned)py>=height) { *out=0xff000000; continue; }
        }
        int fx=(2*px+1)*w*128/inner,fy=(2*py+1)*h*128/height;
        if (cfg.filter==FILT_SMOOTH) *out=linear(src,w,h,fx-128,fy-128);
        else if (!crt) *out=src[(fy>>8)*w+(fx>>8)];
        else {
            u32 col=linear(src,w,h,fx-128,fy-128);
            u32 halo=mix(linear(src,w,h,fx-384,fy-128),linear(src,w,h,fx+128,fy-128),128);
            int mask=(x+(cfg.crt_mask==1 ? y%2 : cfg.crt_mask==2 ? (y/3)%2 : 0))%3;
            int light=256-abs((fy&255)-128)*cfg.crt_scanlines/9;
            if (cfg.crt_mask==2 && y%3==2) light=light*3/4;
            int channels[3];
            for (int k=0;k<3;k++) {
                int v=(col>>(8*k))&255;
                v+=(((halo>>(8*k))&255)*cfg.crt_glow)/32;
                channels[k]=v*light*(mask==2-k ? 256 : 198)/65536;
            }
            *out=rgb(channels[2],channels[1],channels[0]);
        }
    }
}

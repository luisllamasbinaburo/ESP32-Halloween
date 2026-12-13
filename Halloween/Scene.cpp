// SPDX-License-Identifier: Apache-2.0
#include "Scene.h"
#include <algorithm>
#include <cmath>
#include <new>

namespace demo {
namespace {
constexpr float tau=6.283185307f;
int sat(int n) { return std::max(0,std::min(255,n)); }
uint16_t rgb(int r,int g,int b) {
    return uint16_t((sat(r)>>3)<<11 | (sat(g)>>2)<<5 | (sat(b)>>3));
}
uint16_t blend(uint16_t a,uint16_t b,int t) {
    t=sat(t);
    int s=256-t;
    return uint16_t((((a&0xf800)*s+(b&0xf800)*t)>>8 & 0xf800) |
                    (((a&31)*s+(b&31)*t)>>8 & 31) |
                    (((a&0x07e0)*s+(b&0x07e0)*t)>>8 & 0x07e0));
}
const uint16_t ink=rgb(12,7,26),gold=rgb(255,188,55);
struct Colors { uint16_t sky,haze,moon,flame; };
const Colors themes[]={
    {rgb(52,34,121),rgb(246,125,155),rgb(255,222,141),rgb(255,222,63)},
    {rgb(22,63,116),rgb(23,152,152),rgb(175,255,219),rgb(135,255,83)},
    {rgb(86,42,114),rgb(254,148,91),rgb(255,155,84),rgb(254,94,29)}
};
}
bool Scene::begin(int w,int h) {
    if (w<160 || w>480 || h<90 || h>270) return false;
    pixels_.reset(new(std::nothrow) uint16_t[W*H]);
    if (!pixels_) return false;
    w_=w; h_=h; carry_=tick_=0; gx_=gy_=0; paused_=false; theme_=haunt_=0;
    draw();
    return true;
}
void Scene::tilt(float x,float y) {
    if (paused_) return;
    gx_=std::max(-1.f,std::min(1.f,x*config::TiltGain));
    gy_=std::max(-1.f,std::min(1.f,y*config::TiltGain));
}
void Scene::action() { if (!paused_) haunt_=112; }
void Scene::update(uint32_t dt) {
    if (!paused_) {
        // A full cycle clears any manually summoned visitor.
        if (dt>=8000) haunt_=(tick_>=120 && tick_<232)?232-int(tick_):0;
        carry_+=dt%8000;
        while (carry_>=25) {
            carry_-=25;
            tick_=(tick_+1)%320;
            if (haunt_) --haunt_;
            if (tick_==120 && !haunt_) haunt_=112;
        }
    }
    if (pixels_) draw();
}
void Scene::composeRows(int y,int count,uint16_t* out,bool swap) const {
    if (!out || !pixels_ || y<0 || y>=h_ || count<1 || count>h_-y) return;
    for (int j=y;j<y+count;j++) {
        const auto* row=pixels_.get()+(j*H/h_)*W;
        for (int i=0;i<w_;i++) {
            uint16_t c=row[i*W/w_];
            *out++=swap?uint16_t((c<<8)|(c>>8)):c;
        }
    }
}
void Scene::dot(int x,int y,uint16_t c) {
    if (unsigned(x)<W && unsigned(y)<H) pixels_[y*W+x]=c;
}
void Scene::box(int x,int y,int w,int h,uint16_t c) {
    int a=std::max(0,x),b=std::min(W+0,x+w);
    if (a>=b) return;
    for (int j=std::max(0,y);j<std::min(H+0,y+h);j++)
        std::fill(pixels_.get()+j*W+a,pixels_.get()+j*W+b,c);
}
void Scene::line(int x,int y,int u,int v,uint16_t c,int width) {
    int n=std::max(1,std::max(std::abs(x-u),std::abs(y-v)));
    for (int i=0;i<=n;i++) box(x+(u-x)*i/n-width/2,y+(v-y)*i/n-width/2,width,width,c);
}
void Scene::oval(int x,int y,int rx,int ry,uint16_t c) {
    for (int j=-ry;j<=ry;j++) {
        int r=int(rx*std::sqrt(1.f-float(j*j)/(ry*ry))+.4f);
        box(x-r,y+j,2*r+1,1,c);
    }
}
void Scene::garden(float p) {
    const auto& col=themes[theme_];
    const uint16_t plum=rgb(72,34,101),berry=rgb(183,54,104),cream=rgb(255,230,167);
    oval(32,112,112,37,plum); oval(199,109,102,40,plum);
    // A little cottage with a tiled roof and glowing windows.
    box(175,54,44,30,rgb(253,161,96));
    box(209,36,6,16,berry);
    box(208,35,8,2,cream);
    for (int j=0;j<=23;j++) {
        int r=j*5/4;
        box(197-r,32+j,2*r+1,1,j%5?berry:rgb(224,74,94));
    }
    for (int i=0;i<9;i++) oval(173+i*6,55,3,2,berry);
    oval(197,46,6,6,plum); oval(197,46,4,4,cream);
    box(197,42,1,9,plum); box(193,46,9,1,plum);
    for (int x:{181,212}) {
        box(x-4,61,9,11,plum); box(x-3,62,7,9,cream);
        line(x,62,x,71,plum); line(x-3,66,x+3,66,plum);
        box(x-5,72,11,2,berry);
    }
    oval(197,68,6,7,plum); box(191,68,13,16,plum); oval(201,73,1,1,gold);
    for (int side:{-1,1}) {
        int x=120+side*111;
        box(x-3,49,7,38,plum);
        for (int i=0;i<6;i++) {
            int a=x+int(11*std::cos(i*2.f)),b=49-i*4;
            oval(a,b,13,13,i%2?rgb(146,56,123):rgb(184,67,119));
            oval(a-3,b-4,3,2,rgb(237,115,125));
        }
    }
    // Lanterns hang from a gently curved string.
    for (int x=0;x<W;x++) {
        int y=4+(14400-(x-120)*(x-120))/1300;
        dot(x,y,plum);
        if (x%26==16) {
            int a=x+int(1.6f*std::sin(p*2+x));
            line(x,y,a,y+5,plum);
            oval(a,y+7,4,4,x%4?rgb(255,135,81):rgb(255,119,178));
            oval(a,y+7,2,3,cream); box(a-1,y+11,3,1,gold);
        }
    }
    box(0,83,W,52,plum);
    for (int x=0;x<W;x+=9) {
        int y=86+int(3*std::sin(x*.07f));
        oval(x,y,8,7,rgb(46,102,119));
        oval(x+2,y-2,3,2,rgb(79,152,138));
    }
    oval(120,147,205,54,rgb(33,32,79));
    for (int x:{14,53,185,221}) {
        int y=104+x%12,r=x%2?8:11;
        oval(x,y,4,8,cream);
        oval(x,y-7,r,r-2,berry);
        box(x-r,y-7,r*2+1,3,rgb(255,106,108));
        oval(x-3,y-10,2,2,cream); oval(x+4,y-8,1,1,cream);
    }
    for (int x=1;x<240;x+=13) {
        int y=122+int(3*std::sin(.051f*x+p));
        oval(x,y,5,3,rgb(38,99,110));
        oval(x+2,y-2,3,3,col.haze);
    }
}
void Scene::pumpkin(int cx,int cy,float p) {
    const auto& col=themes[theme_];
    int fire=int(20*std::sin(7*p)+12*std::sin(19*p)+7*std::sin(33*p));
    oval(cx,121,55,7,rgb(76,45,91));
    oval(cx,120,49,6,rgb(123+fire/2,58,87));
    oval(cx,119,43,5,rgb(62,28,67));
    oval(cx,104,34,14,rgb(75,16,12));
    // Curved ridged stem and tendril.
    for (int j=0;j<20;j++) {
        int x=cx-7+j*j/33;
        box(x,44+j,9+j/3,1,rgb(43,27,19));
        box(x+1,44+j,2,1,rgb(147,114,42));
        box(x+5,44+j,2,1,rgb(88,75,27));
    }
    oval(cx-3,44,5,2,rgb(187,151,66));
    for (int j=0;j<32;j++)
        dot(cx+16+int((10-.28f*j)*std::cos(j*.27f+3)),50+int((6-.16f*j)*std::sin(j*.27f+3)),rgb(159,133,44));
    // Draw overlapping ribs from the outer silhouette inwards.
    for (int l=3;l>=0;l--) for (int sign:{-1,1}) {
        if (!l && sign<0) continue;
        int rx=17-l,ry=33-(l*l+1)/2;
        for (int j=-ry;j<=ry;j++) {
            float v=float(j)/ry;
            int r=int(rx*std::sqrt(1-v*v)+.45f);
            int center=cx+sign*int(l*(12-3*v*v));
            for (int i=-r;i<=r;i++) {
                int shade=255-8*l-j-59*i*i/(r*r+1)-i*2;
                if (std::abs(i)==r) shade-=16;
                if (j<-10 && i<-r/3 && i>-r*3/4) shade+=24;
                dot(center+i,cy+j,rgb(shade,shade*shade/560+fire/7,20+shade/30));
            }
        }
    }
    float blink=std::max(0.f,1-std::abs(float(tick_)-76)/5);
    const uint16_t cocoa=rgb(69,29,53),pink=rgb(255,113,113);
    // Wide eyes with two catchlights and a brief blink.
    for (int side:{-1,1}) {
        int x=cx+side*20,y=cy-5;
        int h=int(10-9*blink);
        oval(x,y,9,h,cocoa);
        if (h>4) {
            oval(x-2,y-h/3,3,3,0xffff);
            oval(x+3,y+h/3,1,1,0xffff);
        }
        oval(x+side*8,cy+7,7,3,pink);
        for (int j:{-2,2}) line(x+side*8+j,cy+6,x+side*8+j-1,cy+8,rgb(255,189,147));
        for (int j=-4;j<=4;j++) dot(x+j,y-14+j*j/6,cocoa);
    }
    int smile=3+int(2*std::sin(p*3));
    for (int x=-13;x<=13;x++) {
        int top=cy+8-x*x/42;
        int bottom=cy+15+smile-(10+smile)*x*x/169;
        box(cx+x,top,1,bottom-top+1,cocoa);
        if (bottom>cy+14+x*x/19)
            box(cx+x,cy+14+x*x/19,1,bottom-cy-14-x*x/19,pink);
    }
    box(cx-5,cy+8,4,3,0xffff); box(cx+1,cy+8,4,3,0xffff);
    // A leaf and a little star on the stem.
    oval(cx-13,cy-37,10,4,rgb(74,169,88));
    line(cx-22,cy-38,cx-5,cy-36,rgb(180,227,99));
    oval(cx+13,cy-35,3,3,col.flame);
}
void Scene::draw() {
    float t=tick_/320.f,p=t*tau;
    const auto& col=themes[theme_];
    int mx=56+int(4*gx_),my=35+int(3*gy_);
    for (int y=0;y<90;y++) {
        uint16_t sky=blend(col.sky,col.haze,y*3);
        box(0,y,W,1,sky);
        for (int i=-48;i<=48;i++) {
            int r=i*i+(y-my)*(y-my);
            if (r<2304) dot(mx+i,y,blend(sky,col.moon,(2304-r)/18));
        }
    }
    for (int i=1;i<97;i++) {
        int x=(i*163+i*i*31)%239,y=(i*47+i*i*8)%68;
        int light=int(133+109*std::sin(p*3+i));
        dot(x,y,blend(col.sky,0xffff,light));
        if (i%9==0 && light>180) {
            line(x-1,y,x+1,y,col.moon); line(x,y-2,x,y+2,col.moon);
        }
    }
    oval(mx,my,25,25,col.moon);
    oval(mx-2,my-2,22,22,blend(col.moon,0xffff,85));
    for (int i=0;i<9;i++)
        oval(mx+int(16*std::cos(i*13.f)),my+int(15*std::sin(i*13.f)),2+i%4,2+i%3,col.moon);
    for (int k=0;k<8;k++) {
        int x=int((tick_+k*93)%320)-40,y=17+(k*37)%43;
        for (int j=-2;j<=2;j++) for (int i=-29;i<=29;i++) {
            if (unsigned(x+i)>=W) continue;
            auto& v=pixels_[(y+j)*W+x+i];
            v=blend(v,col.sky,std::max(0,64-2*std::abs(i)-20*std::abs(j)));
        }
    }
    for (int i=0;i<4;i++) {
        int x=int((tick_*7/8+i*107)%280)-20;
        int y=32+(i*29)%19+int(10*std::sin(p*2+i));
        int size=10+i%3*2;
        float flap=std::sin(p*(5+i%3)+i);
        uint16_t bat=rgb(69,35,111);
        oval(x,y,4,4,bat);
        for (int side:{-1,1}) {
            line(x+side,y,x+3*side,y-5,bat);
            for (int j=1;j<=size;j++) {
                float u=float(j)/size;
                int top=y+int(size*(flap*u*.66f-.28f*std::sin(u*tau*.5f)));
                int h=int(size*(1-u)*(.50f+.20f*std::cos(u*14)));
                box(x+side*j,top,1,1+h,bat);
            }
            dot(x+side*2,y,0xffff);
        }
    }
    garden(p);
    int ghost=haunt_;
    if (ghost) {
        float a=(112-ghost)/112.f;
        int x=45+int(11*std::sin(a*tau)),y=111-int(47*std::sin(a*tau*.5f));
        for (int i=-14;i<=14;i++) for (int j=-14;j<=18;j++) {
            if (j<0 && i*i+j*j>196) continue;
            if (j>14+3*std::sin(i*.61f+p*6)) continue;
            auto& v=pixels_[(y+j)*W+x+i];
            v=blend(v,rgb(235,251,255),int((234-std::abs(i)*4-j*2)*std::sin(a*tau*.5f)));
        }
        if (a>.16f && a<.84f) {
            for (int side:{-1,1}) {
                oval(x+side*6,y-3,2,3,ink);
                dot(x+side*6,y-4,0xffff);
                oval(x+side*9,y+1,3,1,rgb(255,154,183));
            }
            for (int j=-3;j<=3;j++) dot(x+j,y+4-j*j/4,ink);
        }
    }
    pumpkin(120+int(gx_*6),87+int(gy_*3+1.6f*std::sin(p*2)),p);
    for (int i=1;i<145;i++) {
        int x=i*113%W,y=118+i*31%19;
        if (x<68 || x>172) line(x,y,x+i%9-4,y-i%8,blend(ink,col.haze,70+i%34));
    }
    for (int i=0;i<29;i++) {
        float a=std::fmod(t+i*.317f,1.f);
        int x=(i*131+43)%230+5+int(4*std::sin(p*2+i));
        int y=124-int(a*(37+i%7*9));
        if (x>76 && x<164 && y<116) continue;
        dot(x,y,blend(ink,gold,int(255*std::sin(a*tau*.5f))));
    }
}
}

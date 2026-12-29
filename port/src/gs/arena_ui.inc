// A renderer-only snapshot; no game-owned pointers or input in the UI thread.
#include "../../include/arena_pair.h"
static std::mutex arenaMutex;
static int arenaState[56];
static ArenaPairFrame arenaPair;
static bool arenaHasPair;
#include <atomic>
static std::atomic<bool> arenaFull{false};
static std::atomic<int> arenaPixels{0};
extern "C" int Arena_AspectMilli(){
    return arenaFull.load()?arenaPixels.load():0;
}
extern "C" float Arena_PresentAspect(int w,int h,int fallback){
    if(w<=0 || h<=0)return fallback*.001f;
    float aspect=(float)w/h;
    arenaPixels.store(ImMax(1,(int)(aspect*1000+.5f)));
    return arenaFull.load()?aspect:fallback/1000.f;
}
extern "C" void Arena_PublishPair(const ArenaPairFrame *p){
    std::lock_guard<std::mutex> lock(arenaMutex);
    arenaState[0]=0;
    arenaHasPair=p!=nullptr;arenaFull.store(arenaHasPair);
    if(p)arenaPair=*p;
}

extern "C" void Arena_Publish(const int *data){
    std::lock_guard<std::mutex> lock(arenaMutex);
    arenaHasPair=false;arenaFull.store(data && data[0]);
    if(data)memcpy(arenaState,data,sizeof(arenaState));else arenaState[0]=0;
}
static bool arenaRead(int *data,ArenaPairFrame *pair=nullptr){
    std::lock_guard<std::mutex> lock(arenaMutex);
    if(arenaHasPair && pair){*pair=arenaPair;data[0]=0;return true;}
    if(!arenaState[0])return false;
    memcpy(data,arenaState,sizeof(arenaState));return true;
}
struct ArenaIcon {SDL_GPUTexture *tex;bool tried;};
#include "../../include/zw_badge.h"
static ArenaIcon arenaIcons[250];
static bool arenaLoaded;
struct ZwTexture {SDL_GPUTexture *tex;int n,frame;};
static ZwTexture arenaZw[4];
// Integrate the master image over the actual screen pixel, with alpha coverage.
// The accumulators are 64 bit even for the smallest supported cells.
static unsigned char *zwFiltered(int n){
    auto *out=(unsigned char*)malloc(n*n*4);
    if(!out)return nullptr;
    for(int y=0;y<n;++y)for(int x=0;x<n;++x){
        unsigned long long rgb[3]={},alpha=0;
        for(int j=y*256/n;j<((y+1)*256+n-1)/n;j++){
            unsigned h=ImMin((j+1)*n,(y+1)*256)-ImMax(j*n,y*256);
            for(int i=x*256/n;i<((x+1)*256+n-1)/n;i++){
                const auto *p=zwModern+4*(256*j+i);
                unsigned w=h*(ImMin((i+1)*n,(x+1)*256)-ImMax(i*n,x*256))*p[3];
                alpha+=w;
                for(int k=0;k<3;k++)rgb[k]+=(unsigned long long)p[k]*w;
            }
        }
        auto *q=out+4*(y*n+x);
        for(int k=0;k<3;k++)q[k]=alpha?(rgb[k]+alpha/2)/alpha:0;
        q[3]=(alpha+32768)/65536;
    }
    return out;
}
static void arenaBadge(ImDrawList *dl,ImVec2 a,ImVec2 b){
    const int side=ImMax(1,(int)roundf(b.x-a.x));
    const int n=ImClamp(side,16,256),frame=ImGui::GetFrameCount();
    ZwTexture *item=nullptr;
    for(auto &v:arenaZw)if(v.n==n && v.tex){item=&v;break;}
    if(!item){
        for(auto &v:arenaZw)if(!v.tex){item=&v;break;}
        if(!item)for(auto &v:arenaZw)if(frame-v.frame>4){
            Ui_TextureFree(v.tex);v={};item=&v;break;
        }
        if(item){
            auto *px=zwFiltered(n);
            if(!px)return;
            item->tex=Ui_Texture(px,n,n);
            item->n=n;arenaLoaded=true;
        }else{
            // Do not destroy a texture already referenced by this frame.
            item=arenaZw;
            for(auto &v:arenaZw)if(abs(v.n-n)<abs(item->n-n))item=&v;
        }
    }
    a=ImVec2(roundf(a.x),roundf(a.y));
    item->frame=frame;
    b=ImVec2(a.x+side,a.y+side);
    if(item->tex)dl->AddImage(ImTextureRef((ImTextureID)(intptr_t)item->tex),a,b);
}
struct R5Hero {SDL_GPUTexture *tex;int key;char path[700];int pack=-1;};
static R5Hero heroes[2];
struct ArenaModIcon {int size;char path[700];ArenaIcon icon;};
static ArenaModIcon arenaModIcons[128];
static unsigned arenaNextMod;
extern "C" int Port_PortraitRGBA(const char*,unsigned char*);
extern "C" int Port_RosterPortraitHD(int,const char*,unsigned char*,int*);
/* The disc's oval pictures of the maps (64 x 64, 8 bits), copied as the menu opens: the drawing side never reads the
   game's memory. The packets of a picture are always at the same place. */
static const unsigned kStageArt=5504;
static unsigned char arenaStageRaw[99][kStageArt];
static unsigned arenaStageSerial;
static struct {SDL_GPUTexture *tex,*hd;unsigned serial;int state,pack;} arenaStageTex[99]; // state: 0 HD not looked for, 1 being read, 2 settled
static struct {SDL_GPUTexture *tex;bool tried;} arenaAddedTex[99];
extern "C" {
#include "gs_texpack.h"
unsigned char *Port_StagePixels(int index);
}
// The colours of a replacement's first level (the ovals are cut out by the drawing: its alpha is not needed).
static unsigned char *arenaUnpack(const TexPackImage &img,bool clear=false){ // clear: with its transparency
    const unsigned w=img.w,h=img.h;
    if(!w||!h||w>4096||h>4096)return nullptr;
    auto out=(unsigned char*)malloc((size_t)w*h*4);
    if(!out)return nullptr;
    if(!img.format)memcpy(out,img.data[0],(size_t)w*h*4);
    else for(unsigned by=0,n=0;by<h;by+=4)for(unsigned bx=0;bx<w;bx+=4,n++){
        const unsigned char *b=img.data[0]+(img.format==1?n*8:n*16+8);
        const unsigned c0=b[0]|b[1]<<8,c1=b[2]|b[3]<<8;
        int c[4][3];
        for(int k=0;k<2;k++){
            const unsigned v=k?c1:c0;
            c[k][0]=(v>>11)*255/31;c[k][1]=((v>>5)&63)*255/63;c[k][2]=(v&31)*255/31;
        }
        const bool four=img.format!=1||c0>c1;
        for(int k=0;k<3;k++){
            c[2][k]=four?(2*c[0][k]+c[1][k])/3:(c[0][k]+c[1][k])/2;
            c[3][k]=four?(c[0][k]+2*c[1][k])/3:0;
        }
        for(unsigned y=0;y<4&&by+y<h;y++)for(unsigned x=0;x<4&&bx+x<w;x++){
            auto q=out+4*((by+y)*w+bx+x);const int *v=c[(b[4+y]>>(2*x))&3];
            q[0]=v[0];q[1]=v[1];q[2]=v[2];q[3]=255;
        }
        if(clear&&img.format>1){
            const unsigned char *s=b-8;
            uint64_t bits=0;for(int k=2;k<8;k++)bits|=(uint64_t)s[k]<<(8*(k-2));
            int g[8]={s[0],s[1]};
            for(int k=2;k<8;k++)g[k]=s[0]>s[1]?((8-k)*s[0]+(k-1)*s[1])/7:k<6?((6-k)*s[0]+(k-1)*s[1])/5:k==6?0:255;
            for(unsigned y=0;y<4&&by+y<h;y++)for(unsigned x=0;x<4&&bx+x<w;x++)
                out[4*((by+y)*w+bx+x)+3]=img.format==3?g[(bits>>(3*(4*y+x)))&7]:((s[2*y+x/2]>>(x&1?4:0))&15)*17;
        }
    }
    if(!clear)for(size_t i=0;i<(size_t)w*h;i++)out[4*i+3]=255;
    else{ // (the console's own scale: 128 is solid)
        unsigned char top=0;
        for(size_t i=0;i<(size_t)w*h;i++)top=ImMax(top,out[4*i+3]);
        if(top<=129)for(size_t i=0;i<(size_t)w*h;i++)out[4*i+3]=(unsigned char)ImMin(255,out[4*i+3]*2);
    }
    return out;
}
static SDL_GPUTexture *arenaAddedArt(int index){
    if((unsigned)index>=99)return nullptr;
    auto &t=arenaAddedTex[index];
    if(!t.tried){
        t.tried=true;arenaLoaded=true;
        if(auto px=Port_StagePixels(index))t.tex=Ui_Texture(px,512,512);
    }
    return t.tex;
}
extern "C" void Arena_CacheStageArt(const void *pack){
    if(!pack)return;
    std::lock_guard<std::mutex> lock(arenaMutex);
    auto at=(const unsigned char*)pack;
    unsigned next[101];
    memcpy(next,at,sizeof next);
    if(next[0]<99)return;
    for(int i=1;i<=99;i++){
        if(i<99&&next[i+1]-next[i]!=kStageArt)return;
    }
    for(int i=0;i<99;i++)memcpy(arenaStageRaw[i],at+next[i+1],kStageArt);
    ++arenaStageSerial;
}
static SDL_GPUTexture *arenaStageArt(int id){
    if((unsigned)id>=99)return nullptr;
    auto &t=arenaStageTex[id];
    if(t.hd)return t.hd;
    std::lock_guard<std::mutex> lock(arenaMutex);
    // The texture pack's picture of the map. It is read in the background: the disc's own one is shown until then.
    if(arenaStageSerial&&t.state<2){
        if(!t.state){
            unsigned char blocks[4096];unsigned clut[256];
            const unsigned char *data=arenaStageRaw[id]+0xC0,*pal=arenaStageRaw[id]+0x1140;
            for(int b=0;b<16;b++)for(int y=0;y<8;y++)for(int x=0;x<8;x++)
                memcpy(blocks+b*256+((y>>1)*16+(x>>1)*4+(y&1)*2+(x&1))*4,data+((b/4)*8+y)*128+(b%4)*32+x*4,4);
            for(int k=0;k<256;k++)memcpy(clut+k,pal+4*((k&0xE7)|((k&8)<<1)|((k&16)>>1)),4);
            t.pack=TexPack_FindArt(blocks,64,64,clut);
            t.state=t.pack<0?2:1;
        }
        if(t.state==1){
            TexPackImage img;
            const int got=TexPack_Get(t.pack,&img);
            if(got)t.state=2;
            if(got>0)if(auto px=arenaUnpack(img))t.hd=Ui_Texture(px,img.w,img.h);
            arenaLoaded=true;
            if(t.hd)return t.hd;
        }
    }
    if(t.tex)return t.tex;
    if(!arenaStageSerial||t.serial==arenaStageSerial)return nullptr;
    t.serial=arenaStageSerial;
    auto out=(unsigned char*)malloc(64*64*4);
    if(!out)return nullptr;
    const unsigned char *data=arenaStageRaw[id]+0xC0,*pal=arenaStageRaw[id]+0x1140;
    for(int y=0;y<64;y++)for(int x=0;x<64;x++){
        int turn=(((y+2)>>2)&1)*4,line=(((y&~3)>>1)+(y&1))&7;
        int v=data[(y&~15)*64+(x&~15)*2+line*128+((x+turn)&7)*4+((y>>1)&1)+((x>>2)&2)];
        int k=(v&0x18)==8?v+8:(v&0x18)==16?v-8:v;
        auto q=out+4*(64*y+x);
        memcpy(q,pal+4*k,3);q[3]=255;
    }
    t.tex=Ui_Texture(out,64,64);arenaLoaded=true;
    return t.tex;
}
static void arenaClear(){
    if(!arenaLoaded)return;
    for(auto &v:arenaZw){if(v.tex)Ui_TextureFree(v.tex);v={};}
    for(auto &t:arenaStageTex){if(t.tex)Ui_TextureFree(t.tex);if(t.hd)Ui_TextureFree(t.hd);t={};}
    for(auto &t:arenaAddedTex){if(t.tex)Ui_TextureFree(t.tex);t={};}
    for(auto &h:heroes){if(h.tex)Ui_TextureFree(h.tex);h={};}
    for(auto &ic:arenaIcons){if(ic.tex)Ui_TextureFree(ic.tex);ic={};}
    for(auto &m:arenaModIcons){if(m.icon.tex)Ui_TextureFree(m.icon.tex);m={};}
    arenaNextMod=0;arenaLoaded=false;
}
// A mod's texts are in the console's single-byte letters unless they were saved as UTF-8.
static void arenaText(char *s,size_t size){
    bool wide=true;
    for(auto p=(const unsigned char*)s;*p&&wide;){
        int more=*p<0x80?0:(*p&0xE0)==0xC0?1:(*p&0xF0)==0xE0?2:(*p&0xF8)==0xF0?3:-1;
        if(more<0)wide=false;
        for(p++;more>0;more--,p++)if((*p&0xC0)!=0x80){wide=false;break;}
    }
    if(wide)return;
    char out[256];size_t n=0;
    for(auto p=(const unsigned char*)s;*p&&n+3<sizeof out&&n+3<size;p++){
        if(*p<0x80)out[n++]=(char)*p;
        else{out[n++]=(char)(0xC0|*p>>6);out[n++]=(char)(0x80|(*p&63));}
    }
    out[n]=0;memcpy(s,out,n+1);
}
static bool arenaFighter(int id){return id>=0&&id<250&&(id<161||id>164);}
extern "C" void Port_ArenaRatings(int,int *,int *);
// Alpha-weighted area filtering from the original 256 x 512 artwork.
// Avoid selecting a single texel for each tiny roster pixel.
static SDL_GPUTexture *arenaPortrait(unsigned char *p,float pixels){
    int n=ImClamp((int)roundf(pixels),24,256);
    int top=0;
    for(;top<256;++top){
        int opaque=0;
        for(int x=0;x<256;x++)opaque+=p[4*(top*256+x)+3]>96;
        if(opaque>5)break;
    }
    top=ImMax(0,top-6);
    if(n==256)return Ui_Texture((unsigned char*)memmove(p,p+1024*top,256*1024),256,256);
    auto dst=(unsigned char*)malloc(n*n*4);
    if(!dst)return Ui_Texture(p,256,256);
    for(int y=0;y<n;y++)for(int x=0;x<n;x++){
        unsigned sum[4]={};
        for(int j=y*256/n;j<((y+1)*256+n-1)/n;j++)
        for(int i=x*256/n;i<((x+1)*256+n-1)/n;i++){
            auto q=p+4*((top+j)*256+i);
            unsigned w=(ImMin((i+1)*n,(x+1)*256)-ImMax(i*n,x*256))*
                       (ImMin((j+1)*n,(y+1)*256)-ImMax(j*n,y*256));
            sum[3]+=q[3]*w;
            for(int c=0;c<3;c++)sum[c]+=q[c]*q[3]*w;
        }
        auto d=dst+4*(y*n+x);
        d[3]=(sum[3]+32768)/65536;
        for(int c=0;c<3;c++)d[c]=sum[3]?sum[c]/sum[3]:0;
    }
    free(p);return Ui_Texture(dst,n,n);
}
template<class Pos> static void arenaTeleport(ImDrawList *dl,Pos pt,int phase,float cx,float cy,float radius,float top,float left,float right,float u){

    if(phase && phase<12){
        bool arrive=phase>0;
        float t=arrive?(phase-1)/10.f:(4+phase)/4.f;
        float pulse=arrive?(phase<3?.68f+.16f*phase:(1.f-t)*(1.f-t)):1.f-t*t;

        float spread=arrive?(.63f+t*.55f):(1.f-.44f*t);
        dl->PushClipRect(pt(left,top+13),pt(right,top+706),true);
        unsigned seed=0x21d691u;
        auto rand01=[&](){seed=1664525u*seed+1013904223u;return float(seed>>8)/16777216.f;};
        for(int i=0;i<94;i++){
            float rail=rand01()*2-1;
            float x=cx+rail*radius*spread;
            float direction=i%2?1.f:-1.f;
            float y=cy+(rand01()-.5f)*370 + direction*t*172;
            float len=(70+rand01()*260)*(1-.42f*fabsf(rail))*(.55f+.55f*pulse);
            float w=(.75f+rand01()*3.1f)*(1.15f-.55f*fabsf(rail))*pulse;
            if(w<.18f)continue;
            float bend=(rand01()-.5f)*3;
            int alpha=int((190+rand01()*65)*ImMin(1.f,pulse*1.8f));
            ImU32 c=IM_COL32(3,4,8,alpha);
            float low=ImMax(top+14.f,y-len),high=ImMin(top+705.f,y+len);
            if(high<=low)continue;
            float mid=ImClamp(y,low,high);
            if(i%8==0)dl->AddLine(pt(x+2,low),pt(x+2,high),IM_COL32(208,239,255,alpha/2),1.25f*u);
            dl->AddQuadFilled(pt(x+bend,low),pt(x+w,ImMax(low,mid-12)),pt(x-bend,high),pt(x-w,ImMin(high,mid+19)),c);
        }
        dl->PopClipRect();
    }
 }
// A mod's own teleport (vanish_log=, vanish_smoke=, vanish_flash=) with the drawings of the fights, over the model.
namespace ArenaFx {
typedef float f32;typedef int s32;typedef unsigned u32;typedef unsigned char u8;
#define Mathf_SinFast sinf
#define Mathf_CosFast cosf
#define EftMath_WrapAngle(a) (a)
#include "../../../include/battle/vanish_fx.h"
#undef Mathf_SinFast
#undef Mathf_CosFast
#undef EftMath_WrapAngle
static void quads(ImDrawList *dl,const VanishQuad *q,int n,ImVec2 at,float sx,float sy){
    const ImVec2 white=dl->_Data->TexUvWhitePixel;
    for(int i=0;i<n;i++){
        const unsigned first=dl->_VtxCurrentIdx;
        dl->PrimReserve(6,4);
        for(int k:{0,1,2,2,1,3})dl->PrimWriteIdx((ImDrawIdx)(first+k));
        for(int k=0;k<4;k++)dl->PrimWriteVtx(ImVec2(at.x+q[i].p[k][0]*sx,at.y-q[i].p[k][1]*sy),white,
            IM_COL32(q[i].c[k][0],q[i].c[k][1],q[i].c[k][2],q[i].c[k][3]*255/128));
    }
}
// phase as arenaTeleport; at: the fighter's middle; outer: -1 its free side is the left, 1 the right. 0 = it has none.
static bool draw(ImDrawList *dl,int phase,int own,int color,ImVec2 at,float tall,int outer,float u){
    if(!phase || !(own&(2|32|64)))return false;
    static VanishQuad q[VANISH_QUADS];
    const bool in=phase>0;
    const float t=in?float(phase-1):float(4+phase);
    if((own&32) && t<VANISH_GLOW_TICKS)quads(dl,q,VanishGlow_Build(q,t,in,tall,color,77u+unsigned(phase)),at,u,u);
    if((own&32) && in && t<VANISH_TRAIL_TICKS){
        const float way=tall*.72f; // it comes from its free side
        quads(dl,q,VanishTrail_Build(q,t,way,tall,color,5u),ImVec2(at.x+outer*way*u,at.y),-outer*u,u);
    }
    if((own&64) && in && t<VANISH_LOG_TICKS){
        const float fall=vfClamp((t-3)/13.f);
        quads(dl,q,VanishLog_Build(q,t,tall*.8f),ImVec2(at.x+outer*tall*.42f*u,at.y+tall*(.06f+.27f*fall*fall)*u),outer*u,u);
    }
    if((own&2) && t<14){
        u32 seed=31;int n=0;
        const float age=t/14.f,open=in?1.f:(t+1)/4.f;
        for(int i=0;i<10;i++){
            const float a=vfRand(&seed),b=vfRand(&seed),c=vfRand(&seed);
            n+=vfPuff(q+n,tall*(a-.5f)*(.42f+.45f*age),tall*(.95f*(i+b)/10.f-.48f+.08f*age),
                tall*(.13f+.06f*c)*(.75f+.5f*age),1.f,0xF0F0F0,.75f*open*(1-age)*(1-age));
        }
        quads(dl,q,n,at,u,u);
    }
    return true;
}
}
#include "arena_dual_ui.inc"
static void arenaDraw(const int *a) {
    auto *dl=ImGui::GetBackgroundDrawList();
    const float ox=gUiPresentX,oy=gUiPresentY,h=gUiPresentH,w=gUiPresentW;
    if(h<1||w<1)return;
    const float u=ImMin(w/1440.f,h/810.f),W=w/u,H=h/u;
    auto pt=[&](float x,float y){return ImVec2(ox+x*u,oy+y*u);};
    auto box=[&](float x,float y,float dx,float dy,ImU32 c,float r=6){dl->AddRectFilled(pt(x,y),pt(x+dx,y+dy),c,r*u);};
    auto frame=[&](float x,float y,float dx,float dy,ImU32 c,float t=1){dl->AddRect(pt(x,y),pt(x+dx,y+dy),c,7*u,0,t*u);};
    const ImU32 ink=IM_COL32(7,17,34,225),line=IM_COL32(162,202,241,100),blue=IM_COL32(96,232,255,255),gold=IM_COL32(255,205,67,255),paper=IM_COL32(245,248,255,255),dim=IM_COL32(179,197,226,255);
    ImFont *font=sFontBold?sFontBold:ImGui::GetFont();
    auto label=[&](float x,float y,float size,ImU32 col,const char *s,float align=0.f,float limit=600.f){
        float width=font->CalcTextSizeA(size*u,FLT_MAX,0,s).x/u;
        if(width>limit){size*=limit/width;width=limit;}
        x-=align*width;
        dl->AddText(font,size*u,pt(x+1,y+2),IM_COL32(0,0,12,190),s);
        dl->AddText(font,size*u,pt(x,y),col,s);
    };
    auto panel=[&](float x,float y,float dx,float dy){box(x+3,y+6,dx,dy,IM_COL32(0,0,0,89),10);box(x,y,dx,dy,ink,9);frame(x,y,dx,dy,line);};
    auto focus=[&](float x,float y,float width,float height,bool active){
        if(!active)return;
        frame(x,y,width,height,blue,2);
        box(x-2,y+18,5,32,blue,2);
    };
    int budget=3;
    auto icon=[&](int id,float x,float y,float size,bool selected){
        if(id==164)return;
        if(selected){box(x-4,y-4,size+8,size+8,gold,8);}
        box(x,y,size,size,selected?IM_COL32(165,83,22,255):IM_COL32(38,53,88,255));
        if(id==256)arenaBadge(dl,pt(x+1,y+1),pt(x+size-1,y+size-1));
        else if(arenaFighter(id)){
            ArenaIcon &ic=arenaIcons[id];
            if(!ic.tried&&budget>0){
                --budget;arenaLoaded=ic.tried=true;
                auto *p=(unsigned char*)malloc(256*512*4);
                if(p&&Port_ProfileRosterPortrait(id,p)){
                    ic.tex=arenaPortrait(p,size*u);
                }else free(p);
            }
            if(ic.tex)dl->AddImageRounded(ImTextureRef((ImTextureID)(intptr_t)ic.tex),pt(x,y),pt(x+size,y+size),ImVec2(0,0),ImVec2(1,1),IM_COL32_WHITE,6*u);
            else {char b[10];snprintf(b,sizeof b,"%02d",id);label(x+size/2,y+size*.33f,size*.29f,dim,b,.5f);}
        }else label(x+size*.5f,y+size*.29f,size*.38f,blue,id==161?"?":id==163?"+":"-",.5f);
        frame(x,y,size,size,selected?paper:line,selected?2:1);
    };
    dl->PushClipRect(pt(0,0),pt(W,H),true);
    dl->AddRectFilledMultiColor(pt(0,0),pt(W,190),0xbb160b06,0xcc160b06,0,0);
    dl->AddRectFilledMultiColor(pt(0,H-180),pt(W,H),0,0,0xb51d0d04,0xb51d0d04);
    float l=28,r=W-435,top=(H-810)*.5f;
    dl->AddRectFilledMultiColor(pt(0,0),pt(576,H),0x880c0804,0,0,0x880c0804);
    dl->AddRectFilledMultiColor(pt(W-490,0),pt(W,H),0,0x99160b04,0x99160b04,0);
    const int lang=f1_language();
    auto tr=[&](const char *es,const char *en,const char *ptbr){return lang==1?en:lang==2?ptbr:es;};
    char buf[128],name[128]={};
    if(!Port_ProfileRosterName(a[2],name,sizeof name)||!*name)snprintf(name,sizeof name,"%s %02d",tr("Luchador","Fighter","Lutador"),a[2]);
    char *form=strstr(name,", ");if(form){*form=0;form+=2;}
    int points=-1,mastery=-1;
    Port_ArenaRatings(a[2],&points,&mastery);
    panel(l,top+48,526,90);
    box(l+240,top+65,1,56,line,0);
    auto stat=[&](float x,const char *title,int value){
        label(x,top+61,16,blue,title,0,221);
        if(value>=0)snprintf(buf,sizeof buf,"%d pts",value);
        else snprintf(buf,sizeof buf,"%s",tr("Sin datos","No data","Sem dados"));
        label(x,top+86,value<0?21:29,value<0?dim:paper,buf,0,219);
    };
    stat(l+20,tr("MI CLASIFICACIÓN","MY RATING","MINHA CLASSIFICAÇÃO"),points);
    stat(l+261,tr("MI MAESTRÍA","MY MASTERY","MINHA MAESTRIA"),mastery);
    panel(l,top+158,526,420);
    focus(l,top+158,526,420,a[3]==0);
    label(l+18,top+171,21,a[3]==0?blue:paper,tr("PERSONAJES","FIGHTERS","PERSONAGENS"));
    snprintf(buf,sizeof buf,"%02d   /   %02d",a[5]+1,a[6]);label(l+503,top+173,17,blue,buf,1);
    for(int i=0;i<35;i++)icon(a[18+i],l+16+(i%7)*70,top+210+(i/7)*71,63,i==a[4]);
    box(l+509,top+211,4,346,0x60483627,2);
    box(l+509,top+211+287*a[5]/ImMax(1,a[6]-1),4,59,blue,2);
    panel(l,top+600,526,64);
    dl->AddCircle(pt(l+29,top+632),15*u,blue,28,2*u);
    dl->AddLine(pt(l+23,top+626),pt(l+35,top+638),blue,2*u);
    dl->AddLine(pt(l+35,top+626),pt(l+23,top+638),blue,2*u);
    const char *action=a[3]==5?tr("Confirmar traje","Confirm outfit","Confirmar traje"):
        a[3]==2?tr("Elegir ajuste","Select preset","Escolher ajuste"):
        a[3]==1?tr("Elegir forma","Choose form","Escolher forma"):tr("Elegir personaje","Choose fighter","Escolher personagem");
    label(l+56,top+620,21,paper,action,0,284);
    dl->AddTriangle(pt(l+375,top+621),pt(l+385,top+640),pt(l+365,top+640),0xffd8ec57,2.2f*u);
    label(l+400,top+620,21,paper,tr("Volver","Back","Voltar"));
    panel(r,top+43,407,130);
    label(r+18,top+56,17,blue,a[1]?tr("JUGADOR 2  /  COM","PLAYER 2  /  CPU","JOGADOR 2  /  CPU"):tr("JUGADOR 1","PLAYER 1","JOGADOR 1"));
    if(a[54]>0 && a[54]<100){
        snprintf(buf,sizeof buf,"%d DP",a[54]);
        label(r+388,top+55,18,gold,buf,1);
    }
    label(r+17,top+79,43,paper,name,0,372);
    label(r+18,top+132,22,gold,form?form:tr("Forma base","Base form","Forma base"),0,369);
    panel(r,top+188,407,146);
    focus(r,top+188,407,146,a[3]==1);
    label(r+18,top+203,22,a[3]==1?blue:paper,tr("Transformaciones","Transformations","Transformações"));
    int at=0;
    for(int i=0;i<a[10];++i)if(a[11+i]==a[2])at=i;
    snprintf(buf,sizeof buf,"%d / %d",at+1,a[10]);label(r+388,top+204,19,blue,buf,1);
    float step=ImMin(78.f,372.f/a[10]);
    for(int i=0;i<a[10];i++)icon(a[11+i],r+19+step*i,top+248,step-10,i==at);
    panel(r,top+349,407,232);
    focus(r,top+349,407,232,a[3]==2);
    panel(r,top+596,407,104);
    focus(r,top+596,407,104,a[3]==5);
    label(r+18,top+364,22,a[3]==2?blue:paper,tr("Personalización","Customization","Personalização"));
    for(int i=0;i<4;i++){
        float y=top+405+i*42;
        bool hit=a[7]==i;
        ImU32 c=hit?IM_COL32(34,108,175,240):IM_COL32(33,49,85,212);
        dl->AddQuadFilled(pt(r+21,y),pt(r+392,y),pt(r+384,y+35),pt(r+13,y+35),c);
        if(hit)dl->AddQuad(pt(r+21,y),pt(r+392,y),pt(r+384,y+35),pt(r+13,y+35),gold,2*u);
        dl->AddCircleFilled(pt(r+36,y+17),4*u,hit?gold:dim);
        snprintf(buf,sizeof buf,"%s %d",tr("Personal","Custom","Personalizado"),i);
        label(r+53,y+6,19,hit?paper:dim,i?buf:"Normal");
        snprintf(buf,sizeof buf,"%d",i);label(r+364,y+6,18,hit?paper:dim,buf,1);
    }
    label(r+18,top+609,21,a[3]==5?blue:paper,tr("Traje","Outfit","Traje"));
    if(a[9]>0&&a[9]<=12){
        snprintf(buf,sizeof buf,"%d / %d",a[8]+1,a[9]);label(r+388,top+609,19,blue,buf,1);
        float pitch=371.f/ImMax(a[9],6);
        for(int i=0;i<a[9];i++){
            bool on=i==a[8];box(r+18+pitch*i,top+644,pitch-4,36,on?gold:IM_COL32(41,63,99,255));
            snprintf(buf,sizeof buf,"%d",i+1);label(r+16+pitch*(i+.5f),top+650,20,on?ink:paper,buf,.5f);
        }
    }else label(r+18,top+645,20,dim,tr("Predeterminado","Default","Padrão"));
    // Phase is published with the selected model. Deterministic strokes do
    // not touch combat RNG or depend on the render thread's refresh rate.
    arenaTeleport(dl,pt,a[55],W*.539f,H*.54f,183,top,l+532,r-5,u);
    dl->PopClipRect();
}

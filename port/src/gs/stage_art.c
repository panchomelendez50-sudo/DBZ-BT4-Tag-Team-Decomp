/* PNG map art expressed as the game's native texture packets. The original
 * selector still draws its frame, cursor, transitions and text in their order. */
#include <SDL3/SDL.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#ifdef _WIN32
#include <windows.h>
#endif
#include "../../include/plat_stages.h"
#include "../port_addr.h"
static struct {int tried;unsigned chip,preview;} art[PORT_STAGE_MAX];
/* UI assets must survive rollback/boot-state restoration. Keep their bounded
 * lifetime cache outside both the PS2 heap and the saved low-memory arena. */
static unsigned art_alloc(unsigned bytes){
#ifdef _WIN32
    static uintptr_t next=0x60000000u;
    unsigned aligned=(bytes+0xFFFFu)&~0xFFFFu;
    while(next+aligned<0xE0000000u){
        void *p=VirtualAlloc((void*)next,aligned,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
        next+=aligned;if(p)return Port_Addr(p);
    }
#endif
    return 0;
}
static void w32(unsigned char *p,uint32_t n){memcpy(p,&n,4);}
static void w64(unsigned char *p,uint64_t n){memcpy(p,&n,8);}
static unsigned build(SDL_Surface *source,int preview){
    int w=preview?128:64,h=preview?256:64,count=preview?8:1;
    int pixels=w*h*4,packet=0x80+pixels,bytes=0x40+count*0x40+count*packet,i,x,y;
    SDL_Surface *image=SDL_ScaleSurface(source,preview?512:64,preview?512:64,SDL_SCALEMODE_LINEAR);
    if(!image)return 0;
    unsigned addr=art_alloc(bytes);unsigned char *base=Port_Ptr(addr);
    if(!addr){SDL_DestroySurface(image);return 0;}
    memset(base,0,bytes);w32(base,count);w32(base+4,0x10);w32(base+0x10,addr+0x40);
    for(i=0;i<count;++i){
        unsigned char *entry=base+0x40+i*0x40,*p=base+0x40+count*0x40+i*packet;
        int qwc=pixels/16,sx=preview?(i%4)*128:0,sy=preview?(i/4)*256:0;
        w32(entry,1);w32(entry+8,packet);w32(entry+0x10,pixels/256);w32(entry+0x18,w/64);
        w64(entry+0x30,((uint64_t)(w/64)<<14)|((uint64_t)(preview?7:6)<<26)|((uint64_t)(preview?8:6)<<30));
        w32(entry+0x38,Port_Addr(p));
        w32(p+12,0x50000000u|(qwc+7));
        w64(p+0x10,0x1000000000008003ull);w64(p+0x18,0xE);
        w64(p+0x28,0x51);w64(p+0x30,(uint64_t)w|((uint64_t)h<<32));w64(p+0x38,0x52);
        w64(p+0x48,0x53);w64(p+0x50,(uint64_t)qwc|0x8000ull|(2ull<<58));
        for(y=0;y<h;++y)for(x=0;x<w;++x){
            unsigned char *d=p+0x60+(y*w+x)*4;
            const unsigned char *s=(const unsigned char*)image->pixels+(sy+y)*image->pitch+(sx+x)*4;
            memcpy(d,s,3);d[3]=128;
            if(!preview){
                float dx=x-31.5f,dy=y-31.5f,r=sqrtf(dx*dx+dy*dy);
                d[3]=r>31.25f?0:r>30.5f?(unsigned char)((31.25f-r)*128/0.75f):128;
            }
        }
        w64(p+0x60+pixels,0x1000000000008001ull);w64(p+0x68+pixels,0xE);w64(p+0x78+pixels,0x3F);
    }
    SDL_DestroySurface(image);return preview?addr:addr+0x40;
}
/* The 3D selector's view of an added map kept as its picture: the game's own image, without any menu on it. */
extern void GsCapture_PhotoWant(void);
extern int GsCapture_PhotoSize(int *w,int *h);
extern int GsCapture_PhotoCrop(int x0,int y0,int x1,int y1,uint8_t *out,int ow,int oh);
void Port_MapPhotoStart(void){GsCapture_PhotoWant();}
int Port_MapPhotoSave(int index){ /* 0 not there yet, 1 saved, -1 failed */
    char path[600],part[616],old[616];int w,h,cw,ch,ok=0;SDL_PathInfo info;
    if(index<0||index>=PortStages_Count()||!PortStages_ImagePath(index,path,sizeof(path)))return -1;
    if(!GsCapture_PhotoSize(&w,&h))return 0;
    if(w<16||h<16)return -1;
    /* the middle 16:9 of the picture */
    cw=w;ch=h;if((int64_t)w*9>(int64_t)h*16)cw=h*16/9;else ch=w*9/16;
    int x=(int)((int64_t)(w-cw)*5000/w),y=(int)((int64_t)(h-ch)*5000/h);
    unsigned char *px=malloc(1280*720*4);if(!px)return -1;
    if(!GsCapture_PhotoCrop(x,y,10000-x,10000-y,px,1280,720)){free(px);return 0;}
    SDL_Surface *image=SDL_CreateSurfaceFrom(1280,720,SDL_PIXELFORMAT_RGBA32,px,1280*4);
    snprintf(part,sizeof(part),"%s.part",path);
    if(image){ok=SDL_SavePNG(image,part);SDL_DestroySurface(image);}
    free(px);
    if(ok&&SDL_GetPathInfo(path,&info)){
        /* the picture the map came with is kept, once */
        snprintf(old,sizeof(old),"%.*s (original).png",(int)strlen(path)-4,path);
        if(!SDL_GetPathInfo(old,&info))ok=SDL_RenamePath(path,old);
    }
    if(ok)ok=SDL_RenamePath(part,path);
    if(!ok){fprintf(stderr,"map art: could not save %s: %s\n",path,SDL_GetError());SDL_RemovePath(part);return -1;}
    fprintf(stderr,"map art: saved %s\n",path);
    memset(&art[index],0,sizeof(art[index])); /* (the original menu reads it again too) */
    return 1;
}
/* An added map's own PNG for the 3D selector: 512 x 512 RGBA (free it with free), NULL if it has none. */
unsigned char *Port_StagePixels(int index){
    char path[600];SDL_PathInfo info;SDL_Surface *png,*rgba,*image;unsigned char *out=NULL;
    if(index<0||index>=PortStages_Count()||!PortStages_ImagePath(index,path,sizeof(path))||
       !SDL_GetPathInfo(path,&info)||info.size>8*1024*1024)return NULL;
    png=SDL_LoadPNG(path);if(!png)return NULL;
    rgba=png->w<=2048&&png->h<=2048?SDL_ConvertSurface(png,SDL_PIXELFORMAT_RGBA32):NULL;
    SDL_DestroySurface(png);if(!rgba)return NULL;
    image=SDL_ScaleSurface(rgba,512,512,SDL_SCALEMODE_LINEAR);SDL_DestroySurface(rgba);if(!image)return NULL;
    out=malloc(512*512*4);
    if(out)for(int y=0;y<512;++y)memcpy(out+y*2048,(const unsigned char*)image->pixels+y*image->pitch,2048);
    SDL_DestroySurface(image);return out;
}
unsigned Port_StageArt(int stage,int kind){
    int index=stage-PORT_STAGE_FIRST;char path[600];SDL_Surface *png,*rgba;SDL_PathInfo info;
    if(index<0||index>=PortStages_Count()||kind<0||kind>1)return 0;
    if(!art[index].tried){
        art[index].tried=1;
        if(!PortStages_ImagePath(index,path,sizeof(path))||!SDL_GetPathInfo(path,&info))return 0;
        /* Bound both compressed and decoded size before asking the PNG loader. */
        if(info.size>8*1024*1024)return 0;
        {unsigned char head[24];SDL_IOStream *f=SDL_IOFromFile(path,"rb");
         if(!f)return 0;size_t n=SDL_ReadIO(f,head,sizeof(head));SDL_CloseIO(f);
         if(n!=24||memcmp(head,"\211PNG\r\n\032\n",8))return 0;
         unsigned w=(head[16]<<24)|(head[17]<<16)|(head[18]<<8)|head[19];
         unsigned h=(head[20]<<24)|(head[21]<<16)|(head[22]<<8)|head[23];
         if(!w||!h||w>2048||h>2048)return 0;}
        png=SDL_LoadPNG(path);if(!png){fprintf(stderr,"map art: unreadable PNG, native fallback: %s\n",path);return 0;}
        rgba=SDL_ConvertSurface(png,SDL_PIXELFORMAT_RGBA32);SDL_DestroySurface(png);if(!rgba)return 0;
        art[index].chip=build(rgba,0);art[index].preview=build(rgba,1);SDL_DestroySurface(rgba);
        fprintf(stderr,"map art: stage=%d native-chip=%d native-preview=%d path=%s\n",stage,art[index].chip!=0,art[index].preview!=0,path);
    }
    return kind?art[index].preview:art[index].chip;
}

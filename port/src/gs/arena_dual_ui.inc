// Shared geometry in 1440 x 810 logical units. Snap the left edges before
// mirroring. Both grids still read from left to right.
#include "../../include/bt4_damage.h"
#include "../../include/bt4_catalog.h"
extern "C" {
#include "../../include/plat_songs.h"
#include "../../include/plat_stages.h"
}
static void arenaDrawPair(const ArenaPairFrame &pair){
    if(gUiPresentW<1||gUiPresentH<1)return;
    auto *dl=ImGui::GetBackgroundDrawList();
    const auto oldFlags=dl->Flags;
    dl->Flags|=ImDrawListFlags_AntiAliasedFill|ImDrawListFlags_AntiAliasedLines;
    auto font=sFontBold?sFontBold:ImGui::GetFont();
    // The stage and transitions cover the viewport. The roster stays at arm's
    // reach and the six stage cards can expand up to 20:9.
    const float full=gUiPresentW/1440.f,uy=gUiPresentH/810.f;
    const float ux=ImMin(full,uy*(pair.map.visible?1.25f:1.f)),u=ImMin(ux,uy);
    const float inset=ImMax(0.f,(gUiPresentW-1440.f*ux)*.5f);
    auto screen=[&](float x,float y){return ImVec2(gUiPresentX+x*full,gUiPresentY+y*uy);};
    bool pinned[128]={};
    int budget=3, lang=f1_language();
    auto tr=[&](const char *es,const char *en,const char *pt){return lang==1?en:lang==2?pt:es;};
    const ImU32 paper=0xfff7f4ed,muted=0xffc4af98,gold=0xff54cbff,rule=0x695f4931;
    const ImU32 accent[2]={IM_COL32(80,225,255,255),IM_COL32(255,142,100,255)};
    auto p=[&](float x,float y){return ImVec2(gUiPresentX+inset+x*ux,gUiPresentY+y*uy);};
    auto box=[&](float x,float y,float w,float h,float cut,ImU32 c){
        dl->AddQuadFilled(p(x+cut,y),p(x+w,y),p(x+w-cut,y+h),p(x,y+h),c);
    };
    const ImU32 ink=IM_COL32(10,13,23,234),amber=IM_COL32(255,179,42,255);
    auto center=[&](float y,float sz,ImU32 c,const char *str){
        float width=font->CalcTextSizeA(sz*u,FLT_MAX,0,str).x;
        auto a=p(720,y);a.x-=width*.5f;a.y+=sz*(uy-u)*.5f;
        dl->AddText(font,sz*u,ImVec2(a.x+u,a.y+2*u),0xff000000,str);
        dl->AddText(font,sz*u,a,c,str);
    };
    auto glyph=[&](int side,float x,float y,int key,float r){
        auto c=p(x,y); r*=u;
        bool xbox=PortInput_XboxGlyphs(side);
        ImU32 col=xbox?(key==0?0xff68df79:key==1?gold:key==3?0xff6b6bff:0xffffbb60):(key==0?0xffffb668:key==1?0xffcbea62:key==3?0xff7a7aff:0xffcb8cff);
        dl->AddCircleFilled(c,r,0xff27190d,24);dl->AddCircle(c,r,col,24,1.7f*u);
        if(xbox){
            const char *str=key==0?"A":key==1?"Y":key==3?"B":"X";
            auto sz=font->CalcTextSizeA(r*1.52f,FLT_MAX,0,str);
            dl->AddText(font,r*1.52f,{c.x-sz.x/2,c.y-sz.y/2},col,str);
        }else{
            float d=r*.46f;
            ImVec2 a(c.x-d,c.y-d),b(c.x+d,c.y+d),h(c.x-d,c.y+d),j(c.x+d,c.y-d);
            if(key==0){dl->AddLine(a,b,col,2*u);dl->AddLine(h,j,col,2*u);}
            else if(key==3)dl->AddCircle(c,d*1.15f,col,20,2*u);
            else if(key==1)dl->AddTriangle({c.x,c.y-d*1.25f},h,b,col,2*u);
            else dl->AddRect(a,b,col,0,0,2*u);
        }
    };
    dl->AddRectFilledMultiColor(screen(0,0),screen(1440,155),0xd4100b09,0xd4100b09,0,0);
    const ImU32 floor=IM_COL32(11,58,82,pair.map.visible?150:255);
    dl->AddRectFilledMultiColor(screen(0,406),screen(1440,810),floor&0xffffff,floor&0xffffff,floor,floor);
    /* The look of the game's own character select: aqua ribbons with pale triangles, hexagonal portraits with a yellow
       cursor, bevelled blue and red name plates, yellow to orange titles with a black edge. */
    const ImU32 cream=IM_COL32(238,246,214,255),deep=IM_COL32(13,59,64,255),dark=IM_COL32(16,22,28,255),cursor=IM_COL32(255,242,0,255);
    const ImU32 plateTop[2]={IM_COL32(121,180,230,255),IM_COL32(243,154,146,255)};
    const ImU32 plateLow[2]={IM_COL32(40,89,159,255),IM_COL32(173,46,53,255)};
    auto shade=[&](int first,float y0,float y1,ImU32 a,ImU32 b){
        for(int i=first;i<dl->VtxBuffer.Size;i++){
            auto &v=dl->VtxBuffer[i];
            float t=ImClamp((v.pos.y-y0)/ImMax(1.f,y1-y0),0.f,1.f);
            ImU32 c=v.col&IM_COL32_A_MASK;
            for(int k=0;k<24;k+=8){
                float from=(float)((a>>k)&255),to=(float)((b>>k)&255);
                c|=(ImU32)(from+(to-from)*t+.5f)<<k;
            }
            v.col=c;
        }
    };
    auto edged=[&](ImVec2 at,float size,ImU32 c,bool warm,float edge,const char *str){
        static const float ring[8][2]={{-1,0},{1,0},{0,-1},{0,1},{-.7f,-.7f},{.7f,-.7f},{-.7f,.7f},{.7f,.7f}};
        for(auto &o:ring)dl->AddText(font,size,ImVec2(at.x+o[0]*edge,at.y+o[1]*edge),IM_COL32(18,10,8,255),str);
        int first=dl->VtxBuffer.Size;
        dl->AddText(font,size,at,warm?IM_COL32_WHITE:c,str);
        if(warm)shade(first,at.y+size*.12f,at.y+size*.92f,IM_COL32(255,242,110,255),IM_COL32(240,102,30,255));
    };
    auto bevel=[&](ImVec2 a,ImVec2 b,float cut,ImU32 c){
        ImVec2 v[8]={{a.x+cut,a.y},{b.x-cut,a.y},{b.x,a.y+cut},{b.x,b.y-cut},{b.x-cut,b.y},{a.x+cut,b.y},{a.x,b.y-cut},{a.x,a.y+cut}};
        dl->AddConvexPolyFilled(v,8,c);
    };
    auto plate=[&](ImVec2 a,ImVec2 b,float cut,int side,bool hot){
        auto in=[&](float d){return ImVec2(a.x+d*u,a.y+d*u);};
        auto out=[&](float d){return ImVec2(b.x-d*u,b.y-d*u);};
        bevel(a,b,cut*u,dark);
        bevel(in(3),out(3),(cut-2)*u,hot?cursor:cream);
        int first=dl->VtxBuffer.Size;
        bevel(in(6),out(6),(cut-4)*u,IM_COL32_WHITE);
        shade(first,a.y+6*u,b.y-6*u,plateTop[side],plateLow[side]);
    };
    auto ribbon=[&](ImVec2 a,ImVec2 b){
        const float h=b.y-a.y,rim=5*u;
        dl->AddRectFilled({a.x-3*u,a.y-3*u},{b.x+3*u,b.y+3*u},deep);
        dl->PushClipRect(a,b,true);
        dl->AddRectFilledMultiColor(a,b,IM_COL32(86,220,214,255),IM_COL32(86,220,214,255),IM_COL32(51,191,192,255),IM_COL32(51,191,192,255));
        for(float x=a.x;x<b.x;x+=92*u){
            dl->AddTriangleFilled({x,b.y},{x+34*u,b.y-52*u},{x+68*u,b.y},IM_COL32(233,242,196,82));
            dl->AddTriangleFilled({x+46*u,a.y},{x+114*u,a.y},{x+80*u,a.y+46*u},IM_COL32(141,240,228,82));
        }
        dl->AddRectFilled(a,{b.x,a.y+rim},IM_COL32(201,247,238,255));
        dl->AddRectFilled({a.x,a.y+h-rim},b,IM_COL32(201,247,238,255));
        for(float x=a.x;x<b.x;x+=62*u){
            dl->AddRectFilled({x,a.y},{x+28*u,a.y+rim},IM_COL32(242,243,184,255));
            dl->AddRectFilled({x+31*u,b.y-rim},{x+59*u,b.y},IM_COL32(242,243,184,255));
        }
        dl->PopClipRect();
    };
    /* The animations of the game's own menu movies, frame for frame at 60 a second (section 14, 23, 31 and 36 of the
       select screen's archive). fl_on_start: 4 frames. fl_on_loop: 24 frames one way and 25 back. fl_ok: the short dip
       of what was just confirmed, which then stays lit and still. */
    enum {OFF,ON,OK};
    struct Pulse {
        float f;     // frames since it began
        float chip;  // size of a portrait or a map: 1 to 1.2, 1.2 to 1.1 and back; confirmed 1.2, 1.1, 1.2
        float ring;  // the cursor over it when confirmed: 1.2, 1, 1.2
        float tri;   // 0 to 1 and back, what the loop swings on
        float lift;  // 1 = raised; a plate's letters go down 3 dots and up again when confirmed
    };
    static struct {int key,state,frame;double at;} beats[20];
    auto beat=[&](int slot,int key,int state){
        auto &b=beats[slot];
        const int frame=ImGui::GetFrameCount();
        const double now=ImGui::GetTime();
        const bool stale=frame-b.frame>1||frame<b.frame;
        if(stale||b.state!=state||(state==ON&&b.key!=key)){
            // Confirmed before this screen came up: it is already at rest.
            b.at=state==OK&&(stale||b.state!=ON)?now-1.:now;
            b.key=key;b.state=state;
        }
        b.frame=frame;
        Pulse q={(float)((now-b.at)*60.),1,1,0,0};
        if(state==ON){
            q.lift=ImMin(1.f,q.f/4.f);
            const float w=fmodf(ImMax(0.f,q.f-4.f),49.f);
            q.tri=w<24.f?w/24.f:(49.f-w)/25.f;
            q.chip=q.ring=1.f+.2f*q.lift-.1f*q.tri;
        }else if(state==OK){
            const float d=q.f<10.f?fabsf(5.f-q.f)/5.f:1.f;
            q.chip=1.1f+.1f*d;q.ring=1.f+.2f*d;
            q.lift=q.f<8.f?fabsf(4.f-q.f)/4.f:1.f;
        }
        return q;
    };
    auto slide=[&](int first,float x,float y){
        for(int i=first;i<dl->VtxBuffer.Size;i++){auto &v=dl->VtxBuffer[i].pos;v.x+=x;v.y+=y;}
    };
    // A plate's letters: they stretch upwards and downwards only, up to a quarter more.
    auto letters=[&](int first,float cy,const Pulse &q){
        for(int i=first;i<dl->VtxBuffer.Size;i++){auto &v=dl->VtxBuffer[i].pos;v.y=cy+(v.y-cy)*(1.f+.25f*q.tri);}
        slide(first,3*(1-q.lift)*u,3*(1-q.lift)*u);
    };
    const float bob=6.f*sinf(3.1415927f*(float)fmod(ImGui::GetTime()*60.,40.)/40.f);
    auto swell=[&](int first,ImVec2 c,float k){
        for(int i=first;i<dl->VtxBuffer.Size;i++){
            auto &v=dl->VtxBuffer[i].pos;
            v.x=c.x+(v.x-c.x)*k;v.y=c.y+(v.y-c.y)*k;
        }
    };
    // A small arrow of the same shape, pointing along (dx,dy).
    auto arrow=[&](ImVec2 c,float dx,float dy,int alpha){
        auto arm=[&](float w,float low,float tip,float in,float k,ImU32 col){
            const float s=.4f*u;
            auto at=[&](float across,float along){return ImVec2(c.x+(dx*along-dy*across)*s,c.y+(dy*along+dx*across)*s);};
            for(int m=-1;m<=1;m+=2)dl->AddQuadFilled(at(m*w,-low),at(0,tip),at(0,k),at(m*in,-low),col);
        };
        arm(31,17,21,9,-7,IM_COL32(18,10,8,alpha));
        arm(23,11,12,13,0,IM_COL32(255,242,110,alpha));
    };
    auto chevron=[&](ImVec2 c,float d){
        c.y-=d*bob*u;
        auto arm=[&](float w,float low,float tip,float in,float k,ImU32 col){
            dl->AddQuadFilled({c.x-w*u,c.y+low*d*u},{c.x,c.y-tip*d*u},{c.x,c.y-k*d*u},{c.x-in*u,c.y+low*d*u},col);
            dl->AddQuadFilled({c.x+w*u,c.y+low*d*u},{c.x,c.y-tip*d*u},{c.x,c.y-k*d*u},{c.x+in*u,c.y+low*d*u},col);
        };
        arm(28,13,15,14,-1,IM_COL32(26,20,16,255));
        arm(22,10,11,16,3,IM_COL32(201,191,148,255));
    };
    if(pair.map.visible){
        const auto &m=pair.map;
        // anchor 0 left, 1 centred; a text wider than its place is drawn smaller.
        auto text=[&](float x,float y,float width,float size,const char *s,bool warm=false,int anchor=0){
            float w=font->CalcTextSizeA(size*u,FLT_MAX,0,s).x,z=w>width*ux?size*u*width*ux/w:size*u;
            auto a=p(x,y);a.y+=(size*uy-z)*.5f;a.x-=anchor*.5f*ImMin(w,width*ux);
            edged(a,z,paper,warm,ImMax(1.f,z*.085f),s);
        };
        auto stage=[&](int id)->const char*{
            if(id==35)return tr("Aleatorio","Random","Aleatório");
            if(auto s=Bt4_StageLabel(id))return s;
            if(id>=99 && id<99+PortStages_Count())return PortStages_Name(id-99);
            return tr("Bloqueado","Locked","Bloqueado");
        };
        auto track=[&](int id)->const char*{
            if(id==24)return tr("Aleatorio","Random","Aleatório");
            if(auto s=Bt4_TrackLabel(id))return s;
            if(id>=256 && id<256+PortSongs_Count())return PortSongs_Name(id-256);
            return tr("Bloqueado","Locked","Bloqueado");
        };
        bool songs=m.focus==2;
        static int photoSerial;
        if(photoSerial!=m.photoSerial){ // an added map has a new picture
            photoSerial=m.photoSerial;
            for(auto &t:arenaAddedTex){if(t.tex)Ui_TextureFree(t.tex);t={};}
        }
        auto ease=[](int ticks,int span){float t=ImClamp(ticks/(float)span,0.f,1.f);return (1-t)*(1-t)*(1-t);};
        float enter=ease(m.clock,14),pop=ease(m.focusAge,9);
        int fade=m.ready?int(255*ease(m.age,10)):255;
        // The disc's own oval picture of a map, with the ring of the reel: yellow under the cursor.
        auto oval=[&](int id,ImVec2 c,float rx,float ry,bool hot){
            const float ring=(hot?4.f:3.f)*u;
            dl->AddEllipseFilled(c,{rx+ring+2*u,ry+ring+2*u},hot?IM_COL32(122,90,0,255):IM_COL32(12,52,68,255),0,48);
            dl->AddEllipseFilled(c,{rx+ring,ry+ring},hot?cursor:IM_COL32(232,251,255,255),0,48);
            dl->AddEllipseFilled(c,{rx,ry},IM_COL32(76,151,207,255),0,48);
            int icon=id>=0&&id<99&&Bt4_StageLabel(id)?id:id>=99&&id<99+PortStages_Count()?-1:36;
            const bool added=icon<0;
            if(auto tex=added?arenaAddedArt(id-99):arenaStageArt(icon)){
                // Only the inside of the disc's picture: it has a ragged edge of its own.
                ImVec2 v[48];
                for(int k=0;k<48;k++){float t=k*6.2831853f/48;v[k]={cosf(t),sinf(t)};}
                dl->PushTexture(ImTextureRef((ImTextureID)(intptr_t)tex));
                dl->PrimReserve(46*3,48);
                const unsigned at=dl->_VtxCurrentIdx;
                for(int k=0;k<46;k++){dl->PrimWriteIdx((ImDrawIdx)at);dl->PrimWriteIdx((ImDrawIdx)(at+k+1));dl->PrimWriteIdx((ImDrawIdx)(at+k+2));}
                for(auto &q:v)dl->PrimWriteVtx({c.x+q.x*(rx-1.5f*u),c.y+q.y*(ry-1.5f*u)},added?ImVec2(.5f+.49f*q.x,.5f+.49f*q.y):ImVec2(.504f+.455f*q.x,.488f+.395f*q.y),IM_COL32_WHITE);
                dl->PopTexture();
            }
            dl->AddEllipse(c,{rx-.5f*u,ry-.5f*u},IM_COL32(40,89,159,255),0,48,2.5f*u);
        };
        auto strip=[&](float y,float h,float half,float solid){
            const ImU32 bar=IM_COL32(23,32,90,224),clear=IM_COL32(23,32,90,0);
            dl->AddRectFilledMultiColor(p(720-half,y),p(720-solid,y+h),clear,bar,bar,clear);
            dl->AddRectFilled(p(720-solid,y),p(720+solid,y+h),bar);
            dl->AddRectFilledMultiColor(p(720+solid,y),p(720+half,y+h),bar,clear,clear,bar);
        };
        dl->AddRectFilled(screen(0,0),screen(1440,810),IM_COL32(12,52,92,fade));
        if(!m.ready){
            for(int i=0;i<17;i++){
                float y=5+i*34, x=(i*193+6*m.clock)%1830-390;
                dl->AddRectFilled(screen(0,y),screen(1440,y+32),i%2?IM_COL32(47,134,208,40):IM_COL32(51,191,192,44));
                float l=ImMax(3.f,x),r=ImMin(1437.f,x+388);
                if(r>l+5)dl->AddRectFilled(screen(l,y),screen(r,y+3),i%3?IM_COL32(141,240,228,130):IM_COL32(255,242,110,220));
            }
            if(!songs)oval(m.stage,p(720,288),170*u,106*u,false);
        }
        dl->AddRectFilledMultiColor(screen(0,430),screen(1440,810),IM_COL32(8,40,66,0),IM_COL32(8,40,66,0),IM_COL32(8,40,66,215),IM_COL32(8,40,66,215));
        strip(16-40*enter,58,300,180);
        text(720,24-40*enter,340,41,songs?tr("MÚSICA","MUSIC","MÚSICA"):tr("SELECCIÓN DE MAPA","STAGE SELECT","SELEÇÃO DE CENÁRIO"),true,1);
        char note[120];
        if(!songs && !m.ready)for(int j=0;j<2;j++){
            int id=pair.p[j].v[2];char fighter[96]={};
            if(!arenaFighter(id))continue;
            if(pair.p[j].name[0]){snprintf(fighter,sizeof fighter,"%.63s",pair.p[j].name);arenaText(fighter,sizeof fighter);}
            else if(!Port_ProfileRosterName(id,fighter,sizeof fighter))continue;
            float x=j?1120:30;
            plate(p(x,262),p(x+290,312),12,j,false);
            text(x+145,274,256,25,fighter,false,1);
        }
        // The name of the map over its reel.
        strip(488,66,560,300);
        text(720,494,880,50,stage(m.stage),true,1);
        const float top=566+60*enter,low=top+154;
        ribbon({screen(0,0).x-4*u,p(0,top).y},{screen(1440,0).x+4*u,p(0,low).y});
        for(int j=0;j<6;j++){
            if(m.grid[j]<0)continue;
            bool hot=m.col==j && !m.focus;
            const float x=112+j*200;
            int first=dl->VtxBuffer.Size;
            oval(m.grid[j],p(x,top+53),76*u,43*u,hot);
            if(hot)swell(first,p(x,top+53),beat(16,m.row*6+j,m.confirmed?OK:ON).chip);
            char title[100];snprintf(title,sizeof title,"%s",stage(m.grid[j]));
            char *part=strstr(title," (");
            if(part){*part=0;part+=2;char *end=strchr(part,')');if(end)*end=0;}
            text(x,top+(part?103:112),188,21,title,hot,1);
            if(part)text(x,top+125,188,18,part,hot,1);
        }
        if(m.rows>1){
            chevron(p(612,top-3),1);chevron(p(612,low+4),-1);
            snprintf(note,sizeof note,"%s  %d / %d",tr("Fila","Row","Fila"),m.row+1,m.rows);
            text(656,low+10,180,21,note);
        }
        // Music, at the end of the row: the round note and the song's name on the reel's bronze bar.
        {
            const bool hot=m.focus!=0;
            const Pulse q=beat(17,1,m.focus==1?ON:m.focus==2?OK:OFF);
            const float y0=low+7,y1=low+41;
            const auto a=p(800,y0),b=p(1290,y1),c=p(1322,top+76);
            dl->AddRectFilled({c.x-13*u,c.y},{c.x+13*u,b.y},IM_COL32(27,18,16,255));
            dl->AddRectFilled({c.x-9*u,c.y},{c.x+9*u,b.y},IM_COL32(95,130,133,255));
            for(int k=0;k<4;k++)dl->AddRectFilled({c.x-9*u,c.y+(44+k*14)*u},{c.x+9*u,c.y+(50+k*14)*u},IM_COL32(217,181,146,255));
            const ImVec2 end={c.x+36*u,b.y};
            bevel({a.x-3*u,a.y-3*u},{end.x+3*u,end.y+3*u},9*u,IM_COL32(27,18,16,255));
            int first=dl->VtxBuffer.Size;
            bevel(a,end,7*u,IM_COL32_WHITE);
            shade(first,a.y,b.y,hot?IM_COL32(255,242,110,255):IM_COL32(217,181,146,255),hot?IM_COL32(233,170,30,255):IM_COL32(125,90,69,255));
            const ImVec2 i0={a.x+5*u,a.y+5*u},i1={end.x-5*u,b.y-5*u};
            dl->AddRectFilled(i0,i1,IM_COL32(201,176,155,255));
            dl->PushClipRect(i0,i1,true);
            const float wide=(i1.y-i0.y)*.95f;
            for(float x=i0.x;x<i1.x;x+=wide)dl->AddTriangleFilled({x,i0.y},{x+wide,i0.y},{x+wide*.5f,i1.y},IM_COL32(181,105,92,255));
            dl->PopClipRect();
            for(int j=0;j<6;j++){
                float h=6+((j*17)%15)*(m.preview?.72f+.28f*sinf(.23f*m.clock+j):.7f);
                dl->AddRectFilled({a.x+(14+6*j)*u,b.y-(7+h)*u},{a.x+(18+6*j)*u,b.y-7*u},IM_COL32(27,18,16,255));
            }
            first=dl->VtxBuffer.Size;
            text(858,y0+5,424,24,track(m.tracks[2]),hot);
            if(hot)letters(first,(a.y+b.y)*.5f,q);
            const float r=41*u;
            const int note0=dl->VtxBuffer.Size;
            dl->AddCircleFilled(c,r+3*u,IM_COL32(27,18,16,255),48);
            dl->AddCircleFilled(c,r,hot?IM_COL32(255-63*q.tri,242-60*q.tri,0,255):IM_COL32(217,181,146,255),48);
            first=dl->VtxBuffer.Size;
            dl->AddCircleFilled(c,r-5*u,IM_COL32_WHITE,48);
            shade(first,c.y-r,c.y+r,IM_COL32(236,240,236,255),IM_COL32(120,126,124,255));
            // A quaver.
            const ImU32 black=IM_COL32(20,16,18,255);
            first=dl->VtxBuffer.Size;
            dl->AddEllipseFilled({c.x-7*u,c.y+15*u},{11*u,8*u},black,-.35f,24);
            dl->AddRectFilled({c.x-.5f*u,c.y-23*u},{c.x+4*u,c.y+14*u},black);
            dl->AddQuadFilled({c.x+4*u,c.y-23*u},{c.x+18*u,c.y-6*u},{c.x+13*u,c.y+7*u},{c.x+4*u,c.y-10*u},black);
            if(m.focus==1){ // the note rocks, 15 degrees to each side
                const float turn=.2618f*q.lift*(1-2*q.tri),cs=cosf(turn),sn=sinf(turn);
                for(int k=first;k<dl->VtxBuffer.Size;k++){
                    auto &v=dl->VtxBuffer[k].pos;const float dx=v.x-c.x,dy=v.y-c.y;
                    v={c.x+dx*cs+dy*sn,c.y-dx*sn+dy*cs};
                }
            }
            if(hot)slide(note0,3*(1-q.lift)*u,3*(1-q.lift)*u);
        }
        if(songs){
            const float x0=722+25*pop;
            ribbon(p(x0,108),p(x0+676,474));
            for(int k=0;k<5;k++){
                bool hot=k==2;
                float y=126+66.5f*k+12*m.dir*ease(m.moveAge,6);
                plate(p(x0+(hot?14:32),y),p(x0+(hot?662:644),y+60),13,hot?1:0,hot);
                snprintf(note,sizeof note,"%03d",(m.cursor+m.count*2+k-2)%ImMax(1,m.count)+1);
                text(x0+52,y+19,60,22,note,hot);
                text(x0+118,y+(hot?14:16),hot?524:508,hot?31:27,track(m.tracks[k]));
            }
            chevron(p(x0+338,105),1);chevron(p(x0+338,477),-1);
        }
        // An added map: its view can be moved and kept as its picture.
        if(!songs && !m.focus && m.ready && m.stage>=99 && !m.confirmed){
            strip(84,m.photo?40:70,520,330);
            if(m.photo)text(720,92,900,24,m.photo==1?tr("Guardando...","Saving...","Salvando..."):m.photo==2?tr("Imagen del mapa guardada","Map picture saved","Imagem do mapa salva"):tr("No se pudo guardar la imagen","The picture could not be saved","Não foi possível salvar a imagem"),m.photo==2,1);
            else{
                const bool xbox=PortInput_XboxGlyphs(0);
                snprintf(note,sizeof note,"%s",xbox?tr("Stick derecho: girar      LT / RT: distancia      LB / RB: altura","Right stick: turn      LT / RT: distance      LB / RB: height","Analógico direito: girar      LT / RT: distância      LB / RB: altura"):
                    tr("Stick derecho: girar      L2 / R2: distancia      L1 / R1: altura","Right stick: turn      L2 / R2: distance      L1 / R1: height","Analógico direito: girar      L2 / R2: distância      L1 / R1: altura"));
                text(720,90,980,21,note,false,1);
                const char *keep=tr("Usar esta vista como imagen del mapa","Use this view as the map's picture","Usar esta vista como imagem do mapa");
                const float wide=font->CalcTextSizeA(21*u,FLT_MAX,0,keep).x/ux;
                glyph(0,720-wide*.5f-4,134,2,12);
                text(720-wide*.5f+18,123,980,21,keep);
            }
        }
        dl->AddRectFilled(screen(0,767),screen(1440,810),deep);
        dl->AddRectFilled(screen(0,770),screen(1440,810),IM_COL32(29,95,128,255));
        const char *action=songs?tr("Elegir","Select","Escolher"):m.focus?tr("Abrir música","Open music","Abrir música"):tr("Elegir mapa","Select stage","Escolher mapa");
        const char *tip=songs?tr("Arriba / Abajo    Escuchar","Up / Down    Listen","Cima / Baixo    Ouvir"):m.focus?tr("Izquierda / Derecha    Volver al mapa","Left / Right    Back to stage","Esquerda / Direita    Voltar ao mapa"):tr("Música al final de la fila","Music at the end of the row","Música no fim da fila");
        // Center the complete hint strip in pixels, keeping button art circular on wide displays.
        const char *back=songs?tr("Cancelar","Cancel","Cancelar"):tr("Volver","Back","Voltar");
        const float radius=15.f, gap=28.f, pad=9.f;
        auto measure=[&](const char *str){return font->CalcTextSizeA(22*u,FLT_MAX,0,str).x;};
        float pen=(1440.f*ux-measure(tip)-measure(action)-measure(back)-(2*gap+4*radius+2*pad)*u)*.5f;
        auto hint=[&](const char *str){
            ImVec2 pos=p(0,790);pos.x+=pen;pos.y-=11*u;
            edged(pos,22*u,paper,false,1.9f*u,str);
            pen+=measure(str);
        };
        auto button=[&](int key){
            pen+=(gap+radius)*u;
            glyph(0,pen/ux,790,key,radius);
            pen+=(radius+pad)*u;
        };
        hint(tip);button(0);hint(action);button(1);hint(back);
        if(m.exitTick){
            float t=ImMin(1.f,m.exitTick/18.f);
            dl->AddRectFilled(screen(0,0),screen(1440,810),IM_COL32(0,0,0,int(255*t*t*(3-2*t))));
            float wipe=1570*t;
            if(wipe<=130.f)dl->AddTriangleFilled(screen(0,0),screen(wipe,0),screen(0,810*wipe/130),0xff000000);
            else if(wipe<1570.f)dl->AddQuadFilled(screen(0,0),screen(ImMin(wipe,1440.f),0),screen(wipe-130,810),screen(0,810),0xff000000);
        }
        dl->Flags=oldFlags;
        return;
    }
    if(inset>0.f){
        dl->AddRectFilledMultiColor(screen(0,3),p(0,462),0,IM_COL32(47,134,208,160),IM_COL32(47,134,208,160),0);
        dl->AddRectFilledMultiColor(p(1440,3),screen(1440,462),IM_COL32(224,80,74,160),0,0,IM_COL32(224,80,74,160));
        dl->AddRectFilledMultiColor(screen(0,462),p(0,650),0,IM_COL32(47,134,208,160),0,0);
        dl->AddRectFilledMultiColor(p(1440,462),screen(1440,650),IM_COL32(224,80,74,160),0,0,0);
    }
    {
        const ImU32 bar=IM_COL32(23,32,90,224),clear=IM_COL32(23,32,90,0);
        dl->AddRectFilledMultiColor(p(420,16),p(540,74),clear,bar,bar,clear);
        dl->AddRectFilled(p(540,16),p(900,74),bar);
        dl->AddRectFilledMultiColor(p(900,16),p(1020,74),bar,clear,clear,bar);
        const char *str=pair.p[0].team?tr("SELECCIÓN DE EQUIPOS","TEAM SELECT","SELEÇÃO DE EQUIPES"):tr("SELECCIÓN DE PERSONAJE","CHARACTER SELECT","SELEÇÃO DE PERSONAGEM");
        auto at=p(720,24);at.x-=font->CalcTextSizeA(41*u,FLT_MAX,0,str).x*.5f;at.y+=41*(uy-u)*.5f;
        edged(at,41*u,0,true,3.5f*u,str);
    }
    bool single=pair.p[1].v[1]==-1;
    for(int side=0;side<(single?1:2);side++){
        const auto &f=pair.p[side]; const int *a=f.v;
        const ImU32 color=accent[side];
        float origin=side?915:34;
        auto pt=[&](float x,float y){return p(origin+x,y);};
        auto fill=[&](float x,float y,float w,float h,ImU32 c,float r=0){
            dl->AddRectFilled(pt(x,y),pt(x+w,y+h),c,r*u);
        };
        auto label=[&](float x,float y,float size,ImU32 c,const char *s,int anchor=0,float limit=330,bool warm=false){
            char buf[240];
            auto width=[&](const char *z){return font->CalcTextSizeA(size*u,FLT_MAX,0,z).x/u;};
            if(width(s)>limit){
                snprintf(buf,sizeof buf,"%s",s);
                int n=(int)strlen(buf);
                while(n>0){
                    do {--n;}while(n && ((unsigned char)buf[n]&192)==128);
                    if(n>235)continue;
                    strcpy(buf+n,"...");
                    if(width(buf)<=limit)break;
                }
                s=buf;
            }
            auto at=pt(x,y);
            at.x-=anchor*.5f*width(s)*u;
            at.y+=size*(uy-u)*.5f;
            edged(at,size*u,c,warm,ImMax(1.f,size*.085f*u),s);
        };
        auto panel=[&](float x,float y,float w,float h){ribbon(pt(x,y),pt(x+w,y+h));};
        auto tag=[&](float x,float y,float w,float h,float cut,bool hot=false){plate(pt(x,y),pt(x+w,y+h),cut,side,hot);};
        auto hexagon=[&](ImVec2 c,float r,float h,ImVec2 *v){
            v[0]={c.x-r,c.y};v[1]={c.x-.55f*r,c.y-h};v[2]={c.x+.55f*r,c.y-h};v[3]={c.x+r,c.y};v[4]={c.x+.55f*r,c.y+h};v[5]={c.x-.55f*r,c.y+h};
        };
        char buf[128],name[128]={},title[128]={};
        ImU32 rimColor=cursor;
        auto picture=[&](int index,int id,float x,float y,bool selected,int sz){
            if(id==164||id==162||id<0)return;
            auto mid=pt(x+sz*.5f,y+sz*.5f);
            const float wide=sz*.57f*u,tall=sz*.5f*u,step=ImClamp(sz/52.f,.7f,1.5f)*u,rim=(selected?3.f:1.f)*step;
            auto corner=[&](float inset){float d=(inset-sz*.5f)*u;return ImVec2(mid.x+d,mid.y+d);};
            ImVec2 hx[6];
            hexagon(mid,wide+2*step,tall+1.5f*step,hx);dl->AddConvexPolyFilled(hx,6,selected?IM_COL32(122,90,0,255):IM_COL32(12,52,68,255));
            hexagon(mid,wide+step,tall,hx);dl->AddConvexPolyFilled(hx,6,selected?rimColor:IM_COL32(232,251,255,255));
            hexagon(mid,wide-rim,tall-rim-step,hx);dl->AddConvexPolyFilled(hx,6,side?IM_COL32(238,90,92,255):IM_COL32(76,151,207,255));
            hexagon(mid,wide-4*step,tall-5*step,hx);dl->AddConvexPolyFilled(hx,6,IM_COL32(143,214,228,255));
            // The portrait fills the hexagon: two trapezoids, each point with the picture's own place there.
            auto photo=[&](SDL_GPUTexture *tex){
                auto ref=ImTextureRef((ImTextureID)(intptr_t)tex);
                ImVec2 base=corner(1.f),t[6];
                const float span=(sz-2)*u;
                for(int k=0;k<6;k++)t[k]={ImClamp((hx[k].x-base.x)/span,0.f,1.f),ImClamp((hx[k].y-base.y-u)/span,0.f,1.f)};
                dl->AddImageQuad(ref,hx[0],hx[1],hx[2],hx[3],t[0],t[1],t[2],t[3]);
                dl->AddImageQuad(ref,hx[3],hx[4],hx[5],hx[0],t[3],t[4],t[5],t[0]);
                dl->AddPolyline(hx,6,side?IM_COL32(238,90,92,255):IM_COL32(76,151,207,255),1.5f*step,ImDrawFlags_Closed);
            };
            if(id==256){arenaBadge(dl,corner(sz*.14f),corner(sz*.86f));return;}
            if(id==258){ // the mods' random: their badge behind the question mark
                arenaBadge(dl,corner(sz*.14f),corner(sz*.86f));
                label(x+sz*.5f,y+sz*.5f-15*sz/52.f,30*sz/52.f,paper,"?",1,36,selected);return;
            }
            if(id==257){label(x+sz*.5f,y+sz*.5f-15*sz/52.f,30*sz/52.f,paper,"?",1,36,selected);return;}
            // One size for every row: the cells grow and shrink with the cursor.
            int pixels=ImClamp((int)roundf(((id>=1024&&index>=35&&sz<40?sz:96)-6)*u),24,256);
            if(id>=1024 && f.art[index][0]){
                const char *path=f.art[index];
                ArenaModIcon *item=nullptr;
                for(auto &m:arenaModIcons)if(m.size==pixels&&!strcmp(path,m.path)){item=&m;break;}
                if(!item && budget>0){
                    --budget;
                    while(pinned[arenaNextMod%128])++arenaNextMod;
                    item=&arenaModIcons[arenaNextMod++%128];
                    if(item->icon.tex)Ui_TextureFree(item->icon.tex);
                    item->size=pixels;item->icon={};arenaLoaded=true;
                    snprintf(item->path,sizeof item->path,"%s",path);
                    auto p=(unsigned char*)malloc(256*512*4);
                    if(p&&Port_PortraitRGBA(path,p))item->icon.tex=arenaPortrait(p,pixels);
                    else free(p);
                }
                if(item && item->icon.tex){
                    pinned[item-arenaModIcons]=true;
                    photo(item->icon.tex);
                    return;
                }
            }
            if(arenaFighter(id)){
                auto &ic=arenaIcons[id];
                if(!ic.tried && budget>0){
                    --budget;arenaLoaded=ic.tried=true;
                    auto p=(unsigned char*)malloc(256*512*4);
                    if(p && Port_ProfileRosterPortrait(id,p))ic.tex=arenaPortrait(p,pixels);
                    else free(p);
                }
                if(ic.tex){
                    photo(ic.tex);
                    return;
                }
                snprintf(buf,sizeof buf,"%02d",id);
            }else if(id>=1024)snprintf(buf,sizeof buf,"Z%d",id-1023);
            else snprintf(buf,sizeof buf,"%s",id==161?"?":id==163?"KEY":id==162?"X":"-");
            label(x+sz*.5f,y+sz*.5f-9,16,paper,buf,1,36,selected);
        };
        auto chip=[&](int index,int id,float x,float y,bool selected,int sz=42){
            picture(index,id,x,y,selected,sz);
            if(index<0||index>=42||id<0||id==164||id==162)return;
            const float step=ImClamp(sz/52.f,.7f,1.5f);
            if(f.dim[index]){ // the team cannot take it
                ImVec2 hx[6];
                hexagon(pt(x+sz*.5f,y+sz*.5f),(sz*.57f-4*step)*u,(sz*.5f-5*step)*u,hx);
                dl->AddConvexPolyFilled(hx,6,IM_COL32(6,26,36,165));
            }
            if(f.dp[index]>0){
                char cost[16];snprintf(cost,sizeof cost,"%d",f.dp[index]);
                label(x+sz*.5f,y+sz-18*step,19*step,f.dim[index]?IM_COL32(255,120,104,255):paper,cost,1,40,!f.dim[index]);
            }
        };
        // What tells the chosen cell at a glance: a thick yellow edge and the player's own flag over it.
        auto halo=[&](float x,float y,float sz){
            ImVec2 hx[6];
            hexagon(pt(x,y),(sz*.57f+3)*u,(sz*.5f+3)*u,hx);
            dl->AddPolyline(hx,6,dark,9*u,ImDrawFlags_Closed);
            dl->AddPolyline(hx,6,cursor,5.5f*u,ImDrawFlags_Closed);
        };
        auto flag=[&](float x,float y,float sz){
            const float top=y-sz*.5f-21;
            const ImVec2 v[5]={pt(x-22,top),pt(x+22,top),pt(x+22,top+17),pt(x,top+28),pt(x-22,top+17)};
            dl->AddConvexPolyFilled(v,5,side?IM_COL32(214,48,52,255):IM_COL32(36,96,200,255));
            dl->AddPolyline(v,5,dark,5*u,ImDrawFlags_Closed);
            dl->AddPolyline(v,5,cursor,2.5f*u,ImDrawFlags_Closed);
            label(x,top,18,paper,side?tr("J2","P2","J2"):tr("J1","P1","J1"),1,40);
        };
        // A portrait under the cursor, or already confirmed: then the cursor shrinks over it and comes back.
        auto pulse=[&](int first,float x,float y,int sz,const Pulse &q){
            swell(first,pt(x,y),q.chip);
            if(q.ring==q.chip||q.f>=10.f)return;
            ImVec2 hx[6];
            hexagon(pt(x,y),sz*.57f*q.ring*u,sz*.5f*q.ring*u,hx);
            dl->AddPolyline(hx,6,cursor,3.5f*u,ImDrawFlags_Closed);
        };
        int idx=ImClamp(a[4],0,34);
        const char *art=f.skin>=0 ? f.art[35+ImClamp(f.form,0,6)]:"";
        if(f.skin>=0&&!*art)art=f.art[idx];
        R5Hero &h=heroes[side];
        if(!f.tile && arenaFighter(a[2]) && (f.skin<0 || *art) && budget>0 &&
           (h.key!=a[2]+1||strcmp(h.path,art))){
            --budget;arenaLoaded=true;
            if(h.tex)Ui_TextureFree(h.tex);
            h={};h.key=a[2]+1;snprintf(h.path,sizeof h.path,"%s",art);
            auto px=(unsigned char*)malloc(256*512*4);
            if(px && Port_RosterPortraitHD(a[2],*art?art:nullptr,px,&h.pack))
                h.tex=Ui_Texture(px,256,512);
            else free(px);
        }
        if(h.tex&&h.pack>=0){ // the same one in HD, read in the background
            TexPackImage img;
            const int got=TexPack_Get(h.pack,&img);
            if(got)h.pack=-1;
            if(got>0)if(auto px=arenaUnpack(img,true)){
                if(auto hd=Ui_Texture(px,img.w,img.h)){Ui_TextureFree(h.tex);h.tex=hd;}
            }
        }
        // Side illustration, outside the two live models' silhouette.
        float edge=side?1440:0,d=side?-1:1;
        auto q=[&](float x,float y){return p(edge+d*x*(u/ux),y);};
        if(side)dl->AddQuadFilled(q(397,3),q(0,3),q(0,462),q(310,462),IM_COL32(224,80,74,160));
        else dl->AddQuadFilled(q(0,3),q(397,3),q(310,462),q(0,462),IM_COL32(47,134,208,160));
        if(h.tex && h.key==a[2]+1 && !strcmp(h.path,art) && !f.tile){
            auto id=ImTextureRef((ImTextureID)(intptr_t)h.tex);
            float bottom=462.f;
            float uvBottom=.58f*uy/u; if(uvBottom>1.f){bottom=8+454/uvBottom;uvBottom=1.f;}
            // The right side's frame is mirrored, its picture is not: the way round of the artwork.
            float inner=side?0.f:1.f,outer=side?1.f:0.f,cut=side?.21f:.79f;
            dl->AddImageQuad(id,q(0,8),q(396,8),q(310,bottom),q(0,bottom),
                {outer,0},{inner,0},{cut,uvBottom},{outer,uvBottom},IM_COL32(255,255,255,214));
        }
        dl->AddLine(q(397,4),q(310,462),IM_COL32(12,44,51,255),9*u);
        dl->AddLine(q(397,4),q(310,462),IM_COL32(215,248,234,255),6*u);
    
        const float middle=single?720.f:side?905.f:535.f;
        dl->PushClipRect(p(side?720:325,13),p(side?1115:720,706),true);
        const bool ownFx=ArenaFx::draw(dl,a[55],f.own,f.ownColor,p(middle,265),298,side?1:-1,u);
        dl->PopClipRect();
        if(!ownFx)arenaTeleport(dl,p,a[55],middle,280,114,0,side?720:325,side?1115:720,u);
        const char *player=side?tr("J2","P2","J2"):tr("J1","P1","J1");
        if(f.skin>=0){
            snprintf(name,sizeof name,"%s",f.name);arenaText(name,sizeof name);
            snprintf(title,sizeof title,"%s",f.title);arenaText(title,sizeof title);
        }else if(f.tile){
            snprintf(name,sizeof name,"%s",f.tile==2?tr("Aleatorio","Random","Aleatório"):f.tile==3?tr("Bloqueado","Locked","Bloqueado"):f.tile==4?tr("Contraseña","Password","Senha"):f.tile>=5?tr("Aleatorio","Random","Aleatório"):"Z Warriors");
            if(f.tile>=5)snprintf(title,sizeof title,"%s",f.tile==5?tr("Todos los personajes","Every character","Todos os personagens"):tr("Solo personajes mod","Mod characters only","Só personagens mod"));
        }else if(!arenaFighter(a[2]))snprintf(name,sizeof name,"—");
        else{
            if(!Port_ProfileRosterName(a[2],name,sizeof name)||!*name)snprintf(name,sizeof name,"#%d",a[2]);
            if(char *part=strstr(name,", ")){*part=0;snprintf(title,sizeof title,"%s",part+2);}
        }
        // Move redundant subtitles to their dedicated line.
        if(*title)if(const char *suffix=ImStristr(name,nullptr,title,nullptr)){
            if(suffix>name+1 && suffix[-1]==' ' && !suffix[strlen(title)])name[suffix-name-1]=0;
        }
        // The presets by their own number: 0 is the fighter as it comes. No count before the menu has set one.
        auto preset=[&]{
            const int last=ImMax(a[7],(f.sets>0?f.sets:f.dpMax>0?1:4)-1);
            if(last>0)snprintf(buf,sizeof buf,"%d / %d",a[7],last);else snprintf(buf,sizeof buf,"0");
        };
        int active=(a[3]==1||a[3]==65)?1:a[3]==2?2:a[3]==5?3:a[3]==7?4:0;
        float base=side?96:0;
        bool lineup=f.team && (a[3]==6||(a[3]==7&&f.cursor==5));
        if(f.team && active!=4){
            bevel(pt(base-4,303),pt(base+397,366),10*u,deep);
            for(int k=0;k<5;k++){
                float x=base+9+k*53;
                if(f.ids[k]>=0)chip(42+k,f.ids[k],x,312,false,46);
                else label(x+23,325,19,paper,k==f.cursor?"+":"–",1,330,k==f.cursor);
                if(k==f.cursor)fill(x,361,46,3,cursor);
            }
            // The place just chosen: its cursor opens up and goes out.
            const Pulse q=beat(side*8+6,f.cursor,lineup?ON:OK);
            if(!lineup && q.f<10.f && f.cursor>=0 && f.cursor<5){
                ImVec2 hx[6];const float k=1.f+.05f*q.f;
                hexagon(pt(base+32+f.cursor*53,335),27*k*u,24*k*u,hx);
                dl->AddPolyline(hx,6,IM_COL32(255,242,0,(int)(255*(1-q.f*.1f))),4*u,ImDrawFlags_Closed);
            }
            if(f.dpMax)snprintf(buf,sizeof buf,"%d/5  %d/%d DP",f.count,f.cost,f.dpMax);
            else snprintf(buf,sizeof buf,"%d/5   %d DP",f.count,f.cost);
            label(base+330,324,19,paper,buf,1,112);
        }
        tag(base-4,370,401,48,12);
        tag(base-4,421,401,34,10);
        label(base+38,379,28,paper,player,1);
        label(base+80,377,31,paper,name,0,300);
        int pts=-1,mastery=-1;
        if(!f.tile && f.skin<0 && arenaFighter(a[2]))Port_ArenaRatings(a[2],&pts,&mastery);
        if(mastery>=0)snprintf(buf,sizeof buf,"%s %d",tr("Mi maestría","My mastery","Minha maestria"),mastery);
        else snprintf(buf,sizeof buf,"%s",title);
        label(base+16,427,20,paper,buf,0,292);
        if(a[54]>0){
            snprintf(buf,sizeof buf,"%d DP",a[54]);
            label(base+351,427,20,paper,buf,1,66,true);
        }
        int n=0;
        for(int i=0;i<35;i++)if(a[18+i]!=164 && a[18+i]!=162 && a[18+i]>=0)n=i+1;
        float gx=single?367:(side?-37:28);
        // One step at a time holds this side: the reel, the form, the outfit; confirmed, all of it closes.
        const bool ready=active==4,step=!ready&&!lineup&&active>=1;
        const Pulse opened=beat(side*8+7,ready?9:lineup?8:active==3&&f.merged?2:active,ON);
        const float opening=1.f-powf(1.f-ImMin(1.f,opened.f/9.f),3.f);
        auto green=[&](float x,float y,float w,float h,float cut){
            const auto a0=pt(x,y),b0=pt(x+w,y+h);
            bevel(a0,b0,cut*u,dark);
            bevel({a0.x+3*u,a0.y+3*u},{b0.x-3*u,b0.y-3*u},(cut-2)*u,cream);
            const int first=dl->VtxBuffer.Size;
            bevel({a0.x+6*u,a0.y+6*u},{b0.x-6*u,b0.y-6*u},(cut-4)*u,IM_COL32_WHITE);
            shade(first,a0.y+6*u,b0.y-6*u,IM_COL32(126,226,120,255),IM_COL32(28,136,62,255));
        };
        if(!ready)panel(gx,466,500,294);
        if(ready){
            const float mx=gx+250,k=1.f+.25f*(1.f-opening);
            const int first=dl->VtxBuffer.Size;
            green(mx-190,f.team?520:560,380,96,18);
            const float my=f.team?568.f:608.f;
            dl->AddPolyline(std::initializer_list<ImVec2>{pt(mx-140,my),pt(mx-122,my+19),pt(mx-88,my-20)}.begin(),3,dark,16*u);
            dl->AddPolyline(std::initializer_list<ImVec2>{pt(mx-140,my),pt(mx-122,my+19),pt(mx-88,my-20)}.begin(),3,paper,9*u);
            label(mx+32,my-28,54,paper,tr("LISTO","READY","PRONTO"),1);
            swell(first,pt(mx,my),k);
            if(f.team)for(int j=0;j<5;j++)if(f.ids[j]>=0)chip(42+j,f.ids[j],mx+(j-ImMin(5,f.count)*.5f)*78+4,634,false,66);
            if(f.team){
                if(f.dpMax)snprintf(buf,sizeof buf,"%d / 5      %d / %d DP",f.count,f.cost,f.dpMax);
                else snprintf(buf,sizeof buf,"%d / 5      %d DP",f.count,f.cost);
                label(mx,714,22,paper,buf,1,400);
            }
        }else if(lineup){
            if(f.dpMax)snprintf(buf,sizeof buf,"%s   %d / 5      %d / %d DP",tr("EQUIPO","TEAM","EQUIPE"),f.count,f.cost,f.dpMax);
            else snprintf(buf,sizeof buf,"%s   %d / 5      %d DP",tr("EQUIPO","TEAM","EQUIPE"),f.count,f.cost);
            label(gx+250,482,25,paper,buf,1,460,true);
            for(int k=0;k<5;k++){
                float x=gx+21+93*k;
                bool hot=k==f.cursor;
                const int first=dl->VtxBuffer.Size;
                // The place under the cursor rises and its cursor goes from yellow to orange and back.
                const Pulse q=hot?beat(side*8+4,k,ON):Pulse{0,1,1,0,0};
                rimColor=hot?IM_COL32(255,242-77*q.tri,26*q.tri,255):cursor;
                if(f.ids[k]<0){
                    ImVec2 hx[6];
                    hexagon(pt(x+42,569),45*u,40*u,hx);dl->AddConvexPolyFilled(hx,6,hot?rimColor:IM_COL32(232,251,255,255));
                    hexagon(pt(x+42,569),42*u,37*u,hx);dl->AddConvexPolyFilled(hx,6,IM_COL32(20,110,122,255));
                }
                if(f.ids[k]>=0)chip(42+k,f.ids[k],x+3,530,hot,78);
                else label(x+42,548,35,paper,k==f.count?"+":"–",1,330,hot);
                if(hot)slide(first,-4*q.lift*u,-4*q.lift*u);
                rimColor=cursor;
                snprintf(buf,sizeof buf,"%d",k+1);
                label(x+42,616,18,paper,buf,1,330,hot);
            }
            bool done=f.cursor==5;
            const int first=dl->VtxBuffer.Size;
            const Pulse q=beat(side*8+5,1,!done?OFF:active==4?OK:ON);
            tag(gx+48,656,404,50,12,done&&(active!=4||q.f<7.f));
            const int word=dl->VtxBuffer.Size;
            label(gx+250,667,25,paper,tr("Finalizar equipo","Finish team","Fechar equipe"),1);
            // Confirmed, the whole button sinks and stays down.
            const float down=active==4?ImMin(1.f,q.f/7.f):1.f-q.lift;
            if(done)for(int k=word;k<dl->VtxBuffer.Size;k++){auto &v=dl->VtxBuffer[k].pos;const float cy=pt(0,681).y;v.y=cy+(v.y-cy)*(1.f+.25f*q.tri);}
            if(done)slide(first,3*down*u,3*down*u);
            label(gx+250,719,20,paper,active==4?tr("LISTO","READY","PRONTO"):done?tr("Confirmar equipo","Confirm team","Confirmar equipe"):
                f.cursor==f.count?tr("Añadir personaje","Add fighter","Adicionar personagem"):
                tr("Cambiar personaje","Replace fighter","Trocar personagem"),1);
        }else if(n<=7){
            int size=ImMin(96,(int)((470.f/ImMax(n,1)-6)/1.14f));
            float pitch=size*1.14f+6;
            for(int k=0;k<=n;k++){ // the one under the cursor last: it grows over the others
                int i=k<n?k:a[4];
                if((k<n)==(i==a[4])||i<0||i>=n)continue;
                const int first=dl->VtxBuffer.Size;
                const float x=gx+250+(i-n*.5f)*pitch+pitch*.5f;
                if(k==n)halo(x,612,size);
                chip(i,a[18+i],x-size*.5f,612-size*.5f,k==n,size);
                if(k==n)flag(x,612,size);
                if(k==n)pulse(first,x,612,size,beat(side*8,a[5]*7+i,active?OK:ON));
            }
        }else{
            // The cursor's row is the large one, as in the game's own reel, and grows as the cursor reaches it.
            static struct {float col,row;int frame;} dock[2];
            auto &d=dock[side];
            const int rows=(n+6)/7,cr=a[4]>=0?a[4]/7:-1,cc=a[4]>=0?a[4]%7:-1,now=ImGui::GetFrameCount();
            if(cr>=0){
                const float row=(float)(a[5]+cr);
                if(now-d.frame>1||now<d.frame||fabsf(d.row-row)>1.5f)d.row=row;
                if(now-d.frame>1||now<d.frame||fabsf(d.col-cc)>1.5f)d.col=(float)cc;
                const float ease=1.f-powf(.62f,ImMin(4.f,ImGui::GetIO().DeltaTime*60.f));
                d.row+=(row-d.row)*ease;d.col+=(cc-d.col)*ease;
                if(fabsf(d.row-row)<.01f)d.row=row;
                if(fabsf(d.col-cc)<.01f)d.col=(float)cc;
                d.frame=now;
            }
            const float mid=n>21?112.f:120.f,low=rows>4?43.f:rows>3?50.f:56.f;
            auto closeness=[](float v){return ImMax(0.f,1.f-fabsf(v));};
            float high[5],top=613;
            for(int r=0;r<rows;r++){high[r]=low+(cr<0?0.f:(mid-low)*closeness(a[5]+r-d.row));top-=high[r]*.5f;}
            for(int pass=0;pass<2;pass++){ // the one under the cursor last: it grows over the others
                float y=top;
                for(int r=0;r<rows;r++){
                    const float big=cr<0?0.f:closeness(a[5]+r-d.row),h=high[r];
                    const int used=ImMin(7,n-r*7);
                    if(!pass && r==cr){
                        fill(gx+6,y+6,480,h-12,IM_COL32(8,70,86,120));
                        fill(gx+6,y+6,480,3,cursor);fill(gx+6,y+h-9,480,3,cursor);
                    }
                    float wide[7],total=0;
                    for(int c=0;c<used;c++){
                        const float focus=cr<0?0.f:ImMax(closeness(c-d.col),closeness((c-d.col)*.5f)*.25f);
                        wide[c]=(low-5)+big*(50-(low-5)+32*focus);
                        total+=wide[c]*1.14f+10-5*big;
                    }
                    float x=gx+246-total*.5f;
                    for(int c=0;c<used;c++){
                        const int i=r*7+c,id=a[18+i],sz=(int)wide[c];
                        const float step=wide[c]*1.14f+10-5*big,X=x+step*.5f,Y=y+h*.5f+(i==a[4]?4*big:0);
                        x+=step;
                        if((i==a[4])!=(pass==1)||id==164||id==162||id<0)continue;
                        const int first=dl->VtxBuffer.Size;
                        if(pass)halo(X,Y,wide[c]);
                        chip(i,id,X-sz*.5f,Y-sz*.5f,pass==1,sz);
                        if(pass){
                            flag(X,Y,wide[c]);
                            pulse(first,X,Y,sz,beat(side*8,a[5]*7+i,active?OK:ON));
                        }else if(r!=cr){ // the other rows step back
                            ImVec2 hx[6];
                            hexagon(pt(X,Y),(sz*.57f+1)*u,(sz*.5f+1)*u,hx);
                            dl->AddConvexPolyFilled(hx,6,IM_COL32(8,60,70,(int)(70*(1-big))));
                        }
                    }
                    y+=h;
                }
            }
            if(a[6]>5){
                float h=270.f*5/a[6];
                fill(gx+489,478,5,270,deep);
                fill(gx+489,478+(270-h)*a[5]/(a[6]-5),5,h,cursor);
                if(a[5]>0)chevron(pt(gx+250,465),1);
                if(a[5]<a[6]-5)chevron(pt(gx+250,762),-1);
            }
        }
        float cx=side?-116:607;
        cx=single?956:(side?-117:607);
        if(lineup && !ready && f.cursor>=0 && f.cursor<f.count && f.cursor<5){
            panel(cx-74,466,148,162);
            label(cx,480,20,paper,tr("TRAJE","OUTFIT","TRAJE"),1,130);
            snprintf(buf,sizeof buf,"%d / %d",a[8]+1,ImMax(1,a[9]));
            label(cx,505,29,paper,buf,1,130);
            tag(cx-68,570,136,46,8);
            label(cx,549,18,paper,tr("Ropas dañadas","Damaged clothes","Roupas danificadas"),1,128);
            glyph(side,origin+cx-28,593,2,13);
            label(cx+16,579,25,paper,f.damaged?tr("Sí","Yes","Sim"):tr("No","No","Não"),1,60);
        }
        if(step){
            // The step's own panel opens over the darkened reel.
            fill(gx-3,463,506,300,IM_COL32(3,18,28,(int)(178*opening)));
            const float wide=148+186*opening;
            const float left=side&&!single?cx-74:cx+74-wide,mx=left+wide*.5f;
            panel(left,466,wide,294);
            dl->PushClipRect(pt(left,440),pt(left+wide,763),true);
            fill(left,474,wide,40,IM_COL32(8,44,72,225));
            fill(left,513,wide,3,cursor);
            const bool form=active==1;
            snprintf(buf,sizeof buf,"%s",form?tr("2  TRANSFORMACIÓN","2  FORM","2  TRANSFORMAÇÃO"):tr("3  TRAJE Y PERSONALIZACIÓN","3  OUTFIT AND PRESET","3  TRAJE E PERSONALIZAÇÃO"));
            label(mx,480,27,paper,buf,1,wide-20,true);
            if(form){
                const int forms=ImClamp(a[10],0,7),per=4,rows=(forms+per-1)/per;
                const float base=forms<=2?96.f:forms<=3?72.f:forms<=4?58.f:52.f;
                for(int pass=0;pass<2;pass++)for(int j=0;j<forms;j++){
                    if((j==f.form)!=(pass==1))continue;
                    const int row=j/per,cols=ImMin(per,forms-per*row);
                    const float pitch=base*1.14f+8,grow=pass?1.2f:1.f;
                    const float X=mx+(j%per-(cols-1)*.5f)*pitch,Y=(rows>1?578+80*row:612)+(pass?4:0);
                    const int sz=(int)(base*grow),first=dl->VtxBuffer.Size;
                    if(pass)halo(X,Y,(float)sz);
                    chip(35+j,a[11+j],X-sz*.5f,Y-sz*.5f,pass==1,sz);
                    if(pass){flag(X,Y,(float)sz);pulse(first,X,Y,sz,beat(side*8+1,j,ON));}
                }
                snprintf(buf,sizeof buf,"%d / %d",f.form+1,ImMax(1,forms));
                label(mx,725,25,paper,buf,1,200,true);
            }else{
                const float px=mx+62,pw=196.f;
                const int face=ImClamp(f.form,0,6),sz=92;
                chip(35+face,a[10]>0?a[11+face]:a[2],left+62-sz*.5f,622-sz*.5f,true,sz);
                for(int k=0;k<2;k++){
                    const float y=524+72*k;
                    const bool turn=active==k+2||(f.merged&&active==3),focus=turn||active>k+2;
                    const Pulse q=beat(side*8+2+k,k?a[8]:a[7],turn?ON:focus?OK:OFF);
                    const float arrows=turn?q.lift:focus?ImMax(0.f,1.f-q.f/8.f):0.f;
                    label(px,y,20,paper,k?tr("TRAJE","OUTFIT","TRAJE"):tr("PERSONALIZACIÓN","PRESET","PERSONALIZAÇÃO"),1,pw+10,turn);
                    tag(px-pw*.5f,y+24,pw,44,9,turn);
                    if(k)snprintf(buf,sizeof buf,"%d / %d",a[8]+1,ImMax(1,a[9]));
                    else preset();
                    const int first=dl->VtxBuffer.Size;
                    label(px,y+29,33,paper,buf,1,pw-60);
                    if(focus)letters(first,pt(px,y+46).y,q);
                    if((k?a[9]>1:f.sets>1) && arrows>0.f){
                        const float sway=4.f*q.tri;const int alpha=(int)(255*arrows);
                        for(int m=-1;m<=1;m+=2){
                            if(k)arrow(pt(px+m*(pw*.5f-20+sway),y+46),(float)m,0,alpha);
                            else arrow(pt(px+m*(pw*.5f-22),y+46+m*sway),0,(float)m,alpha);
                        }
                    }
                }
                if(f.outfit[0]){snprintf(buf,sizeof buf,"%s",f.outfit);arenaText(buf,sizeof buf);const float tall=ImMin(19.f,19.f*(pw+10)/ImMax(1.f,font->CalcTextSizeA(19*u,FLT_MAX,0,buf).x/u));label(px,671+(19-tall)*.5f,tall,paper,buf,1,400,true);}
                if(active==3){
                    glyph(side,origin+px-pw*.5f+10,723,2,13);
                    snprintf(buf,sizeof buf,"%s: %s",tr("Ropas dañadas","Damaged clothes","Roupas danificadas"),f.damaged?tr("Sí","Yes","Sim"):tr("No","No","Não"));
                    label(px-pw*.5f+30,712,20,paper,buf,0,pw,f.damaged);
                }
            }
            dl->PopClipRect();
        }else if(!lineup && !ready){
        panel(cx-74,466,148,294);
        int forms=ImClamp(a[10],0,7);
        for(int j=0;j<forms;j++){
            int row=j/4,cols=ImMin(4,forms-4*row),sz=forms<=2?54:forms<=3?38:28;
            float pitch=forms<=2?68:forms<=3?46:35;
            const float x=cx+(j%4-cols*.5f)*pitch+(pitch-sz)*.5f,y=(forms>4?475:forms<=2?478:forms==3?486:491)+35*row;
            const int first=dl->VtxBuffer.Size;
            chip(35+j,a[11+j],x,y,j==f.form,sz);
            if(forms>1&&j==f.form)pulse(first,x+sz*.5f,y+sz*.5f,sz,beat(side*8+1,j,active==1?ON:active>1?OK:OFF));
        }
        if(!forms)label(cx,489,31,paper,"—",1);
        for(int k=0;k<2;k++){
            int y=552+64*k;
            const bool turn=active==k+2||(f.merged&&active==3);
            const bool focus=turn||active>k+2; // a confirmed plate stays lit
            const Pulse q=beat(side*8+2+k,k?a[8]:a[7],turn?ON:focus?OK:OFF);
            // Its arrows go out as it is confirmed.
            const float arrows=turn?q.lift:focus?ImMax(0.f,1.f-q.f/8.f):0.f;
            tag(cx-66,y+24,132,36,8,focus);
            label(cx,k?y+1:y+4,k?19:15,paper,k?tr("TRAJE","OUTFIT","TRAJE"):tr("PERSONALIZACIÓN","PRESET","PERSONALIZAÇÃO"),1,142,focus);
            if(!arenaFighter(a[2])||f.tile)snprintf(buf,sizeof buf,"—");
            else if(k)snprintf(buf,sizeof buf,"%d / %d",a[8]+1,ImMax(1,a[9]));
            else preset();
            // Which way each one is chosen: the set up and down, the costume left and right.
            bool turns=focus && !f.tile && (k?a[9]>1:f.sets>1);
            const int first=dl->VtxBuffer.Size;
            label(cx,y+26,28,paper,buf,1,turns?80:118);
            if(focus)letters(first,pt(cx,y+42).y,q);
            if(turns && arrows>0.f){
                const float sway=4.f*q.tri;const int alpha=(int)(255*arrows);
                for(int m=-1;m<=1;m+=2){
                    if(k)arrow(pt(cx+m*(51+sway),y+42),(float)m,0,alpha);
                    else arrow(pt(cx+m*49,y+42+m*sway),0,(float)m,alpha);
                }
            }
        }
        if(!f.tile&&f.outfit[0]&&arenaFighter(a[2])){ // the costume's own name, on two lines when it is long
            snprintf(buf,sizeof buf,"%s",f.outfit);arenaText(buf,sizeof buf);
            char *cut=nullptr;
            if(font->CalcTextSizeA(17*u,FLT_MAX,0,buf).x/u>132)for(char *c=buf;*c;c++)
                if(*c==' '&&(!cut||fabsf((c-buf)-strlen(buf)*.5f)<fabsf((cut-buf)-strlen(buf)*.5f)))cut=c;
            if(cut)*cut=0;
            label(cx,cut?680:689,17,paper,buf,1,136,active==3);
            if(cut)label(cx,697,17,paper,cut+1,1,136,active==3);
        }
        if(active==3){
            label(cx,717,16,paper,tr("Ropas dañadas","Damaged clothes","Roupas danificadas"),1,130,f.damaged);
            glyph(side,origin+cx-32,745,2,9);
            label(cx+8,735,18,paper,f.damaged?tr("Sí","Yes","Sim"):tr("No","No","Não"),1,64);
        }
        else if(active==4)label(cx,722,25,paper,tr("LISTO","READY","PRONTO"),1,330,true);
        else for(int j=0;j<(f.merged?3:4);j++)fill(cx-(f.merged?38:52)+j*27,734,23,6,j<=active?cursor:IM_COL32(13,106,112,255),2);
        // What comes later steps back while the character is chosen.
        fill(cx-77,463,154,300,IM_COL32(3,18,28,95));
        }
        const char *phase=active==4?tr("Listo","Ready","Pronto"):lineup?tr("Equipo","Team","Equipe"):
            active==3&&f.merged?tr("3  Personalizar","3  Customize","3  Personalizar"):active==3?tr("4  Traje","4  Outfit","4  Traje"):active==2?tr("3  Personalizar","3  Preset","3  Personalizar"):
            active==1?tr("2  Transformar","2  Form","2  Transformar"):tr("1  Personaje","1  Fighter","1  Personagem");
        bevel(pt(gx,767),pt(gx+500,803),9*u,deep);
        bevel(pt(gx+3,770),pt(gx+497,800),7*u,IM_COL32(29,95,128,255));
        if(active==3&&f.merged&&a[7]>0){
            glyph(side,origin+gx+25,785,3,12);
            label(gx+45,775,18,paper,tr("Detalles","Details","Detalhes"),0,112);
        }else label(gx+76,774,19,paper,phase,1,142,true);
        bool details=active==2 && a[7]>0;
        if(!ready){
            glyph(side,origin+gx+183,785,details?2:0,12);
            label(gx+207,775,18,paper,details?tr("Detalles","Details","Detalhes"):tr("Confirmar","Confirm","Confirmar"),0,116);
        }
        glyph(side,origin+gx+351,785,details?0:1,12);
        label(gx+375,775,18,paper,details?tr("Elegir","Select","Escolher"):tr("Volver","Back","Voltar"),0,114);
    }

    if(!single){
        auto at=p(720,396);at.x-=font->CalcTextSizeA(50*u,FLT_MAX,0,"VS").x*.5f;at.y+=50*(uy-u)*.5f;
        edged(at,50*u,0,true,4.5f*u,"VS");
    }
    else{char seat[32];snprintf(seat,sizeof seat,"%s %d",tr("TURNO","TURN","VEZ"),1+pair.p[0].v[1]);edged(p(1220,40),26*u,0,true,2.4f*u,seat);}
    dl->Flags=oldFlags;
}

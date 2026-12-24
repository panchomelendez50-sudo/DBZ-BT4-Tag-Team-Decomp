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
    bool pinned[84]={};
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
    const ImU32 floor=pair.map.visible?0xff120e09:IM_COL32(11,58,82,255);
    dl->AddRectFilledMultiColor(screen(0,406),screen(1440,810),floor&0xffffff,floor&0xffffff,floor,floor);
    if(pair.map.visible){
        const auto &m=pair.map;
        auto text=[&](float x,float y,float width,float size,ImU32 c,const char *s){
            float w=font->CalcTextSizeA(size*u,FLT_MAX,0,s).x;
            float z=w>width*ux?size*u*width*ux/w:size*u;
            auto a=p(x,y);a.y+=(size*uy-z)*.5f;
            dl->AddText(font,z,ImVec2(a.x+u,a.y+2*u),0xab000000,s);
            dl->AddText(font,z,a,c,s);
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
        constexpr ImU32 navy=IM_COL32(14,16,38,249),yellow=IM_COL32(255,201,37,255),red=IM_COL32(204,52,13,255);
        auto ease=[](int ticks,int span){float t=ImClamp(ticks/(float)span,0.f,1.f);return (1-t)*(1-t)*(1-t);};
        float enter=ease(m.clock,14),pop=ease(m.focusAge,9);
        int fade=m.ready?int(255*ease(m.age,10)):255;
        dl->AddRectFilled(screen(0,0),screen(1440,810),IM_COL32(10,22,46,fade));
        if(!m.ready){
            for(int i=0;i<14;i++){
                float y=7+i*34, x=(i*193+6*m.clock)%1830-390;
                dl->AddRectFilled(screen(0,y),screen(1440,y+32),i%2?0x282a1b0e:0x32351d0b);
                float l=ImMax(3.f,x),r=ImMin(1437.f,x+388);
                if(r>l+5)dl->AddRectFilled(screen(l,y),screen(r,y+3),i%3?0x826c808a:0xff237cfe);
            }
            if(!songs)center(289,28,paper,stage(m.stage));
        }
        dl->AddRectFilledMultiColor(screen(0,355),screen(1440,765),0,0,0xff110e0a,0xff110e0a);
        const float hy=16+32*enter;
        box(39,hy+5,476,63,17,0x90000000);
        box(42,hy,472,61,17,navy);box(42,hy+56,457,5,2,yellow);box(59,hy,455,3,1,yellow);
        for(int j=0;j<3;j++)box(454+j*12,hy+9,18,41,11,j==2?paper:yellow);
        text(77,hy+10,360,34,paper,songs?tr("MÚSICA","MUSIC","MÚSICA"):tr("ESCENARIO","BATTLE STAGE","CENÁRIO"));
        char note[120];
        snprintf(note,sizeof note,"%s   %02d / %02d",tr("FILA","ROW","FILA"),m.row+1,m.rows);
        box(1180,22,227,50,15,navy);
        text(1214,31,179,23,yellow,note);
        for(int j=0;j<m.rows && j<20;j++)box(1191+j*204.f/m.rows,73,201.f/m.rows,5,3,j==m.row?yellow:0xb099948d);
        if(!songs && !m.ready)for(int j=0;j<2;j++){
            int id=pair.p[j].v[2];char fighter[96]={};
            if(!arenaFighter(id))continue;
            if(pair.p[j].name[0])snprintf(fighter,sizeof fighter,"%.63s",pair.p[j].name);
            else if(!Port_ProfileRosterName(id,fighter,sizeof fighter))continue;
            float x=j?1210:30;
            box(x,267,200,65,17,accent[j]);box(x+3,270,194,59,16,navy);
            text(x+22,285,157,21,accent[j],fighter);
        }
        float shift=-14*enter;
        box(19+shift,506,804,97,29,red);
        box(25+shift,501,802,96,29,navy);box(39+shift,590,745,6,4,yellow);
        box(57+shift,490,209,30,10,yellow);
        text(76+shift,492,177,21,navy,tr("CAMPO DE BATALLA","BATTLEFIELD","CAMPO DE BATALHA"));
        text(70+shift,525,692,47,paper,stage(m.stage));
        for(int j=0;j<4;j++)box(785+shift+j*9,517,16,48,13,j%2?yellow:red);
        float mx=830+12*enter+(m.focus?7*pop:0);
        box(mx-5,506,590,93,26,m.focus?red:0x99000000);
        box(mx,501,590,93,26,m.focus?yellow:navy);
        if(!m.focus)box(mx,591,563,4,1,accent[1]);
        for(int j=0;j<9;j++){
            float h=9+((j*17)%28)*(m.preview?.72f+.28f*sinf(.23f*m.clock+j):.85f);
            box(mx+38+6*j,548-h/2,4,h,0,m.focus?red:accent[0]);
        }
        text(mx+112,510,440,21,m.focus?navy:accent[0],m.preview?tr("ESCUCHANDO","PREVIEW","OUVINDO"):tr("MÚSICA","MUSIC","MÚSICA"));
        text(mx+112,539,438,29,m.focus?navy:paper,track(m.tracks[2]));
        if(songs)for(int k=0;k<5;k++){
            bool hot=k==2;
            float y=128+66.5f*k+12*m.dir*ease(m.moveAge,6);
            float x=(hot?728.f:761.f)+25*pop+(hot?16*ease(m.moveAge,7):0);
            box(x-6,y+5,638,60,17,hot?red:0x99000000);
            box(x,y,638,60,17,hot?yellow:navy);
            snprintf(note,sizeof note,"%03d",(m.cursor+m.count*2+k-2)%ImMax(1,m.count)+1);
            text(x+29,y+17,60,21,hot?red:accent[0],note);
            text(x+102,y+(hot?10:12),500,hot?30:26,hot?navy:paper,track(m.tracks[k]));
        }
        for(int j=0;j<6;j++){
            float x=27+j*233;
            bool hot=m.col==j && !m.focus;
            float y=631+(hot?-6:0)+enter*(9+j*2);
            box(x-3,y+4,227,98,16,hot?red:0x98000000);
            box(x,y,227,98,16,hot?yellow:navy);box(x+16,y,211,4,1,hot?paper:0xffcc9560);
            char title[100];snprintf(title,sizeof title,"%s",stage(m.grid[j]));
            char *part=strstr(title," (");
            if(part){*part=0;part+=2;char *end=strchr(part,')');if(end)*end=0;}
            text(x+21,y+(part?15:31),192,26,hot?navy:paper,title);
            if(part)text(x+21,y+51,184,21,hot?navy:accent[0],part);
        }
        dl->AddRectFilled(screen(0,762),screen(1440,810),navy);box(30,759,1380,3,1,yellow);
        const char *action=songs?tr("Elegir","Select","Escolher"):m.focus?tr("Abrir música","Open music","Abrir música"):tr("Elegir mapa","Select stage","Escolher mapa");
        const char *tip=songs?tr("Arriba / Abajo    Escuchar","Up / Down    Listen","Cima / Baixo    Ouvir"):m.focus?tr("Izquierda / Derecha    Volver al mapa","Left / Right    Back to stage","Esquerda / Direita    Voltar ao mapa"):tr("Música al final de la fila","Music at the end of the row","Música no fim da fila");
        // Center the complete hint strip in pixels, keeping button art circular on wide displays.
        const char *back=songs?tr("Cancelar","Cancel","Cancelar"):tr("Volver","Back","Voltar");
        const float radius=15.f, gap=28.f, pad=9.f;
        auto measure=[&](const char *str){return font->CalcTextSizeA(22*u,FLT_MAX,0,str).x;};
        float pen=(1440.f*ux-measure(tip)-measure(action)-measure(back)-(2*gap+4*radius+2*pad)*u)*.5f;
        auto hint=[&](const char *str){
            ImVec2 pos=p(0,786);pos.x+=pen;pos.y-=11*u;
            dl->AddText(font,22*u,{pos.x+u,pos.y+2*u},0xff000000,str);
            dl->AddText(font,22*u,pos,paper,str);
            pen+=measure(str);
        };
        auto button=[&](int key){
            pen+=(gap+radius)*u;
            glyph(0,pen/ux,786,key,radius);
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
    // A small arrow of the same shape, pointing along (dx,dy).
    auto arrow=[&](ImVec2 c,float dx,float dy){
        auto arm=[&](float w,float low,float tip,float in,float k,ImU32 col){
            const float s=.4f*u;
            auto at=[&](float across,float along){return ImVec2(c.x+(dx*along-dy*across)*s,c.y+(dy*along+dx*across)*s);};
            for(int m=-1;m<=1;m+=2)dl->AddQuadFilled(at(m*w,-low),at(0,tip),at(0,k),at(m*in,-low),col);
        };
        arm(31,17,21,9,-7,IM_COL32(18,10,8,255));
        arm(23,11,12,13,0,IM_COL32(255,242,110,255));
    };
    auto chevron=[&](ImVec2 c,float d){
        auto arm=[&](float w,float low,float tip,float in,float k,ImU32 col){
            dl->AddQuadFilled({c.x-w*u,c.y+low*d*u},{c.x,c.y-tip*d*u},{c.x,c.y-k*d*u},{c.x-in*u,c.y+low*d*u},col);
            dl->AddQuadFilled({c.x+w*u,c.y+low*d*u},{c.x,c.y-tip*d*u},{c.x,c.y-k*d*u},{c.x+in*u,c.y+low*d*u},col);
        };
        arm(28,13,15,14,-1,IM_COL32(26,20,16,255));
        arm(22,10,11,16,3,IM_COL32(201,191,148,255));
    };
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
        auto chip=[&](int index,int id,float x,float y,bool selected,int sz=42){
            if(id==164||id==162||id<0)return;
            auto mid=pt(x+sz*.5f,y+sz*.5f);
            const float wide=sz*.57f*u,tall=sz*.5f*u,step=ImClamp(sz/52.f,.7f,1.5f)*u,rim=(selected?3.f:1.f)*step;
            auto corner=[&](float inset){float d=(inset-sz*.5f)*u;return ImVec2(mid.x+d,mid.y+d);};
            ImVec2 hx[6];
            hexagon(mid,wide+2*step,tall+1.5f*step,hx);dl->AddConvexPolyFilled(hx,6,selected?IM_COL32(122,90,0,255):IM_COL32(12,52,68,255));
            hexagon(mid,wide+step,tall,hx);dl->AddConvexPolyFilled(hx,6,selected?cursor:IM_COL32(232,251,255,255));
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
            int pixels=ImClamp((int)roundf((sz-6)*u),24,256);
            if(id>=1024 && f.art[index][0]){
                const char *path=f.art[index];
                ArenaModIcon *item=nullptr;
                for(auto &m:arenaModIcons)if(m.size==pixels&&!strcmp(path,m.path)){item=&m;break;}
                if(!item && budget>0){
                    --budget;
                    while(pinned[arenaNextMod%84])++arenaNextMod;
                    item=&arenaModIcons[arenaNextMod++%84];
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
            if(px && (*art?Port_PortraitRGBA(art,px):Port_ProfileRosterPortrait(a[2],px)))
                h.tex=Ui_Texture(px,256,512);
            else free(px);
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
    
        arenaTeleport(dl,p,a[55],single?720:(side?905:535),280,114,0,side?720:325,side?1115:720,u);
        const char *player=side?tr("J2","P2","J2"):tr("J1","P1","J1");
        if(f.skin>=0){
            snprintf(name,sizeof name,"%s",f.name);
            snprintf(title,sizeof title,"%s",f.title);
        }else if(f.tile)snprintf(name,sizeof name,"%s",f.tile==2?tr("Aleatorio","Random","Aleatório"):f.tile==3?tr("Bloqueado","Locked","Bloqueado"):f.tile==4?tr("Contraseña","Password","Senha"):"Z Warriors");
        else if(!arenaFighter(a[2]))snprintf(name,sizeof name,"—");
        else{
            if(!Port_ProfileRosterName(a[2],name,sizeof name)||!*name)snprintf(name,sizeof name,"#%d",a[2]);
            if(char *part=strstr(name,", ")){*part=0;snprintf(title,sizeof title,"%s",part+2);}
        }
        // Move redundant subtitles to their dedicated line.
        if(*title)if(const char *suffix=ImStristr(name,nullptr,title,nullptr)){
            if(suffix>name+1 && suffix[-1]==' ' && !suffix[strlen(title)])name[suffix-name-1]=0;
        }
        int active=(a[3]==1||a[3]==65)?1:a[3]==2?2:a[3]==5?3:a[3]==7?4:0;
        float base=side?96:0;
        bool lineup=f.team && a[3]==6;
        if(f.team){
            bevel(pt(base-4,303),pt(base+397,366),10*u,deep);
            for(int k=0;k<5;k++){
                float x=base+9+k*53;
                if(f.ids[k]>=0)chip(f.ids[k]>=1024?36+k:0,f.ids[k],x,312,false,46);
                else label(x+23,325,19,paper,k==f.cursor?"+":"–",1,330,k==f.cursor);
                if(k==f.cursor)fill(x,361,46,3,cursor);
            }
            snprintf(buf,sizeof buf,"%d/5   %d DP",f.count,f.cost);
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
        panel(gx,466,500,294);
        if(lineup){
            snprintf(buf,sizeof buf,"%s   %d / 5      %d DP",tr("EQUIPO","TEAM","EQUIPE"),f.count,f.cost);
            label(gx+250,482,25,paper,buf,1,460,true);
            for(int k=0;k<5;k++){
                float x=gx+21+93*k;
                bool hot=k==f.cursor;
                if(f.ids[k]<0){
                    ImVec2 hx[6];
                    hexagon(pt(x+42,569),45*u,40*u,hx);dl->AddConvexPolyFilled(hx,6,hot?cursor:IM_COL32(232,251,255,255));
                    hexagon(pt(x+42,569),42*u,37*u,hx);dl->AddConvexPolyFilled(hx,6,IM_COL32(20,110,122,255));
                }
                if(f.ids[k]>=0)chip(f.ids[k]>=1024?36+k:0,f.ids[k],x+3,530,hot,78);
                else label(x+42,548,35,paper,k==f.count?"+":"–",1,330,hot);
                snprintf(buf,sizeof buf,"%d",k+1);
                label(x+42,616,18,paper,buf,1,330,hot);
            }
            bool done=f.cursor==5;
            tag(gx+48,656,404,50,12,done);
            label(gx+250,667,25,paper,tr("Finalizar equipo","Finish team","Fechar equipe"),1);
            label(gx+250,719,20,paper,done?tr("Confirmar equipo","Confirm team","Confirmar equipe"):
                f.cursor==f.count?tr("Añadir personaje","Add fighter","Adicionar personagem"):
                tr("Cambiar personaje","Replace fighter","Trocar personagem"),1);
        }else if(n<=7){
            int size=ImMin(96,(int)((470.f/ImMax(n,1)-6)/1.14f));
            float pitch=size*1.14f+6;
            for(int i=0;i<n;i++)chip(i,a[18+i],gx+250+(i-n*.5f)*pitch+(pitch-size)*.5f,612-size*.5f,i==a[4],size);
        }else{
            for(int i=0;i<n;i++){
                int row=i/7,col=i%7;
                int used=ImMin(7,n-row*7);
                float x=gx+18+col*66+(7-used)*33+(side?1:-1)*(row-2)*4;
                chip(i,a[18+i],x,476+56*row+28*(5-(n+6)/7),i==a[4]&&!active,52);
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
        if(lineup && f.cursor>=0 && f.cursor<f.count && f.cursor<5){
            panel(cx-74,466,148,162);
            label(cx,480,20,paper,tr("TRAJE","OUTFIT","TRAJE"),1,130);
            snprintf(buf,sizeof buf,"%d / %d",a[8]+1,ImMax(1,a[9]));
            label(cx,505,29,paper,buf,1,130);
            tag(cx-68,570,136,46,8);
            label(cx,549,18,paper,tr("Ropas dañadas","Damaged clothes","Roupas danificadas"),1,128);
            glyph(side,origin+cx-28,593,2,13);
            label(cx+16,579,25,paper,f.damaged?tr("Sí","Yes","Sim"):tr("No","No","Não"),1,60);
        }
        if(!lineup){
        panel(cx-74,466,148,294);
        label(cx,475,21,paper,tr("FORMAS","FORMS","FORMAS"),1,140,active==1);
        int forms=ImClamp(a[10],0,7);
        for(int j=0;j<forms;j++){
            int row=j/4,cols=ImMin(4,forms-4*row),sz=forms<=2?54:forms<=3?38:28;
            float pitch=forms<=2?68:forms<=3?46:35;
            chip(35+j,a[11+j],cx+(j%4-cols*.5f)*pitch+(pitch-sz)*.5f,509+35*row+(forms==3?7:0),j==f.form,sz);
        }
        if(!forms)label(cx,520,31,paper,"—",1);
        for(int k=0;k<2;k++){
            int y=584+70*k;
            bool focus=active==k+2||(f.merged&&active==3);
            tag(cx-66,y+24,132,36,8,focus);
            label(cx,y+1,19,paper,k?tr("TRAJE","OUTFIT","TRAJE"):tr("CONJUNTO","PRESET","CONJUNTO"),1,130,focus);
            if(!arenaFighter(a[2])||f.tile)snprintf(buf,sizeof buf,"—");
            else if(k)snprintf(buf,sizeof buf,"%d / %d",a[8]+1,ImMax(1,a[9]));
            else snprintf(buf,sizeof buf,"%d / %d",a[7]+1,ImMax(a[7]+1,f.sets));
            // Which way each one is chosen: the set up and down, the costume left and right.
            bool turns=focus && !f.tile && (k?a[9]>1:f.sets>1);
            label(cx,y+26,28,paper,buf,1,turns?80:118);
            if(turns){
                float sway=1.5f*sinf((float)ImGui::GetTime()*5.f);
                for(int m=-1;m<=1;m+=2){
                    if(k)arrow(pt(cx+m*(51+sway),y+42),(float)m,0);
                    else arrow(pt(cx+m*49,y+42+m*sway),0,(float)m);
                }
            }
        }
        if(active==3){
            label(cx,717,16,paper,tr("Ropas dañadas","Damaged clothes","Roupas danificadas"),1,130,f.damaged);
            glyph(side,origin+cx-32,745,2,9);
            label(cx+8,735,18,paper,f.damaged?tr("Sí","Yes","Sim"):tr("No","No","Não"),1,64);
        }
        else if(active==4)label(cx,722,25,paper,tr("LISTO","READY","PRONTO"),1,330,true);
        else for(int j=0;j<(f.merged?3:4);j++)fill(cx-(f.merged?38:52)+j*27,734,23,6,j<=active?cursor:IM_COL32(13,106,112,255),2);
        }
        const char *phase=lineup?tr("Equipo","Team","Equipe"):active==4?tr("Listo","Ready","Pronto"):
            active==3&&f.merged?tr("3  Conjunto y traje","3  Preset + outfit","3  Conjunto e traje"):active==3?tr("4  Traje","4  Outfit","4  Traje"):active==2?tr("3  Conjunto","3  Preset","3  Conjunto"):
            active==1?tr("2  Forma","2  Form","2  Forma"):tr("1  Personaje","1  Fighter","1  Personagem");
        bevel(pt(gx,767),pt(gx+500,803),9*u,deep);
        bevel(pt(gx+3,770),pt(gx+497,800),7*u,IM_COL32(29,95,128,255));
        if(active==3&&f.merged&&a[7]>0){
            glyph(side,origin+gx+25,785,3,12);
            label(gx+45,775,18,paper,tr("Detalles","Details","Detalhes"),0,112);
        }else label(gx+76,774,19,paper,phase,1,142,true);
        bool details=active==2 && a[7]>0;
        glyph(side,origin+gx+183,785,details?2:0,12);
        label(gx+207,775,18,paper,details?tr("Detalles","Details","Detalhes"):tr("Confirmar","Confirm","Confirmar"),0,116);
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

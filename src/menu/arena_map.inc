/* Reuse the selector viewer. A stage change owns the same async file queue
 * as face reads, so the two state machines must never request concurrently. */
int gArenaChangingStage;
static int mapExit;
/* The player's own view: the first touch stops the tour. Square keeps what is seen as an added map's picture. */
extern f32 gMapView[4];
extern int Port_MapPhotoSave(int);
extern void Port_MapPhotoStart(void);
static int mapFree,mapPhoto,mapPhotoAge,mapPhotoOf,mapPhotoSerial;
static void Map_ViewReset(void){ gMapView[0]=gMapView[1]=gMapView[2]=gMapView[3]=0.f;mapFree=0; }
static f32 Map_Axis(f32 v){ return v>.2f?(v-.2f)*1.25f:v<-.2f?(v+.2f)*1.25f:0.f; }
static void Map_ViewInput(ArenaMapFrame *m,int id,int still){
    if(mapPhoto==1){
        int done=Port_MapPhotoSave(mapPhotoOf);
        if(done || ++mapPhotoAge>180){
            mapPhoto=done>0?2:3;mapPhotoAge=0;
            if(done>0)++mapPhotoSerial;
            Snd_PlaySe(1,done>0?1:7);
        }
    }else if(mapPhoto && ++mapPhotoAge>150)mapPhoto=0;
    m->photo=mapPhoto;m->photoSerial=mapPhotoSerial;
    if(!still || mapPhoto==1)return;
    {
        const u32 held=gPad[0].gameHeld;
        const f32 turn=Map_Axis(gPad[0].gameRight[0]),tilt=Map_Axis(gPad[0].gameRight[1]);
        const f32 away=(held&PADG_L2?1.f:0.f)-(held&PADG_R2?1.f:0.f),up=(held&PADG_R1?1.f:0.f)-(held&PADG_L1?1.f:0.f);
        if(turn!=0.f || tilt!=0.f || away!=0.f || up!=0.f)mapFree=1;
        gMapView[0]+=turn*.03f;
        gMapView[1]+=tilt*.016f;
        gMapView[2]+=away*(.12f+.012f*(gMapView[2]+18.f));
        gMapView[3]+=up*.18f;
        if(gMapView[1]>.7f)gMapView[1]=.7f;
        if(gMapView[1]<-1.f)gMapView[1]=-1.f;
        if(gMapView[2]>95.f)gMapView[2]=95.f;
        if(gMapView[2]<-15.f)gMapView[2]=-15.f;
        if(gMapView[3]>80.f)gMapView[3]=80.f;
        if(gMapView[3]<-20.f)gMapView[3]=-20.f;
    }
    if(id>=PORT_STAGE_FIRST && (gPad[0].gamePressed&PADG_SQUARE)){
        mapFree=mapPhoto=1;mapPhotoAge=0;mapPhotoOf=id-PORT_STAGE_FIRST;
        Port_MapPhotoStart();
    }
}
static int mapActive,mapWanted,mapAge,mapOrbit,mapSong,mapSongAge,mapAudible,mapHome,mapLoaded;
static void Map_Reset(void){
    mapExit=mapActive=mapAge=mapOrbit=mapSongAge=0;
    mapWanted=mapSong=mapAudible=mapLoaded=-1;
    mapPhoto=0;Map_ViewReset();
}
static void Map_Load(int id){
    gArenaChangingStage=1;
    Mm_ViewClose();
    gArenaChangingStage=0;
    Arena_ResetPair();
    gArenaStage=mapLoaded=id;
    gArenaHide=arenaBusy=1;
    arenaReady=mapOrbit=0;
    Mm_ViewOpen();
}
/* The preview owns the shared file queue until stage initialization ends.
 * A Back press must not start a character read on a half-loaded stage. */
static int Map_Leave(void){
    if(!mapActive)return 1;
    Arena_VisualBegin();
    if(!arenaReady){
        arenaReady=ChrView_PortInitDone();
        arenaBusy=!arenaReady;
        if(arenaBusy){Arena_VisualEnd();return 0;}
    }
    if(mapHome!=gArenaStage)Map_Load(mapHome);
    Map_Reset();
    Arena_VisualEnd();
    return 1;
}
static void Map_Draw(void){
    extern void Mm_MapDraw(int);
    if(!mapActive || mapExit || mapWanted==CHARSEL_STAGE_RANDOM || !arenaReady || arenaBusy || gArenaStage<0 || mapWanted!=gArenaStage)return;
    Arena_VisualBegin();
    Mm_MapDraw(mapOrbit);
    if((!mapFree || mapOrbit<24) && ++mapOrbit>=7200)mapOrbit=3600;
    Arena_VisualEnd();
}
int ModernStageTick(int id,int row,int col,int music,int cursor,int playing,
                    int total,int *tiles,int count,int *tracks,int readOK,int confirmed){
    static ArenaPairFrame frame;
    ArenaMapFrame *m=&frame.map;
    int i,selected,ok;
    if(!arenaOpen || !tiles || !tracks || count<=0 || total<=0)return 0;
    if(!mapActive){
        Map_Reset();
        mapHome=mapLoaded=gArenaStage;
        mapActive=1;
        memset(&frame,0,sizeof frame);
        for(i=0;i<2;i++){frame.p[i].v[2]=mapFighter[i];memcpy(frame.p[i].name,mapName[i],sizeof mapName[i]);}
    }
    arenaShow=1;
    extern s32 ColorFade_IsFadingOut(void);
    if(ColorFade_IsFadingOut() && mapExit<20)++mapExit;
    m->exitTick=mapExit;m->confirmed=confirmed;
    if(id!=mapWanted){mapWanted=id;mapAge=0;mapOrbit=0;Map_ViewReset();}
    if(mapAge<120)++mapAge;
    ok=id>=PORT_STAGE_FIRST ? id-PORT_STAGE_FIRST<gPortExtraStageCount : id>=0 && (id<CHARSEL_STAGE_RANDOM || id>=39);
    Arena_VisualBegin();
    if(arenaBusy || readOK){
        if(!arenaReady){
            arenaReady=ChrView_PortInitDone();
            arenaBusy=!arenaReady;
        }else if(arenaBusy){
            Mm_ViewPair(-1,0,0,-1,-1,0,0,-1,0);
            arenaBusy=Mm_ViewLoading()||Mm_ArenaReading();
        }
        if(!confirmed && !mapExit && readOK && !arenaBusy && !Mm_ViewLoading() && !Mm_ArenaReading() && ok && mapAge>=5 && mapLoaded!=id)Map_Load(id);
    }
    Arena_VisualEnd();
    selected=music?cursor:playing;
    if((unsigned)selected>=(unsigned)count)selected=0;
    if(mapSong!=selected || !music){mapSong=selected;mapSongAge=0;}
    if(music && mapSongAge<18 && ++mapSongAge==18){
        int song=tracks[selected];
        if(song!=CHARSEL_BGM_RANDOM && song!=CHARSEL_BGM_LOCKED &&
           ((unsigned)song<=PORT_NATIVE_SONG_LAST || (unsigned)(song-PORT_SONG_FIRST_OFFSET)<(unsigned)gPortSongCount)){
            Bgm_Play(PORT_BGM_FILE(song));mapAudible=selected;
        }
    }
    if(!music && mapAudible>=0){
        int song=tracks[selected];
        if(selected!=mapAudible && song!=CHARSEL_BGM_RANDOM && song!=CHARSEL_BGM_LOCKED)Bgm_Play(PORT_BGM_FILE(song));
        else if(song==CHARSEL_BGM_RANDOM)Bgm_Stop();
        mapAudible=-1;
    }
    m->visible=1;m->stage=id;m->row=row;m->rows=(total+5)/6;m->col=col;
    int focus=music?2:col==6?1:0;
    m->clock=m->clock>=7199?3600:m->clock+1;
    m->focusAge=m->focus!=focus?0:m->focusAge<30?m->focusAge+1:30;
    if(music && m->cursor!=selected){
        m->dir=selected==(m->cursor+1)%count?1:-1;
        m->moveAge=0;
    }else if(m->moveAge<30)++m->moveAge;
    m->focus=focus;m->cursor=selected;m->count=count;
    m->preview=music&&mapAudible==selected;
    m->ready=!arenaBusy && mapOrbit>=6 && ok && arenaReady && gArenaStage==id;
    m->age=m->ready?mapOrbit-6:mapAge;
    Map_ViewInput(m,id,!focus && m->ready && mapOrbit>=24 && !confirmed && !mapExit);
    for(i=0;i<6;i++)m->grid[i]=(unsigned)(row*6+i)<(unsigned)total?tiles[row*6+i]:-1;
    for(i=0;i<5;i++)m->tracks[i]=tracks[(selected+count*2+i-2)%count];
    Arena_PublishPair(&frame);
    return arenaReady && gArenaStage>=0?2:1;
}

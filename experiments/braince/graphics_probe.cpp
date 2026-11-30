// Independent BrainBlox CE V11 avatar customization.
// No OpenBLOX assets or engine code; standard GDI only.
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <math.h>
#include <stdio.h>

static const int MAX_W=800,MAX_H=480,NEAR_Z=12;
static int OW=256,OH=192,mode=1,W=128,H=96;
static const int scales[]={33,50,67,100};
alignas(4) static uint16_t pixels[MAX_W*MAX_H];
static uint16_t zbuffer[MAX_W*MAX_H];
static int xmap[MAX_W],ymap[MAX_H];
enum Screen { TITLE, MAIN, MAPS, SETTINGS, PAUSE, GAME, COMPLETE, AVATAR };
static Screen screen=TITLE,settingsBack=MAIN;
static int selection=0,mapScroll=0,sensitivity=1;
static bool showFPS=false,musicEnabled=true,compact=false;
static TCHAR baseDir[MAX_PATH],mapPaths[65][MAX_PATH],mapNames[65][MAX_PATH];
static int mapCount=1;
static bool audioOK=false,musicPlaying=false;
static bool menuEnterHeld=false;
typedef BOOL (WINAPI *SoundProc)(LPCWSTR,HMODULE,DWORD);
static SoundProc soundProc=NULL;
static HMODULE soundLib=NULL;
static HFONT titleFont=NULL;
static TCHAR audioStatus[64]=TEXT("Not tested");
static RECT menuRows[8];
static int shownRows=0;
static HDC memdc;
static HBITMAP bitmap;
static HGDIOBJ oldbitmap;
static uint16_t* dib;
static RECT viewRect,statusRect,modeRect,exitRect;
static bool dirty=true,uncapped=false,firstPerson=false,jumpPending=false,grounded=false;
static bool keys[256];
static DWORD lastStep,interval,rTotal,uTotal,bTotal;
static DWORD simAccum;
static int moveRemX,moveRemZ,lastKey;
static const DWORD SIM_MS=33;
static int fps,rAvg,uAvg,bAvg,frames;
static int camX=0,camZ=-190,yaw=0;
static int camY=58,spawnX=0,spawnY=58,spawnZ=-190;
static int playerX=0,playerY=0,playerZ=-190,playerYaw=0,pitch=10,verticalSpeed=0,walkPhase=0;
static bool walking=false;
static const int PLAYER_H=48,PLAYER_R=10;
static const int CAMERA_DIST=128;
static bool imported=false;
static int skipped=0,approxRot=0;
static const int MAX_BOXES=512;
static const int sin128[128]={0,50,100,150,200,249,297,345,392,438,483,526,569,610,650,688,724,759,792,822,851,878,903,926,946,964,980,993,1004,1013,1019,1023,1024,1023,1019,1013,1004,993,980,964,946,926,903,878,851,822,792,759,724,688,650,610,569,526,483,438,392,345,297,249,200,150,100,50,0,-50,-100,-150,-200,-249,-297,-345,-392,-438,-483,-526,-569,-610,-650,-688,-724,-759,-792,-822,-851,-878,-903,-926,-946,-964,-980,-993,-1004,-1013,-1019,-1023,-1024,-1023,-1019,-1013,-1004,-993,-980,-964,-946,-926,-903,-878,-851,-822,-792,-759,-724,-688,-650,-610,-569,-526,-483,-438,-392,-345,-297,-249,-200,-150,-100,-50};
static int lo(int a,int b){return a<b?a:b;}
static int hi(int a,int b){return a>b?a:b;}
static int clamp(int a,int l,int h){return hi(l,lo(a,h));}
static uint16_t rgb(int r,int g,int b){return (uint16_t)(((r>>3)<<11)|((g>>2)<<5)|(b>>3));}
static const uint16_t palette[]={0xff66,0x0b56,0xa5e8,0xffff,0x18c6,0xf800,0x07e0,0x001f,0xf81f,0x07ff,0xfd20,0x8410,0x8010,0xd62c,0x8a43,0x04b0};
static const TCHAR* colorNames[]={TEXT("Yellow"),TEXT("Classic blue"),TEXT("Lime"),TEXT("White"),TEXT("Black"),TEXT("Red"),TEXT("Green"),TEXT("Blue"),TEXT("Pink"),TEXT("Cyan"),TEXT("Orange"),TEXT("Gray"),TEXT("Purple"),TEXT("Tan"),TEXT("Brown"),TEXT("Teal")};
static int avatarColors[6]={0,1,0,0,2,2},preset=0;
static int accessory=0;
static const TCHAR* accessoryNames[]={TEXT("None"),TEXT("Top hat"),TEXT("Baseball cap"),TEXT("Headphones"),TEXT("Sunglasses"),TEXT("Cardboard box"),TEXT("Traffic cone"),TEXT("Bucket"),TEXT("Crown"),TEXT("Antenna"),TEXT("Digital visor"),TEXT("Mechanical backpack"),TEXT("Monitor head")};
static const int presets[4][6]={{0,1,0,0,2,2},{3,4,3,3,4,4},{10,11,10,10,11,11},{9,12,9,9,7,7}};
static const TCHAR* presetNames[]={TEXT("Classic"),TEXT("Monochrome"),TEXT("Explorer"),TEXT("Cyber")};
static uint16_t shade(uint16_t c,int light){
    return (uint16_t)((((c>>11)*light/256)<<11)|((((c>>5)&63)*light/256)<<5)|((c&31)*light/256));
}
struct V {int x,y,z;};
struct P {int x,y,q;};
struct Box {int x0,y0,z0,x1,y1,z1;uint16_t c;bool nonSolid;};
static const Box demoBlocks[]={
    {-95,0,-40,-42,44,15,0xf945},{38,0,5,95,68,65,0x24bf},
    {-30,0,85,30,22,145,0xffc0},{-30,22,104,30,44,145,0xfcc0},
    {-30,44,123,30,66,145,0xfaa0},{-150,0,140,-102,112,195,0xd1de},
    {96,0,150,150,84,205,0x07ef},{-110,0,240,110,18,285,0xbdf7},
    {-110,18,240,-82,105,285,0x8c71},{82,18,240,110,105,285,0x8c71},
    {-110,105,240,110,125,285,0xdefb},
    {-165,0,-110,-135,75,-80,0x07e0},{130,0,-90,163,38,-55,0xf81f}
};
static Box blocks[MAX_BOXES];
static V rotatedVerts[MAX_BOXES][8];
static bool hasRotation[MAX_BOXES], hidden[MAX_BOXES];
static int NB=0;
enum Trigger { NORMAL, CHECKPOINT, HAZARD, FINISH };
static Trigger triggers[MAX_BOXES];
static int checkpoint=-1;
static bool completed=false;
static DWORD levelStart=0,finishTime=0;
static int respawns=0;
static TCHAR mapStatus[100]=TEXT("Built-in map");
struct Poly {P p[5];int n,depth;uint16_t color;};
static Poly polys[(MAX_BOXES+20)*6];
// Bounded, read-only XML place importer. No scripts or external entities.
struct PartData {
    int depth;bool workspace,part,spawn,hasPos,hasSize;
    double pos[3],size[3],rot[9],transparency;
    int brick;unsigned long color;bool hasColor,nonSolid;Trigger trigger;
};
static bool same(const char* a,const char* b){return strcmp(a,b)==0;}
static bool attr(const char* p,const char* end,const char* name,char* out,int cap){
    while(p<end){
        while(p<end&&isspace((unsigned char)*p))++p;
        const char* a=p;while(p<end&&!isspace((unsigned char)*p)&&*p!='='&&*p!='/')++p;
        int len=(int)(p-a);if(!len){++p;continue;}
        while(p<end&&isspace((unsigned char)*p))++p;
        if(p==end||*p!='=')continue;
        ++p;while(p<end&&isspace((unsigned char)*p))++p;
        if(p==end||(*p!='"'&&*p!='\''))return false;
        char q=*p++;const char* v=p;while(p<end&&*p!=q)++p;
        if(p==end)return false;
        if(len==(int)strlen(name)&&!strncmp(a,name,len)){
            int n=lo(cap-1,(int)(p-v));memcpy(out,v,n);out[n]=0;return true;
        }++p;
    }return false;
}
static uint16_t brickColor(int id){
    switch(id){
    case 1:return rgb(242,243,243);case 5:return rgb(215,197,154);
    case 21:return rgb(196,40,28);case 23:return rgb(13,105,172);
    case 24:return rgb(245,205,48);case 26:return rgb(27,42,53);
    case 28:return rgb(40,127,71);case 37:return rgb(75,151,75);
    case 194:return rgb(163,162,165);case 199:return rgb(99,95,98);
    case 101:return rgb(218,134,122);case 102:return rgb(110,153,202);
    case 106:return rgb(218,133,65);case 119:return rgb(164,189,71);
    default:return rgb(163,162,165);
    }
}
static bool finiteValue(double v){return v>=-1500&&v<=1500;}
static void finishPart(const PartData& p,bool& gotSpawn){
    if(!p.part||!p.workspace)return;
    if(!p.hasPos||!p.hasSize||(p.transparency>=0.99&&p.nonSolid&&p.trigger==NORMAL)||NB>=MAX_BOXES){++skipped;return;}
    double half[3]={};bool rotated=false;
    for(int i=0;i<3;++i){
        if(!finiteValue(p.pos[i])||!(p.size[i]>0&&p.size[i]<=1500)){++skipped;return;}
        for(int j=0;j<3;++j){
            double v=p.rot[3*i+j];if(!(v>=-1.01&&v<=1.01)){++skipped;return;}
            half[i]+=fabs(v)*p.size[j]*4;
            if(fabs(v-(i==j?1.0:0.0))>0.01)rotated=true;
        }
    }
    int low[3],high[3];
    for(int i=0;i<3;++i){int center=(int)(p.pos[i]*8);int radius=hi(1,(int)ceil(half[i]));low[i]=center-radius;high[i]=center+radius;}
    uint16_t c=p.hasColor?rgb((p.color>>16)&255,(p.color>>8)&255,p.color&255):brickColor(p.brick);
    int index=NB++;triggers[index]=p.trigger;
    blocks[index]={low[0],low[1],low[2],high[0],high[1],high[2],c,p.nonSolid};
    hidden[index]=p.transparency>=0.99;hasRotation[index]=rotated;
    if(rotated){
        ++approxRot;
        for(int k=0;k<8;++k){
            double local[3]={((k==1||k==2||k==5||k==6)?1:-1)*p.size[0]*4,((k==2||k==3||k==6||k==7)?1:-1)*p.size[1]*4,(k>=4?1:-1)*p.size[2]*4};
            int v[3];for(int i=0;i<3;++i){double x=p.pos[i]*8;for(int j=0;j<3;++j)x+=p.rot[i*3+j]*local[j];v[i]=(int)(x+(x>=0?0.5:-0.5));}
            rotatedVerts[index][k]={v[0],v[1],v[2]};
        }
    }
    if(p.spawn&&!gotSpawn){spawnX=(low[0]+high[0])/2;spawnZ=(low[2]+high[2])/2;spawnY=high[1]+58;gotSpawn=true;}
}
static bool parsePlace(const char* xml){
    static PartData stack[64];int sp=0,depth=0,propertyDepth=0;
    char property[48]={};bool gotSpawn=false,root=false;
    const char* p=xml;
    while(*p){
        const char* a=strchr(p,'<');if(!a)break;
        if(!strncmp(a,"<!--",4)){p=strstr(a+4,"-->");if(!p)return false;p+=3;continue;}
        if(!strncmp(a,"<![CDATA[",9)){p=strstr(a+9,"]]>");if(!p)return false;p+=3;continue;}
        if(!strncmp(a,"<!",2))return false; // no DTD
        if(!strncmp(a,"<?",2)){p=strstr(a+2,"?>");if(!p)return false;p+=2;continue;}
        const char* e=a+1;char quote=0;
        for(;*e;++e){if(quote){if(*e==quote)quote=0;}else if(*e=='"'||*e=='\'')quote=*e;else if(*e=='>')break;}
        if(!*e)return false;
        bool close=a[1]=='/',self=e>a+1&&e[-1]=='/';
        const char* n=a+1+(close?1:0),*ne=n;while(ne<e&&!isspace((unsigned char)*ne)&&*ne!='/')++ne;
        char tag[48]={};int len=lo(47,(int)(ne-n));memcpy(tag,n,len);
        if(close){
            if(depth<=0)return false;
            if(depth==propertyDepth){propertyDepth=0;property[0]=0;}
            if(same(tag,"Item")&&sp&&stack[sp-1].depth==depth){finishPart(stack[--sp],gotSpawn);}
            --depth;p=e+1;continue;
        }
        ++depth;if(depth>256)return false;
        if(same(tag,"roblox")&&depth==1)root=true;
        if(same(tag,"Item")){
            if(sp>=64)return false;
            char cls[48]={};attr(ne,e,"class",cls,sizeof(cls));
            bool inside=sp&&stack[sp-1].workspace;
            PartData t={};t.depth=depth;t.workspace=inside||same(cls,"Workspace");
            t.spawn=same(cls,"SpawnLocation");t.part=same(cls,"Part")||t.spawn||same(cls,"WedgePart")||same(cls,"TrussPart")||same(cls,"MeshPart");
            t.brick=194;t.rot[0]=t.rot[4]=t.rot[8]=1;
            stack[sp++]=t;
        }else if(sp&&stack[sp-1].part){
            PartData& t=stack[sp-1];
            if(depth==t.depth+2){
                property[0]=0;attr(ne,e,"name",property,sizeof(property));propertyDepth=depth;
                const char* v=e+1;char* end=NULL;
                if(same(property,"Name")){
                    while(isspace((unsigned char)*v))++v;
                    char name[32]={};int n=0;while(*v&&*v!='<'&&n<31)name[n++]=(char)tolower((unsigned char)*v++);
                    while(n&&isspace((unsigned char)name[n-1]))name[--n]=0;
                    if(same(name,"checkpoint"))t.trigger=CHECKPOINT;
                    else if(same(name,"hazard")||same(name,"killbrick"))t.trigger=HAZARD;
                    else if(same(name,"finish"))t.trigger=FINISH;
                    v=e+1;
                }
                if(same(property,"BrickColor")){long x=strtol(v,&end,10);if(end!=v&&x>=0&&x<10000)t.brick=(int)x;}
                if(same(property,"CanCollide")){while(isspace((unsigned char)*v))++v;t.nonSolid=!strncmp(v,"false",5)||*v=='0';}
                if(same(property,"Transparency")){double x=strtod(v,&end);if(end!=v)t.transparency=x;}
                if(same(property,"Color3uint8")||same(property,"Color")){unsigned long x=strtoul(v,&end,10);if(end!=v){t.color=x;t.hasColor=true;}}
            }else if(propertyDepth&&depth==propertyDepth+1){
                char* end=NULL;double v=strtod(e+1,&end);
                if(end!=e+1){
                    int axis=same(tag,"X")?0:same(tag,"Y")?1:same(tag,"Z")?2:-1;
                    if(axis>=0&&(same(property,"size")||same(property,"Size"))){t.size[axis]=v;t.hasSize=true;}
                    if(axis>=0&&(same(property,"CFrame")||same(property,"CoordinateFrame")||same(property,"Position"))){t.pos[axis]=v;t.hasPos=true;}
                    if(same(property,"CFrame")||same(property,"CoordinateFrame")){
                        if(strlen(tag)==3&&tag[0]=='R'&&tag[1]>='0'&&tag[1]<='2'&&tag[2]>='0'&&tag[2]<='2')t.rot[(tag[1]-'0')*3+tag[2]-'0']=v;
                    }
                }
            }
        }
        if(self){if(same(tag,"Item")&&sp&&stack[sp-1].depth==depth)finishPart(stack[--sp],gotSpawn);if(depth==propertyDepth){propertyDepth=0;property[0]=0;}--depth;}
        p=e+1;
    }
    if(!root||depth||sp||!NB)return false;
    if(!gotSpawn){
        // Prefer a broad, thin floor near the origin when no spawn exists.
        int best=-1;long bestArea=0;
        for(int i=0;i<NB;++i){const Box& b=blocks[i];int x=b.x1-b.x0,z=b.z1-b.z0,y=b.y1-b.y0;long area=(long)x*z;
            if(!b.nonSolid&&y<=32&&x>=64&&z>=64&&area>bestArea){best=i;bestArea=area;}}
        if(best>=0){const Box& b=blocks[best];spawnX=(b.x0+b.x1)/2;spawnZ=(b.z0+b.z1)/2;spawnY=b.y1+58;}
        else {spawnX=blocks[0].x0-40;spawnZ=blocks[0].z0-100;spawnY=blocks[0].y0+58;}
    }return true;
}
static void resetPosition(){playerX=spawnX;playerY=spawnY-58;playerZ=spawnZ;if(checkpoint>=0&&checkpoint<NB){const Box& b=blocks[checkpoint];playerX=(b.x0+b.x1)/2;playerY=b.y1;playerZ=(b.z0+b.z1)/2;}playerYaw=yaw=0;pitch=10;verticalSpeed=0;grounded=false;jumpPending=false;walking=false;walkPhase=0;moveRemX=moveRemZ=0;}
static void loadDemo(){
    checkpoint=-1;completed=false;respawns=0;memset(triggers,0,sizeof(triggers));
    memset(hasRotation,0,sizeof(hasRotation));memset(hidden,0,sizeof(hidden));
    NB=sizeof(demoBlocks)/sizeof(demoBlocks[0]);memcpy(blocks,demoBlocks,sizeof(demoBlocks));
    blocks[NB]={-25,0,-100,25,4,-60,0x07ff,false};triggers[NB++]=CHECKPOINT;
    blocks[NB]={-55,0,25,55,4,55,0xf800,false};triggers[NB++]=HAZARD;
    blocks[NB]={-25,0,320,25,4,360,0x07e0,false};triggers[NB++]=FINISH;
    imported=false;spawnX=0;spawnY=58;spawnZ=-190;resetPosition();
}
static bool loadPlace(const TCHAR* path){
    HANDLE f=CreateFile(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(f==INVALID_HANDLE_VALUE){lstrcpy(mapStatus,TEXT("No map.rbxlx / map.rbxl; demo"));return false;}
    DWORD size=GetFileSize(f,NULL),got=0;
    if(size==0||size>4*1024*1024){CloseHandle(f);lstrcpy(mapStatus,TEXT("Map exceeds 4 MB or empty; demo"));return false;}
    char* buf=(char*)malloc(size+1);
    if(!buf){CloseHandle(f);lstrcpy(mapStatus,TEXT("Map allocation failed; demo"));return false;}
    bool ok=ReadFile(f,buf,size,&got,NULL)&&got==size;CloseHandle(f);buf[size]=0;
    NB=skipped=approxRot=0;
    if(ok&&strncmp(buf,"<roblox!",8)!=0)ok=parsePlace(buf);else ok=false;
    free(buf);
    if(!ok){lstrcpy(mapStatus,TEXT("Unsupported/invalid XML map; demo"));return false;}
    imported=true;checkpoint=-1;completed=false;respawns=0;resetPosition();
    wsprintf(mapStatus,TEXT("XML %d parts | %d skipped | %d rotated"),NB,skipped,approxRot);return true;
}
static int np;
static int sy,cy,spitch,cpitch;
static V camera(V p){
    int dx=p.x-camX,dz=p.z-camZ,dy=p.y-camY;
    int x=(dx*cy-dz*sy)/1024,z=(dx*sy+dz*cy)/1024;
    return {x,(dy*cpitch+z*spitch)/1024,(z*cpitch-dy*spitch)/1024};
}
// Conservative bounding sphere test, using an L1 radius and rounding margin.
static bool visibleBounds(int x0,int y0,int z0,int x1,int y1,int z1){
    V c=camera({(x0+x1)/2,(y0+y1)/2,(z0+z1)/2});
    int r=(x1-x0+y1-y0+z1-z0+3)/2+8;
    if(c.z+r<NEAR_Z)return false;
    // Keep large objects and near-plane intersections.
    if(c.z<=r+NEAR_Z)return true;
    int focal=W*5/8;
    if((abs(c.x)-r)*focal>(c.z+r)*(W/2+2))return false;
    if((abs(c.y)-r)*focal>(c.z+r)*(H/2+2))return false;
    // Far distance is deliberately generous, and bounds-aware.
    if(c.z-r>12000)return false;
    return true;
}
static V intersectNear(V a,V b){
    int n=NEAR_Z-a.z,d=b.z-a.z;
    return {a.x+(int)((int64_t)(b.x-a.x)*n/d),a.y+(int)((int64_t)(b.y-a.y)*n/d),NEAR_Z};
}
static bool project(const V* world,uint16_t color,Poly& out){
    V in[4],clipped[6];int n=0;
    for(int i=0;i<4;++i)in[i]=camera(world[i]);
    for(int i=0;i<4;++i){
        V a=in[(i+3)%4],b=in[i];
        bool ia=a.z>=NEAR_Z,ib=b.z>=NEAR_Z;
        if(ia!=ib)clipped[n++]=intersectNear(a,b);
        if(ib)clipped[n++]=b;
    }
    if(n<3||n>5)return false;
    int focal=W*5/8,depth=0;
    int minx=100000,maxx=-100000,miny=100000,maxy=-100000;
    for(int i=0;i<n;++i){
        V v=clipped[i];
        P p={W/2+v.x*focal/v.z,H/2-v.y*focal/v.z,(int)(786420/v.z)};
        out.p[i]=p;depth+=v.z;
        minx=lo(minx,p.x);maxx=hi(maxx,p.x);miny=lo(miny,p.y);maxy=hi(maxy,p.y);
    }
    if(maxx<0||maxy<0||minx>=W||miny>=H)return false;
    out.n=n;out.depth=depth/n;out.color=color;return true;
}
// Scanline polygon fill: the clipped faces are convex. Only a few divisions per row.
// Reciprocal table for the common short scanline widths.
static uint32_t spanRecip[MAX_W+1];
static void drawPoly(const Poly& p){
    int ymin=H,ymax=-1;
    for(int i=0;i<p.n;++i){ymin=lo(ymin,p.p[i].y);ymax=hi(ymax,p.p[i].y);}
    ymin=hi(0,ymin);ymax=lo(H-1,ymax);
    struct Edge {int start,end,x,q,dx,dq;};
    Edge edges[5];int count=0;
    for(int i=0;i<p.n;++i){
        P a=p.p[i],b=p.p[(i+1)%p.n];if(a.y>b.y){P t=a;a=b;b=t;}
        if(a.y==b.y||b.y<=ymin||a.y>ymax)continue;
        int start=hi(ymin,a.y),end=lo(ymax+1,b.y),dy=b.y-a.y;
        int dx=(int)((int64_t)(b.x-a.x)*256/dy),dq=(b.q-a.q)*256/dy;
        edges[count++]={start,end,(int)((int64_t)a.x*256+(int64_t)dx*(start-a.y)),a.q*256+dq*(start-a.y),dx,dq};
    }
    for(int y=ymin;y<=ymax;++y){
        int left=100000,right=-100000,lq=0,rq=0;
        for(int i=0;i<count;++i){
            Edge& e=edges[i];if(y<e.start||y>=e.end)continue;
            int x=e.x/256,q=e.q/256;
            if(x<left){left=x;lq=q;}if(x>right){right=x;rq=q;}
            e.x+=e.dx;e.q+=e.dq;
        }
        if(left>right||right<0||left>=W)continue;
        int start=hi(0,left),end=lo(W-1,right);
        int width=right-left,delta=(rq-lq)*256;
        int dq=0;
        if(width>0){
            if(width<=MAX_W){
                // Q16 reciprocal, split product to avoid 64-bit division.
                uint32_t magnitude=(uint32_t)abs(delta),recip=spanRecip[width];
                uint32_t step=(magnitude>>16)*recip+(((magnitude&65535u)*recip)>>16);
                while(step*(uint32_t)width>magnitude)--step;
                while((step+1)*(uint32_t)width<=magnitude)++step;
                dq=delta<0?-(int)step:(int)step;
            }else dq=delta/width;
        }
        int q=lq*256+dq*(start-left);
        uint16_t* dst=pixels+y*W+start;uint16_t* z=zbuffer+y*W+start;
        int countPixels=end-start+1;
        const uint16_t color=p.color;
        // Constant-depth faces need no per-pixel interpolation.
        if(dq==0){
            uint16_t depth=(uint16_t)clamp(q>>8,1,65535);
            while(countPixels--){if(depth>=*z){*z=depth;*dst=color;}++z;++dst;}
        }else{
            while(countPixels--){
                uint16_t depth=(uint16_t)clamp(q>>8,1,65535);
                if(depth>=*z){*z=depth;*dst=color;}
                q+=dq;++z;++dst;
            }
        }
    }
}
static void face(const V* v,uint16_t c){
    if(np<(MAX_BOXES+20)*6&&project(v,c,polys[np]))++np;
}
static void addBox(const Box& b){
    int a=b.x0,d=b.x1,e=b.y0,f=b.y1,g=b.z0,h=b.z1;
    // Axis-aligned backface culling; camera never enters solid blocks.
    if(camZ<g){V v[4]={{a,e,g},{d,e,g},{d,f,g},{a,f,g}};face(v,shade(b.c,210));}
    if(camZ>h){V v[4]={{a,e,h},{d,e,h},{d,f,h},{a,f,h}};face(v,shade(b.c,180));}
    if(camX<a){V v[4]={{a,e,g},{a,e,h},{a,f,h},{a,f,g}};face(v,shade(b.c,155));}
    if(camX>d){V v[4]={{d,e,g},{d,e,h},{d,f,h},{d,f,g}};face(v,shade(b.c,185));}
    if(camY>f){V v[4]={{a,f,g},{d,f,g},{d,f,h},{a,f,h}};face(v,b.c);}
    if(camY<e){V v[4]={{a,e,g},{d,e,g},{d,e,h},{a,e,h}};face(v,shade(b.c,110));}
}
// Camera follows the player; pull it in when a wall is behind the avatar.
static bool cameraBlocked(int x,int y,int z){
    if(!imported&&y<3)return true;
    for(int i=0;i<NB;++i){const Box& b=blocks[i];
        if(!b.nonSolid&&x>b.x0-3&&x<b.x1+3&&y>b.y0-3&&y<b.y1+3&&z>b.z0-3&&z<b.z1+3)return true;
    }return false;
}
static bool drawAvatar;
static void updateCamera(){
    sy=sin128[yaw&127];cy=sin128[(yaw+32)&127];
    spitch=sin128[pitch&127];cpitch=sin128[(pitch+32)&127];
    int targetY=playerY+36;
    if(firstPerson){camX=playerX;camY=playerY+42;camZ=playerZ;drawAvatar=false;return;}
    int dist=CAMERA_DIST;
    for(int d=8;d<=CAMERA_DIST;d+=8){
        int horizontal=d*cpitch/1024;
        if(cameraBlocked(playerX-horizontal*sy/1024,targetY+d*spitch/1024,playerZ-horizontal*cy/1024)){dist=d-8;break;}
    }
    if(dist<35){camX=playerX;camY=playerY+42;camZ=playerZ;drawAvatar=false;return;}
    int horizontal=dist*cpitch/1024;
    camX=playerX-horizontal*sy/1024;camZ=playerZ-horizontal*cy/1024;
    camY=targetY+dist*spitch/1024;drawAvatar=true;
}
static void avatarBox(int x0,int y0,int z0,int x1,int y1,int z1,int pivotY,int swing,uint16_t color){
    V v[8]={{x0,y0,z0},{x1,y0,z0},{x1,y1,z0},{x0,y1,z0},{x0,y0,z1},{x1,y0,z1},{x1,y1,z1},{x0,y1,z1}};
    int sn=sin128[playerYaw&127],cs=sin128[(playerYaw+32)&127];
    int ss=sin128[swing&127],cc=sin128[(swing+32)&127];
    for(int i=0;i<8;++i){
        int x=v[i].x,y=v[i].y-pivotY,z=v[i].z;
        int yy=(y*cc-z*ss)/1024+pivotY,zz=(y*ss+z*cc)/1024;
        v[i]={playerX+(x*cs+zz*sn)/1024,playerY+yy,playerZ+(zz*cs-x*sn)/1024};
    }
    static const int ids[6][4]={{0,3,2,1},{4,5,6,7},{0,4,7,3},{1,2,6,5},{0,1,5,4},{3,7,6,2}};
    static const int lights[6]={210,180,155,185,110,256};
    for(int f=0;f<6;++f){
        V q[4];for(int j=0;j<4;++j)q[j]=v[ids[f][j]];
        V a={q[1].x-q[0].x,q[1].y-q[0].y,q[1].z-q[0].z};
        V b={q[2].x-q[0].x,q[2].y-q[0].y,q[2].z-q[0].z};
        int nx=a.y*b.z-a.z*b.y,ny=a.z*b.x-a.x*b.z,nz=a.x*b.y-a.y*b.x;
        if(nx*(camX-q[0].x)+ny*(camY-q[0].y)+nz*(camZ-q[0].z)>0)face(q,shade(color,lights[f]));
    }
}
static void accessoryBox(int x,int y,int z,int X,int Y,int Z,uint16_t c){avatarBox(x,y,z,X,Y,Z,36,0,c);}
static void addAccessory(){
    uint16_t dark=rgb(30,33,38),metal=rgb(150,160,170),red=rgb(220,45,40),gold=rgb(245,190,35),cyan=rgb(30,230,220);
    switch(accessory){
    case 1: accessoryBox(-9,48,-9,9,50,9,dark);accessoryBox(-6,50,-6,6,60,6,dark);break;
    case 2: accessoryBox(-7,46,-7,7,52,7,red);accessoryBox(-7,47,7,7,49,13,red);break;
    case 3: accessoryBox(-8,48,-3,8,50,3,dark);accessoryBox(-9,39,-4,-6,49,4,dark);accessoryBox(6,39,-4,9,49,4,dark);break;
    case 4: accessoryBox(-6,42,6,-1,46,8,dark);accessoryBox(1,42,6,6,46,8,dark);accessoryBox(-1,44,6,1,45,8,dark);break;
    case 5: accessoryBox(-9,48,-9,9,62,9,rgb(170,120,65));accessoryBox(-2,48,9,2,62,10,rgb(215,180,120));break;
    case 6: accessoryBox(-9,48,-9,9,50,9,red);accessoryBox(-6,50,-6,6,54,6,rgb(245,120,20));accessoryBox(-4,54,-4,4,58,4,rgb(245,120,20));accessoryBox(-2,58,-2,2,62,2,rgb(245,120,20));break;
    case 7: accessoryBox(-8,48,-8,8,59,8,metal);accessoryBox(-9,48,-9,9,50,9,dark);break;
    case 8: accessoryBox(-8,48,-8,8,51,8,gold);for(int x=-7;x<=5;x+=6)accessoryBox(x,51,-7,x+2,57,-5,gold);for(int x=-7;x<=5;x+=6)accessoryBox(x,51,5,x+2,57,7,gold);break;
    case 9: accessoryBox(-2,48,-2,2,51,2,metal);accessoryBox(-1,51,-1,1,60,1,metal);accessoryBox(-2,60,-2,2,64,2,red);break;
    case 10: accessoryBox(-7,40,6,7,47,8,dark);accessoryBox(-5,42,8,5,45,9,cyan);break;
    case 11: accessoryBox(-7,20,-11,7,35,-5,metal);accessoryBox(-5,23,-13,5,32,-11,dark);accessoryBox(-3,25,-14,3,28,-13,cyan);break;
    case 12: accessoryBox(-9,35,-8,9,51,8,metal);accessoryBox(-8,37,8,8,49,9,dark);accessoryBox(-5,42,9,-2,46,10,rgb(100,245,130));accessoryBox(2,42,9,5,46,10,rgb(100,245,130));accessoryBox(-2,39,9,2,40,10,rgb(100,245,130));break;
    }
}
static void addAvatar(){
    int swing=walking?sin128[walkPhase&127]*10/1024:0;
    if(!grounded)swing=0;
    uint16_t shirt=palette[avatarColors[1]];
    avatarBox(-7,0,-5,0,18,5,18,swing,palette[avatarColors[4]]);
    avatarBox(0,0,-5,7,18,5,18,-swing,palette[avatarColors[5]]);
    avatarBox(-8,18,-5,8,36,5,36,0,shirt);
    avatarBox(-15,18,-4,-8,36,4,36,-swing,palette[avatarColors[2]]);
    avatarBox(8,18,-4,15,36,4,36,swing,palette[avatarColors[3]]);
    avatarBox(-6,36,-6,6,48,6,36,0,palette[avatarColors[0]]);
    addAccessory();
}
static void addRotated(int index){
    static const int ids[6][4]={{0,3,2,1},{4,5,6,7},{0,4,7,3},{1,2,6,5},{0,1,5,4},{3,7,6,2}};
    static const int lights[6]={210,180,155,185,110,256};
    for(int f=0;f<6;++f){
        V q[4];for(int j=0;j<4;++j)q[j]=rotatedVerts[index][ids[f][j]];
        V a={q[1].x-q[0].x,q[1].y-q[0].y,q[1].z-q[0].z};
        V b={q[2].x-q[0].x,q[2].y-q[0].y,q[2].z-q[0].z};
        int64_t nx=(int64_t)a.y*b.z-(int64_t)a.z*b.y,ny=(int64_t)a.z*b.x-(int64_t)a.x*b.z,nz=(int64_t)a.x*b.y-(int64_t)a.y*b.x;
        if(nx*(camX-q[0].x)+ny*(camY-q[0].y)+nz*(camZ-q[0].z)>=0)face(q,shade(blocks[index].c,lights[f]));
    }
}
static void render(){
    if(!spanRecip[1])for(int i=1;i<=MAX_W;++i)spanRecip[i]=65536u/i;
    memset(zbuffer,0,W*H*sizeof(uint16_t));
    updateCamera();
    uint16_t sky=rgb(135,190,235),ground=rgb(101,156,73);
    int horizon=clamp(H/2-(W*5/8)*spitch/cpitch,0,H);
    // Fill paired RGB565 pixels with aligned 32-bit stores.
    int skyCount=imported?W*H:horizon*W;
    int total=W*H;
    uint32_t skyPair=(uint32_t)sky|((uint32_t)sky<<16),groundPair=(uint32_t)ground|((uint32_t)ground<<16);
    typedef uint32_t AliasWord __attribute__((may_alias));
    AliasWord* pairs=(AliasWord*)pixels;
    int i=0;for(;i<skyCount/2;++i)pairs[i]=skyPair;
    for(;i<total/2;++i)pairs[i]=groundPair;
    if(skyCount&1)pixels[skyCount-1]=sky;
    if(total&1)pixels[total-1]=skyCount==total?sky:ground;
    // Collect visible geometry, then draw nearer faces first.
    np=0;for(int i=0;i<NB;++i){if(hidden[i])continue;const Box& b=blocks[i];if(!visibleBounds(b.x0,b.y0,b.z0,b.x1,b.y1,b.z1))continue;if(hasRotation[i])addRotated(i);else addBox(blocks[i]);}
    if(drawAvatar)addAvatar();
    static int next[(MAX_BOXES+20)*6];
    int head[32];for(int i=0;i<32;++i)head[i]=-1;
    for(int i=np-1;i>=0;--i){int bucket=clamp(polys[i].depth/64,0,31);next[i]=head[bucket];head[bucket]=i;}
    for(int bucket=0;bucket<32;++bucket)for(int i=head[bucket];i>=0;i=next[i])drawPoly(polys[i]);
    if(!imported)for(int z=-480;z<480;z+=80)for(int x=-480;x<480;x+=80){
        if(!visibleBounds(x,0,z,x+80,0,z+80))continue;
        V v[4]={{x,0,z},{x+80,0,z},{x+80,0,z+80},{x,0,z+80}};
        Poly p;
        if(project(v,((x/80+z/80)&1)?rgb(98,151,70):rgb(111,166,80),p))drawPoly(p);
    }

}
static void setMode(int m){
    mode=m;W=hi(2,OW*scales[m]/100);H=hi(2,OH*scales[m]/100);
    for(int x=0;x<OW;++x)xmap[x]=x*W/OW;
    for(int y=0;y<OH;++y)ymap[y]=y*H/OH;
    dirty=true;
}
static void upscale(){
    if(W==OW&&H==OH){memcpy(dib,pixels,OW*OH*2);return;}
    // Nearest-neighbor in RAM/DIB, no GDI scaling. Reuse identical rows.
    for(int y=0;y<OH;++y){
        uint16_t* dst=dib+y*OW;
        if(y&&ymap[y]==ymap[y-1])memcpy(dst,dst-OW,OW*2);
        else {
            const uint16_t* src=pixels+ymap[y]*W;
            if(W*2==OW){for(int x=0;x<W;++x){dst[2*x]=src[x];dst[2*x+1]=src[x];}}
            else for(int x=0;x<OW;++x)dst[x]=src[xmap[x]];
        }
    }
}
static bool overlaps(const Box& b,int x,int z){
    return x+PLAYER_R>b.x0&&x-PLAYER_R<b.x1&&z+PLAYER_R>b.z0&&z-PLAYER_R<b.z1;
}
static bool freeAt(int x,int y,int z){
    if(imported&&(x<spawnX-3000||x>spawnX+3000||z<spawnZ-3000||z>spawnZ+3000))return false;
    for(int i=0;i<NB;++i){const Box& b=blocks[i];
        if(!b.nonSolid&&b.y0<y+PLAYER_H&&b.y1>y&&overlaps(b,x,z))return false;
    }return true;
}
static void verticalStep(){
    if(jumpPending&&grounded){verticalSpeed=10;grounded=false;}
    jumpPending=false;
    int oldY=playerY;
    int next=oldY+verticalSpeed;
    if(verticalSpeed<=0){
        int floor=-100000;
        if(!imported&&playerX>-480&&playerX<480&&playerZ>-480&&playerZ<480&&oldY>=0&&next<=0)floor=0;
        for(int i=0;i<NB;++i){const Box& b=blocks[i];
            if(!b.nonSolid&&overlaps(b,playerX,playerZ)&&oldY>=b.y1&&next<=b.y1)floor=hi(floor,b.y1);
        }
        if(floor!=-100000){playerY=floor;verticalSpeed=0;grounded=true;}
        else {playerY=next;verticalSpeed=hi(-24,verticalSpeed-1);grounded=false;}
    }else{
        int ceiling=100000;
        for(int i=0;i<NB;++i){const Box& b=blocks[i];
            if(!b.nonSolid&&overlaps(b,playerX,playerZ)&&oldY+PLAYER_H<=b.y0&&next+PLAYER_H>=b.y0)ceiling=lo(ceiling,b.y0-PLAYER_H);
        }
        if(ceiling!=100000){playerY=ceiling;verticalSpeed=0;}
        else {playerY=next;--verticalSpeed;}
        grounded=false;
    }
    if(playerY<spawnY-1200){++respawns;resetPosition();}
}
static void simulate(){
    if(keys[VK_LEFT]||keys['J']||keys['Q'])yaw=(yaw+128-sensitivity)&127;
    if(keys[VK_RIGHT]||keys['L']||keys['E'])yaw=(yaw+sensitivity)&127;
    if(keys[VK_UP]||keys['I'])pitch=hi(-8,pitch-sensitivity);
    if(keys[VK_DOWN]||keys['K'])pitch=lo(22,pitch+sensitivity);
    int f=(keys['W']?1:0)-(keys['S']?1:0);
    int s=(keys['D']?1:0)-(keys['A']?1:0);
    int oldX=playerX,oldZ=playerZ;
    if(f||s){
        int sn=sin128[yaw],cs=sin128[(yaw+32)&127];
        int dist=f&&s?724:1024;
        int vx=(sn*f+cs*s)*4*dist/1024+moveRemX;
        int vz=(cs*f-sn*s)*4*dist/1024+moveRemZ;
        int dx=vx/1024,dz=vz/1024;
        moveRemX=vx-dx*1024;moveRemZ=vz-dz*1024;
        if(freeAt(playerX+dx,playerY,playerZ))playerX+=dx;else moveRemX=0;
        if(freeAt(playerX,playerY,playerZ+dz))playerZ+=dz;else moveRemZ=0;
        int direction=f>0?(s>0?16:s<0?-16:0):f<0?(s>0?48:s<0?-48:64):(s>0?32:-32);
        int target=(yaw+direction)&127;int delta=((target-playerYaw+192)&127)-64;
        playerYaw=(playerYaw+clamp(delta,-7,7)+128)&127;
    }else moveRemX=moveRemZ=0;
    walking=playerX!=oldX||playerZ!=oldZ;
    if(walking)walkPhase=(walkPhase+8)&127;
    else walkPhase=0;
    verticalStep();
    for(int i=0;i<NB;++i){const Box& b=blocks[i];if(triggers[i]==HAZARD&&overlaps(b,playerX,playerZ)&&playerY<=b.y1&&playerY+PLAYER_H>=b.y0){++respawns;resetPosition();return;}}
    for(int i=0;i<NB;++i){const Box& b=blocks[i];if(triggers[i]==NORMAL||!overlaps(b,playerX,playerZ)||playerY>b.y1||playerY+PLAYER_H<b.y0)continue;
        if(triggers[i]==CHECKPOINT)checkpoint=i;
        if(triggers[i]==FINISH){completed=true;finishTime=GetTickCount()-levelStart;return;}
    }
}
static void step(DWORD now){
    DWORD elapsed=now-lastStep;lastStep=now;
    simAccum+=elapsed>132?132:elapsed;
    while(simAccum>=SIM_MS&&!completed){simulate();simAccum-=SIM_MS;}
}
static bool appPath(TCHAR* out,const TCHAR* suffix){
    if(!baseDir[0]||lstrlen(baseDir)+lstrlen(suffix)>=MAX_PATH)return false;
    lstrcpy(out,baseDir);lstrcat(out,suffix);return true;
}
static void initPath(){
    DWORD n=GetModuleFileName(NULL,baseDir,MAX_PATH);
    if(!n||n>=MAX_PATH){baseDir[0]=0;return;}
    while(n&&baseDir[n-1]!=TEXT('\\'))--n;
    if(!n){baseDir[0]=0;return;}baseDir[n]=0;
}
static void readAvatar(){
    TCHAR path[MAX_PATH];if(!appPath(path,TEXT("avatar.ini")))return;
    HANDLE f=CreateFile(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(f==INVALID_HANDLE_VALUE)return;
    char buf[128];DWORD n=0;bool ok=ReadFile(f,buf,sizeof(buf)-1,&n,NULL);CloseHandle(f);if(!ok)return;buf[n]=0;
    int a[6],acc=0;sscanf(buf,"%*d %*d %*d %*d %*d %*d %d",&acc);accessory=clamp(acc,0,12);
    if(sscanf(buf,"%d %d %d %d %d %d",&a[0],&a[1],&a[2],&a[3],&a[4],&a[5])==6){
        for(int i=0;i<6;++i)avatarColors[i]=clamp(a[i],0,15);
        preset=-1;for(int i=0;i<4;++i)if(!memcmp(avatarColors,presets[i],sizeof(a)))preset=i;
    }
}
static void saveAvatar(){
    TCHAR path[MAX_PATH];if(!appPath(path,TEXT("avatar.ini")))return;
    HANDLE f=CreateFile(path,GENERIC_WRITE,0,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);if(f==INVALID_HANDLE_VALUE)return;
    char buf[128];int n=sprintf(buf,"%d %d %d %d %d %d %d\n",avatarColors[0],avatarColors[1],avatarColors[2],avatarColors[3],avatarColors[4],avatarColors[5],accessory);
    DWORD written;WriteFile(f,buf,n,&written,NULL);CloseHandle(f);
}
static void readSettings(){
    TCHAR path[MAX_PATH];if(!appPath(path,TEXT("settings.ini")))return;
    HANDLE f=CreateFile(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(f==INVALID_HANDLE_VALUE)return;
    char buf[256];DWORD got=0;
    bool ok=ReadFile(f,buf,sizeof(buf)-1,&got,NULL);CloseHandle(f);if(!ok)return;buf[got]=0;
    int m,u,h,mu,se,co;
    if(sscanf(buf,"resolution=%d\nfaster=%d\nfps=%d\nmusic=%d\nsensitivity=%d\ncompact=%d",&m,&u,&h,&mu,&se,&co)==6){
        mode=clamp(m,0,3);uncapped=u!=0;showFPS=h!=0;musicEnabled=mu!=0;sensitivity=clamp(se,1,3);compact=co!=0;
    }
}
static void saveSettings(){
    TCHAR path[MAX_PATH];if(!appPath(path,TEXT("settings.ini")))return;
    HANDLE f=CreateFile(path,GENERIC_WRITE,0,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    if(f==INVALID_HANDLE_VALUE)return;
    char buf[256];int n=sprintf(buf,"resolution=%d\nfaster=%d\nfps=%d\nmusic=%d\nsensitivity=%d\ncompact=%d\n",mode,(int)uncapped,(int)showFPS,(int)musicEnabled,sensitivity,(int)compact);
    DWORD written;WriteFile(f,buf,n,&written,NULL);CloseHandle(f);
}
// Resolve audio dynamically so firmware without PlaySound can still run.
static void initAudio(){
    const TCHAR* libs[]={TEXT("coredll.dll"),TEXT("winmm.dll")};
    for(int i=0;i<2;++i){
        HMODULE lib=LoadLibrary(libs[i]);if(!lib)continue;
        FARPROC p=GetProcAddress(lib,TEXT("PlaySoundW"));
        if(!p)p=GetProcAddress(lib,TEXT("PlaySound"));
        if(p){soundLib=lib;soundProc=(SoundProc)p;audioOK=true;return;}
        FreeLibrary(lib);
    }
    lstrcpy(audioStatus,TEXT("Audio API unavailable"));
}
static void stopMusic(){
    if(musicPlaying&&soundProc)soundProc(NULL,NULL,0);
    musicPlaying=false;
}
static void updateMusic(){
    bool wanted=musicEnabled&&(screen==TITLE||screen==MAIN||screen==MAPS||screen==AVATAR||(screen==SETTINGS&&settingsBack==MAIN));
    if(!wanted){stopMusic();return;}
    if(musicPlaying||!audioOK)return;
    TCHAR path[MAX_PATH];if(!appPath(path,TEXT("menu.wav")))return;
    if(GetFileAttributes(path)==0xffffffffu){lstrcpy(audioStatus,TEXT("menu.wav missing"));return;}
    musicPlaying=soundProc(path,NULL,0x20000u|1u|2u|8u)!=FALSE;
    lstrcpy(audioStatus,musicPlaying?TEXT("Playing WAV"):TEXT("WAV playback failed"));
}
static void addMap(const TCHAR* suffix,const TCHAR* name){
    if(mapCount>=65||!appPath(mapPaths[mapCount],suffix))return;
    lstrcpy(mapNames[mapCount],name);++mapCount;
}
static void findMaps(){
    mapCount=1;mapScroll=0;lstrcpy(mapNames[0],TEXT("Built-in test world"));
    TCHAR path[MAX_PATH];const TCHAR* names[]={TEXT("map.rbxlx"),TEXT("map.rbxl")};
    for(int i=0;i<2;++i)if(appPath(path,names[i])&&GetFileAttributes(path)!=0xffffffffu)addMap(names[i],names[i]);
    if(!appPath(path,TEXT("maps\\*")))return;
    WIN32_FIND_DATA fd;HANDLE h=FindFirstFile(path,&fd);if(h==INVALID_HANDLE_VALUE)return;
    do{
        if(fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)continue;
        const TCHAR* ext=fd.cFileName+lstrlen(fd.cFileName);
        while(ext>fd.cFileName&&*ext!=TEXT('.'))--ext;
        if(lstrcmpi(ext,TEXT(".rbxlx"))&&lstrcmpi(ext,TEXT(".rbxl")))continue;
        TCHAR rel[MAX_PATH];if(lstrlen(fd.cFileName)+6>=MAX_PATH)continue;
        lstrcpy(rel,TEXT("maps\\"));lstrcat(rel,fd.cFileName);addMap(rel,fd.cFileName);
    }while(mapCount<65&&FindNextFile(h,&fd));
    FindClose(h);
}
static void resetStats(){
    interval=GetTickCount();frames=fps=rAvg=uAvg=bAvg=0;rTotal=uTotal=bTotal=0;
}
static bool layout(HWND hwnd){
    RECT r;GetClientRect(hwnd,&r);int w=r.right,h=r.bottom;
    if(w<4||h<30)return false;
    int nw=lo(MAX_W,compact?lo(w,256):w)&~1;
    int nh=lo(MAX_H,compact?lo(h-24,192):h-24);
    if(!bitmap||nw!=OW||nh!=OH){
        struct Info{BITMAPINFOHEADER header;DWORD masks[3];} bi={};
        bi.header.biSize=sizeof(BITMAPINFOHEADER);bi.header.biWidth=nw;bi.header.biHeight=-nh;
        bi.header.biPlanes=1;bi.header.biBitCount=16;bi.header.biCompression=BI_BITFIELDS;
        bi.masks[0]=0xf800;bi.masks[1]=0x07e0;bi.masks[2]=0x001f;
        void* ptr=NULL;HBITMAP next=CreateDIBSection(memdc,(BITMAPINFO*)&bi,DIB_RGB_COLORS,&ptr,NULL,0);
        if(!next||!ptr){if(next)DeleteObject(next);return false;}
        HGDIOBJ prev=SelectObject(memdc,next);
        if(!prev||prev==(HGDIOBJ)-1){DeleteObject(next);return false;}
        if(bitmap)DeleteObject(bitmap);else oldbitmap=prev;
        bitmap=next;dib=(uint16_t*)ptr;OW=nw;OH=nh;setMode(mode);
    }
    int x=(w-OW)/2,y=24+(h-24-OH)/2;
    viewRect={x,y,x+OW,y+OH};statusRect={0,0,w,24};
    modeRect={0,0,55,24};exitRect={55,0,110,24};return true;
}
static void setScreen(HWND hwnd,Screen next){
    KillTimer(hwnd,1);screen=next;selection=0;mapScroll=0;
    memset(keys,0,sizeof(keys));jumpPending=false;moveRemX=moveRemZ=0;simAccum=0;
    if(next==GAME){lastStep=GetTickCount();resetStats();dirty=true;SetTimer(hwnd,1,uncapped?10:33,NULL);}
    updateMusic();InvalidateRect(hwnd,NULL,FALSE);
}
static void settings(HWND hwnd,Screen back){settingsBack=back;setScreen(hwnd,SETTINGS);}
static int countRows(){switch(screen){case COMPLETE:return 2;case AVATAR:return 9;case MAIN:return 4;case MAPS:return mapCount;case SETTINGS:return 7;case PAUSE:return 4;default:return 0;}}
static void moveSelection(HWND hwnd,int delta){
    int count=countRows();if(!count)return;selection=(selection+delta+count)%count;
    if(screen==MAPS){if(selection<mapScroll)mapScroll=selection;if(selection>=mapScroll+shownRows&&shownRows>0)mapScroll=selection-shownRows+1;}
    InvalidateRect(hwnd,NULL,FALSE);
}
static void startMap(HWND hwnd,int index){
    if(index==0){loadDemo();lstrcpy(mapStatus,TEXT("Built-in map"));}
    else if(!loadPlace(mapPaths[index])){
        MessageBox(hwnd,mapStatus,TEXT("BrainBlox - Map not loaded"),MB_OK);return;
    }
    levelStart=GetTickCount();setScreen(hwnd,GAME);
}
static void back(HWND hwnd){
    switch(screen){case AVATAR:saveAvatar();setScreen(hwnd,MAIN);break;case COMPLETE:setScreen(hwnd,MAPS);break;case GAME:setScreen(hwnd,PAUSE);break;case PAUSE:setScreen(hwnd,GAME);break;
    case SETTINGS:saveSettings();setScreen(hwnd,settingsBack);break;case MAPS:setScreen(hwnd,MAIN);break;
    case MAIN:setScreen(hwnd,TITLE);break;case TITLE:DestroyWindow(hwnd);break;}
}
static void activate(HWND hwnd,int dir=1){
    if(screen==TITLE){setScreen(hwnd,MAIN);return;}
    if(screen==MAIN){if(selection==0){findMaps();setScreen(hwnd,MAPS);}else if(selection==1)setScreen(hwnd,AVATAR);else if(selection==2)settings(hwnd,MAIN);else DestroyWindow(hwnd);}
    else if(screen==AVATAR){
        if(selection==8){back(hwnd);return;}
        if(selection==7){accessory=(accessory+dir+13)%13;saveAvatar();InvalidateRect(hwnd,NULL,FALSE);return;}
        if(selection==0){preset=(preset<0?(dir>0?0:3):(preset+dir+4)%4);memcpy(avatarColors,presets[preset],sizeof(avatarColors));}
        else {int& c=avatarColors[selection-1];c=(c+dir+16)%16;preset=-1;}
        saveAvatar();InvalidateRect(hwnd,NULL,FALSE);
    }
    else if(screen==MAPS)startMap(hwnd,selection);
    else if(screen==COMPLETE){if(selection==0){findMaps();setScreen(hwnd,MAPS);}else setScreen(hwnd,MAIN);}
    else if(screen==PAUSE){
        if(selection==0)setScreen(hwnd,GAME);else if(selection==1){resetPosition();setScreen(hwnd,GAME);}
        else if(selection==2)settings(hwnd,PAUSE);else setScreen(hwnd,MAIN);
    }else if(screen==SETTINGS){
        switch(selection){
        case 0:setMode((mode+dir+4)%4);break;
        case 1:uncapped=!uncapped;break;
        case 2:showFPS=!showFPS;break;
        case 3:musicEnabled=!musicEnabled;updateMusic();break;
        case 4:sensitivity=(sensitivity-1+dir+3)%3+1;break;
        case 5:compact=!compact;if(!layout(hwnd)){compact=!compact;layout(hwnd);}break;
        case 6:back(hwnd);return;
        }
        saveSettings();InvalidateRect(hwnd,NULL,FALSE);
    }
}
static void rectColor(HDC dc,const RECT& r,COLORREF color){
    HBRUSH b=CreateSolidBrush(color);if(b){FillRect(dc,&r,b);DeleteObject(b);}
}
static void labelAt(HDC dc,const TCHAR* text,RECT r,COLORREF color,UINT flags){
    SetBkMode(dc,TRANSPARENT);SetTextColor(dc,color);DrawText(dc,text,-1,&r,flags|DT_SINGLELINE|DT_VCENTER);
}
static int previewYaw=8;
static void drawAvatarMenu(HDC dc,int w,int h){
    RECT sub={0,40,w,62};labelAt(dc,TEXT("Avatar editor"),sub,RGB(255,255,255),DT_CENTER);
    int split=w*11/20,rowH=hi(14,lo(34,(h-83)/9));
    shownRows=lo(8,hi(1,(h-83)/rowH));
    if(selection<mapScroll)mapScroll=selection;
    if(selection>=mapScroll+shownRows)mapScroll=selection-shownRows+1;
    shownRows=lo(shownRows,9-mapScroll);
    const TCHAR* parts[]={TEXT("Head"),TEXT("Torso"),TEXT("Left arm"),TEXT("Right arm"),TEXT("Left leg"),TEXT("Right leg")};
    for(int i=0;i<shownRows;++i){
        int item=i+mapScroll;RECT rr={6,63+i*rowH,split-5,63+(i+1)*rowH-2};menuRows[i]=rr;
        rectColor(dc,rr,item==selection?RGB(48,94,153):RGB(244,244,244));
        TCHAR txt[80];if(item==0)wsprintf(txt,TEXT("Preset: %s"),preset<0?TEXT("Custom"):presetNames[preset]);
        else if(item==8)lstrcpy(txt,TEXT("Back"));else if(item==7)wsprintf(txt,TEXT("Accessory: %s"),accessoryNames[accessory]);else wsprintf(txt,TEXT("%s: %s"),parts[item-1],colorNames[avatarColors[item-1]]);
        rr.left+=5;labelAt(dc,txt,rr,item==selection?RGB(255,255,255):RGB(25,35,50),DT_LEFT);
    }
    // Render actual 3D avatar using the existing renderer, only on menu repaint.
    int oldW=W,oldH=H,px=playerX,py=playerY,pz=playerZ,pa=playerYaw,wp=walkPhase;
    int cx=camX,cy0=camY,cz=camZ;bool walk=walking;
    int oldsy=sy,oldcy=cy,oldsp=spitch,oldcp=cpitch;
    if(!spanRecip[1])for(int i=1;i<=MAX_W;++i)spanRecip[i]=65536u/i;
    W=(w-split-12)&~1;H=h-85;W=lo(W,MAX_W);H=lo(H,MAX_H);
    if(W>=32&&H>=32){
        playerX=playerY=playerZ=0;playerYaw=0;walking=false;
        int distance=hi(44,(W*5/8)*75/hi(1,H*4/5));
        sy=-sin128[previewYaw&127];cy=-sin128[(previewYaw+32)&127];
        camX=-distance*sy/1024;camZ=-distance*cy/1024;camY=31;spitch=0;cpitch=1024;
        for(int i=0;i<W*H;++i)pixels[i]=rgb(24,68,115);
        memset(zbuffer,0,W*H*sizeof(uint16_t));np=0;addAvatar();
        for(int i=0;i<np;++i)drawPoly(polys[i]);
        struct Info{BITMAPINFOHEADER header;DWORD masks[3];} bi={};
        bi.header.biSize=sizeof(BITMAPINFOHEADER);bi.header.biWidth=W;bi.header.biHeight=-H;bi.header.biPlanes=1;bi.header.biBitCount=16;bi.header.biCompression=BI_BITFIELDS;
        bi.masks[0]=0xf800;bi.masks[1]=0x07e0;bi.masks[2]=0x001f;
        StretchDIBits(dc,split+4,65,W,H,0,0,W,H,pixels,(BITMAPINFO*)&bi,DIB_RGB_COLORS,SRCCOPY);
    }
    W=oldW;H=oldH;playerX=px;playerY=py;playerZ=pz;playerYaw=pa;walkPhase=wp;walking=walk;
    camX=cx;camY=cy0;camZ=cz;sy=oldsy;cy=oldcy;spitch=oldsp;cpitch=oldcp;
    RECT foot={0,h-21,w,h};labelAt(dc,TEXT("Up/down: part   Left/right: change   Q/E: rotate"),foot,RGB(220,235,250),DT_CENTER);
}
static void drawMenu(HDC dc,const RECT& r){
    int w=r.right,h=r.bottom;
    rectColor(dc,r,RGB(18,55,99));
    RECT header={0,0,w,40};rectColor(dc,header,RGB(13,39,73));
    HGDIOBJ old=titleFont?SelectObject(dc,titleFont):NULL;
    labelAt(dc,TEXT("BRAINBLOX"),header,RGB(255,255,255),DT_CENTER);
    if(old)SelectObject(dc,old);
    if(screen==AVATAR){drawAvatarMenu(dc,w,h);return;}
    if(screen==MAIN){
        const TCHAR* tabs[]={TEXT("Play"),TEXT("Avatar"),TEXT("Settings"),TEXT("Exit")};
        for(int i=0;i<4;++i){RECT t={8+i*(w-16)/4,48,8+(i+1)*(w-16)/4-3,82};menuRows[i]=t;rectColor(dc,t,i==selection?RGB(235,245,255):RGB(32,86,145));labelAt(dc,tabs[i],t,i==selection?RGB(15,49,91):RGB(255,255,255),DT_CENTER);}
        shownRows=4;RECT hero={12,94,w-12,h-32};rectColor(dc,hero,RGB(26,76,133));
        const TCHAR* desc[]={TEXT("Explore your worlds"),TEXT("Customize your character"),TEXT("Configure BrainBlox"),TEXT("Return to Sharp Brain")};
        RECT mid=hero;mid.bottom=mid.top+(hero.bottom-hero.top)/2;HGDIOBJ prev=titleFont?SelectObject(dc,titleFont):NULL;labelAt(dc,tabs[selection],mid,RGB(255,255,255),DT_CENTER);if(prev)SelectObject(dc,prev);mid.top=mid.bottom;mid.bottom=hero.bottom;labelAt(dc,desc[selection],mid,RGB(220,235,250),DT_CENTER);
        RECT foot={0,h-25,w,h};labelAt(dc,TEXT("Left/right: navigate   Enter: select"),foot,RGB(255,255,255),DT_CENTER);return;
    }
    if(screen==TITLE){
        RECT mid={0,h/2-35,w,h/2+5};labelAt(dc,TEXT("Sharp Brain Edition"),mid,RGB(255,255,255),DT_CENTER);
        RECT prompt={w/5,h/2+15,w*4/5,h/2+48};rectColor(dc,prompt,RGB(245,245,245));
        labelAt(dc,TEXT("Press ENTER to start"),prompt,RGB(20,40,65),DT_CENTER);
        RECT footer={0,h-28,w,h};labelAt(dc,TEXT("V11.2  |  Offline edition"),footer,RGB(220,235,250),DT_CENTER);
        shownRows=0;return;
    }
    TCHAR finishHeading[80];wsprintf(finishHeading,TEXT("Level complete! %d sec | %d respawns"),(int)(finishTime/1000),respawns);
    const TCHAR* heading=screen==COMPLETE?finishHeading:screen==MAIN?TEXT("Main menu"):screen==MAPS?TEXT("Select a map"):screen==PAUSE?TEXT("Paused"):TEXT("Settings");
    RECT sub={0,40,w,63};labelAt(dc,heading,sub,RGB(255,255,255),DT_CENTER);
    int count=countRows(),rowH=hi(18,lo(29,(h-86)/hi(1,lo(count,7))));
    shownRows=lo(7,hi(1,(h-86)/rowH));if(screen!=MAPS)shownRows=lo(shownRows,count);
    if(screen==MAPS){if(selection<mapScroll)mapScroll=selection;if(selection>=mapScroll+shownRows)mapScroll=selection-shownRows+1;}
    else if(selection>=mapScroll+shownRows)mapScroll=selection-shownRows+1;else if(selection<mapScroll)mapScroll=selection;
    shownRows=lo(shownRows,count-mapScroll);
    for(int i=0;i<shownRows;++i){
        int item=i+mapScroll;RECT rr={w/9,64+i*rowH,w-w/9,64+(i+1)*rowH-2};menuRows[i]=rr;
        rectColor(dc,rr,item==selection?RGB(48,94,153):RGB(244,244,244));
        TCHAR txt[MAX_PATH+40]={};
        if(screen==MAPS)lstrcpy(txt,mapNames[item]);
        else if(screen==COMPLETE){lstrcpy(txt,item==0?TEXT("Select another map"):TEXT("Main menu"));}
        else if(screen==MAIN){const TCHAR* x[]={TEXT("Play"),TEXT("Avatar"),TEXT("Settings"),TEXT("Exit")};lstrcpy(txt,x[item]);}
        else if(screen==PAUSE){const TCHAR* x[]={TEXT("Resume"),TEXT("Respawn"),TEXT("Settings"),TEXT("Return to main menu")};lstrcpy(txt,x[item]);}
        else switch(item){
            case 0:wsprintf(txt,TEXT("Render resolution: %d%% (%dx%d)"),scales[mode],W,H);break;
            case 1:wsprintf(txt,TEXT("Frame rate: %s"),uncapped?TEXT("Fast"):TEXT("30 FPS"));break;
            case 2:wsprintf(txt,TEXT("FPS counter: %s"),showFPS?TEXT("On"):TEXT("Off"));break;
            case 3:wsprintf(txt,TEXT("Menu music: %s"),musicEnabled?TEXT("On"):TEXT("Off"));break;
            case 4:wsprintf(txt,TEXT("Camera sensitivity: %d"),sensitivity);break;
            case 5:wsprintf(txt,TEXT("Viewport: %s"),compact?TEXT("Compact"):TEXT("Large"));break;
            case 6:lstrcpy(txt,TEXT("Back"));break;
        }
        rr.left+=8;labelAt(dc,txt,rr,item==selection?RGB(255,255,255):RGB(25,35,50),DT_LEFT);
    }
    RECT foot={4,h-21,w-4,h};
    labelAt(dc,screen==SETTINGS?audioStatus:TEXT("Arrows: select   Enter: confirm   Esc: back"),foot,RGB(220,235,250),DT_CENTER);
}
static LRESULT CALLBACK proc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
    switch(msg){
    case WM_CREATE:{
        HDC dc=GetDC(hwnd);memdc=CreateCompatibleDC(dc);ReleaseDC(hwnd,dc);
        if(!memdc)return -1;
        initPath();readSettings();readAvatar();initAudio();
        LOGFONT lf={};lf.lfHeight=-27;lf.lfWeight=FW_BOLD;lstrcpy(lf.lfFaceName,TEXT("Tahoma"));titleFont=CreateFontIndirect(&lf);
        if(!layout(hwnd)){MessageBox(hwnd,TEXT("RGB565 bitmap allocation failed"),TEXT("BrainBlox V11.2"),MB_OK);return -1;}
        loadDemo();setScreen(hwnd,TITLE);return 0;
    }
    case WM_SIZE:if(memdc)layout(hwnd);InvalidateRect(hwnd,NULL,FALSE);return 0;
    case WM_TIMER:if(screen==GAME){step(GetTickCount());if(completed){setScreen(hwnd,COMPLETE);return 0;}dirty=true;InvalidateRect(hwnd,&viewRect,FALSE);}return 0;
    case WM_ERASEBKGND:return 1;
    case WM_PAINT:{
        PAINTSTRUCT ps;HDC dc=BeginPaint(hwnd,&ps);RECT r,hit;GetClientRect(hwnd,&r);
        if(screen!=GAME){drawMenu(dc,r);EndPaint(hwnd,&ps);return 0;}
        if(ps.rcPaint.left<viewRect.left||ps.rcPaint.right>viewRect.right||ps.rcPaint.top<viewRect.top||ps.rcPaint.bottom>viewRect.bottom){
            // Paint only non-game areas, not the scene itself.
            RECT a={0,24,r.right,viewRect.top},b={0,viewRect.top,viewRect.left,viewRect.bottom};
            RECT c={viewRect.right,viewRect.top,r.right,viewRect.bottom},d={0,viewRect.bottom,r.right,r.bottom};
            FillRect(dc,&a,(HBRUSH)GetStockObject(BLACK_BRUSH));FillRect(dc,&b,(HBRUSH)GetStockObject(BLACK_BRUSH));
            FillRect(dc,&c,(HBRUSH)GetStockObject(BLACK_BRUSH));FillRect(dc,&d,(HBRUSH)GetStockObject(BLACK_BRUSH));
        }
        bool statsChanged=false;
        if(IntersectRect(&hit,&ps.rcPaint,&viewRect)&&dib){
            DWORD t0=GetTickCount(),t1=t0,t2=t0;bool rendered=dirty;
            if(dirty){render();t1=GetTickCount();upscale();t2=GetTickCount();dirty=false;}
            BitBlt(dc,viewRect.left,viewRect.top,OW,OH,memdc,0,0,SRCCOPY);
            DWORD t3=GetTickCount();
            if(rendered){++frames;rTotal+=t1-t0;uTotal+=t2-t1;bTotal+=t3-t2;DWORD elapsed=t3-interval;
                if(elapsed>=1000){fps=(int)(frames*1000/elapsed);rAvg=rTotal/frames;uAvg=uTotal/frames;bAvg=bTotal/frames;frames=0;rTotal=uTotal=bTotal=0;interval=t3;statsChanged=showFPS;}}
        }
        if(IntersectRect(&hit,&ps.rcPaint,&statusRect)){
            rectColor(dc,statusRect,RGB(214,218,222));
            labelAt(dc,TEXT("Menu"),modeRect,RGB(20,30,45),DT_CENTER);labelAt(dc,TEXT("Jump"),exitRect,RGB(20,30,45),DT_CENTER);
            RECT middle={110,0,hi(110,r.right-90),24};TCHAR line[100];
            if(showFPS)wsprintf(line,TEXT("%d FPS | R%d U%d B%d ms"),fps,rAvg,uAvg,bAvg);
            else lstrcpy(line,checkpoint>=0?TEXT("Checkpoint saved"):TEXT("BrainBlox"));
            labelAt(dc,line,middle,RGB(20,30,45),DT_CENTER);
        }
        EndPaint(hwnd,&ps);if(statsChanged)InvalidateRect(hwnd,&statusRect,FALSE);return 0;
    }
    case WM_KEYDOWN:{
        if(wp==VK_RETURN||wp==VK_SPACE){if(menuEnterHeld)return 0;menuEnterHeld=true;}
        if(screen!=GAME){
            if(screen==AVATAR&&(wp=='Q'||wp=='E')){previewYaw=(previewYaw+(wp=='Q'?120:8))&127;InvalidateRect(hwnd,NULL,FALSE);return 0;}
            if(screen==MAIN&&(wp==VK_LEFT||wp==VK_RIGHT)){moveSelection(hwnd,wp==VK_LEFT?-1:1);return 0;}
            if(wp==VK_ESCAPE||wp==VK_BACK){back(hwnd);return 0;}
            if(screen==TITLE){if(wp==VK_RETURN||wp==VK_SPACE)activate(hwnd);return 0;}
            if(wp==VK_UP||wp=='I'||wp=='W')moveSelection(hwnd,-1);
            else if(wp==VK_DOWN||wp=='K'||wp=='S')moveSelection(hwnd,1);
            else if(wp==VK_RETURN||wp==VK_SPACE)activate(hwnd);
            else if((screen==SETTINGS||screen==AVATAR)&&(wp==VK_LEFT||wp==VK_RIGHT||wp=='J'||wp=='L'))activate(hwnd,(wp==VK_LEFT||wp=='J')?-1:1);
            return 0;
        }
        if(wp==VK_ESCAPE){setScreen(hwnd,PAUSE);return 0;}
        lastKey=(int)wp;bool first=wp<256&&!keys[wp];if(wp<256)keys[wp]=true;
        if(first&&wp=='M'){setMode((mode+1)%4);saveSettings();resetStats();InvalidateRect(hwnd,NULL,FALSE);}
        if(first&&wp=='F'){uncapped=!uncapped;KillTimer(hwnd,1);SetTimer(hwnd,1,uncapped?10:33,NULL);saveSettings();resetStats();}
        if(first&&(wp==VK_SPACE||wp==VK_RETURN))jumpPending=true;
        if(first&&wp=='C')firstPerson=!firstPerson;
        if(first&&wp=='R'){++respawns;resetPosition();}
        if(first&&wp=='T'){findMaps();setScreen(hwnd,MAPS);}
        if(first&&wp=='H'){showFPS=!showFPS;saveSettings();InvalidateRect(hwnd,&statusRect,FALSE);}
        return 0;
    }
    case WM_KEYUP:if(wp==VK_RETURN||wp==VK_SPACE)menuEnterHeld=false;if(wp<256)keys[wp]=false;return 0;
    case WM_KILLFOCUS:menuEnterHeld=false;memset(keys,0,sizeof(keys));moveRemX=moveRemZ=0;jumpPending=false;return 0;
    case WM_LBUTTONDOWN:{
        SetFocus(hwnd);POINT p={(short)LOWORD(lp),(short)HIWORD(lp)};
        if(screen==TITLE){activate(hwnd);return 0;}
        if(screen!=GAME){for(int i=0;i<shownRows;++i)if(PtInRect(&menuRows[i],p)){selection=i+mapScroll;activate(hwnd);break;}return 0;}
        if(PtInRect(&modeRect,p))setScreen(hwnd,PAUSE);
        else if(PtInRect(&exitRect,p)||PtInRect(&viewRect,p))jumpPending=true;
        return 0;
    }
    case WM_CLOSE:DestroyWindow(hwnd);return 0;
    case WM_DESTROY:
        KillTimer(hwnd,1);stopMusic();if(soundLib)FreeLibrary(soundLib);if(titleFont)DeleteObject(titleFont);
        if(oldbitmap)SelectObject(memdc,oldbitmap);if(bitmap)DeleteObject(bitmap);if(memdc)DeleteDC(memdc);PostQuitMessage(0);return 0;
    }
    return DefWindowProc(hwnd,msg,wp,lp);
}
int WINAPI WinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int){
    WNDCLASS wc={};wc.hInstance=instance;wc.lpszClassName=TEXT("BrainBloxCEProbe");wc.lpfnWndProc=proc;wc.hCursor=LoadCursor(NULL,IDC_ARROW);
    if(!RegisterClass(&wc))return 1;
    HWND hwnd=CreateWindowEx(0,wc.lpszClassName,TEXT("BrainBlox V11.2"),WS_POPUP,0,0,GetSystemMetrics(SM_CXSCREEN),GetSystemMetrics(SM_CYSCREEN),NULL,NULL,instance,NULL);
    if(!hwnd)return 2;ShowWindow(hwnd,SW_SHOW);SetForegroundWindow(hwnd);SetFocus(hwnd);UpdateWindow(hwnd);
    MSG m={};while(GetMessage(&m,NULL,0,0)>0){TranslateMessage(&m);DispatchMessage(&m);}return (int)m.wParam;
}

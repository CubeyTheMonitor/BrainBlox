// Independent Sharp Brain CE software-rendering experiment.
// This is a hardware test, not the OpenBLOX engine.
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <stdint.h>
#include <string.h>

static const int W=256,H=192;
static HDC memdc;
alignas(4) static uint16_t ramPixels[W*H];
static uint16_t* dibPixels;
static DWORD renderTotal,copyTotal,blitTotal;
static int renderAvg,copyAvg,blitAvg;
static DWORD animationStart;
static int animationAngle;
static RECT cubeRect,statusRect;
static bool dirty=true;
static HBITMAP bitmap;
static HGDIOBJ oldbitmap;
static uint16_t* pixels=ramPixels;
static int angle=0, tilt=3, lastKey=0, fps=0, frames=0;
static bool animate=false;
static DWORD interval;
static RECT exitRect;
static const int sintab[32]={0,200,392,569,724,851,946,1004,1024,1004,946,851,724,569,392,200,0,-200,-392,-569,-724,-851,-946,-1004,-1024,-1004,-946,-851,-724,-569,-392,-200};
struct P {int x,y,z;};
struct Face {int a,b,c,d,color;};
static const P cube[8]={{-48,-48,-48},{48,-48,-48},{48,48,-48},{-48,48,-48},{-48,-48,48},{48,-48,48},{48,48,48},{-48,48,48}};
static const Face faces[6]={{0,1,2,3,0x7c00},{4,7,6,5,0x03e0},{0,4,5,1,0x001f},{3,2,6,7,0x7fe0},{0,3,7,4,0x7c1f},{1,5,6,2,0x03ff}};
static int lo(int a,int b){return a<b?a:b;}
static int hi(int a,int b){return a>b?a:b;}
static int edge(const P& a,const P& b,int x,int y){return (b.x-a.x)*(y-a.y)-(b.y-a.y)*(x-a.x);}
static void triangle(P a,P b,P c,uint16_t color){
    int area=edge(a,b,c.x,c.y);
    if(!area)return;
    if(area<0){P t=b;b=c;c=t;}
    int x0=hi(0,lo(a.x,lo(b.x,c.x))),x1=lo(W-1,hi(a.x,hi(b.x,c.x)));
    int y0=hi(0,lo(a.y,lo(b.y,c.y))),y1=lo(H-1,hi(a.y,hi(b.y,c.y)));
    for(int y=y0;y<=y1;++y){
        int e0=edge(a,b,x0,y),e1=edge(b,c,x0,y),e2=edge(c,a,x0,y);
        uint16_t* dst=pixels+y*W+x0;
        for(int x=x0;x<=x1;++x,++dst){
            if(e0>=0&&e1>=0&&e2>=0)*dst=color;
            e0-=b.y-a.y;e1-=c.y-b.y;e2-=a.y-c.y;
        }
    }
}
static void render(){
    for(int i=0;i<W*H;++i)pixels[i]=0x1084;
    P p[8];int sy=sintab[angle&31],cy=sintab[(angle+8)&31],sx=sintab[tilt&31],cx=sintab[(tilt+8)&31];
    for(int i=0;i<8;++i){
        int x=(cube[i].x*cy+cube[i].z*sy)/1024;
        int z=(cube[i].z*cy-cube[i].x*sy)/1024;
        int y=(cube[i].y*cx-z*sx)/1024;
        z=(cube[i].y*sx+z*cx)/1024+200;
        p[i]={W/2+x*160/z,H/2-y*160/z,z};
    }
    int order[6]={0,1,2,3,4,5},depth[6];
    for(int i=0;i<6;++i){const Face& f=faces[i];depth[i]=p[f.a].z+p[f.b].z+p[f.c].z+p[f.d].z;}
    for(int i=0;i<6;++i)for(int j=i+1;j<6;++j)if(depth[order[j]]>depth[order[i]]){int t=order[i];order[i]=order[j];order[j]=t;}
    for(int i=0;i<6;++i){const Face& f=faces[order[i]];triangle(p[f.a],p[f.b],p[f.c],(uint16_t)f.color);triangle(p[f.a],p[f.c],p[f.d],(uint16_t)f.color);}
}
// Present the 256x192 DIB directly, without StretchBlt or full-screen copies.
static void layout(HWND hwnd){
    RECT r;GetClientRect(hwnd,&r);int w=r.right,h=r.bottom;
    int x=hi(0,(w-W)/2),y=hi(0,(h-48-H)/2);
    cubeRect={x,y,x+W,y+H};
    statusRect={0,hi(0,h-48),w,h};
    exitRect={w*3/4,hi(0,h-24),w,h};
}
static void setAnimation(HWND hwnd,bool on){
    animate=on;frames=0;fps=0;renderTotal=copyTotal=blitTotal=0;
    interval=animationStart=GetTickCount();animationAngle=angle;
    if(on)SetTimer(hwnd,1,30,NULL);else KillTimer(hwnd,1);
    InvalidateRect(hwnd,&statusRect,FALSE);
}
static void fill(HDC dc,int x,int y,int w,int h){
    if(w<=0||h<=0)return;
    RECT r={x,y,x+w,y+h};FillRect(dc,&r,(HBRUSH)GetStockObject(BLACK_BRUSH));
}
static LRESULT CALLBACK proc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
    switch(msg){
    case WM_CREATE:{
        HDC dc=GetDC(hwnd);memdc=CreateCompatibleDC(dc);ReleaseDC(hwnd,dc);
        BITMAPINFO bi={};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=W;bi.bmiHeader.biHeight=-H;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=16;bi.bmiHeader.biCompression=BI_RGB;
        void* ptr=NULL;bitmap=CreateDIBSection(memdc,&bi,DIB_RGB_COLORS,&ptr,NULL,0);
        if(!bitmap||!ptr){MessageBox(hwnd,TEXT("16-bit DIB allocation failed"),TEXT("BrainBlox CE"),MB_OK);return -1;}
        dibPixels=(uint16_t*)ptr;oldbitmap=SelectObject(memdc,bitmap);
        interval=GetTickCount();layout(hwnd);return 0;
    }
    case WM_SIZE:layout(hwnd);InvalidateRect(hwnd,NULL,FALSE);return 0;
    case WM_TIMER:if(animate){
        angle=(animationAngle+(GetTickCount()-animationStart)/100)&31;
        dirty=true;InvalidateRect(hwnd,&cubeRect,FALSE);
    }return 0;
    case WM_ERASEBKGND:return 1;
    case WM_PAINT:{
        PAINTSTRUCT ps;HDC dc=BeginPaint(hwnd,&ps);RECT r,hit;GetClientRect(hwnd,&r);
        int w=r.right,h=r.bottom;
        // Clear only the area outside the image. Never blank the cube before presenting it.
        if(IntersectRect(&hit,&ps.rcPaint,&cubeRect)&&dibPixels){
            DWORD t0=GetTickCount(),t1=t0,t2=t0;
            bool rendered=dirty;
            if(dirty){
                render();t1=GetTickCount();
                memcpy(dibPixels,ramPixels,sizeof(ramPixels));t2=GetTickCount();
                dirty=false;
            }
            BitBlt(dc,cubeRect.left,cubeRect.top,W,H,memdc,0,0,SRCCOPY);
            DWORD t3=GetTickCount();
            if(animate&&rendered){
                ++frames;renderTotal+=t1-t0;copyTotal+=t2-t1;blitTotal+=t3-t2;
                DWORD elapsed=t3-interval;
                if(elapsed>=1000){
                    fps=(int)(frames*1000/elapsed);
                    renderAvg=(int)(renderTotal/frames);copyAvg=(int)(copyTotal/frames);blitAvg=(int)(blitTotal/frames);
                    frames=0;renderTotal=copyTotal=blitTotal=0;interval=t3;
                    InvalidateRect(hwnd,&statusRect,FALSE);
                }
            }
        }
        if(ps.rcPaint.left<cubeRect.left||ps.rcPaint.right>cubeRect.right||ps.rcPaint.top<cubeRect.top||ps.rcPaint.bottom>cubeRect.bottom){
            fill(dc,0,0,w,cubeRect.top);
            fill(dc,0,cubeRect.top,cubeRect.left,H);
            fill(dc,cubeRect.right,cubeRect.top,w-cubeRect.right,H);
            fill(dc,0,cubeRect.bottom,w,hi(0,statusRect.top-cubeRect.bottom));
        }
        if(IntersectRect(&hit,&ps.rcPaint,&statusRect)){
            FillRect(dc,&statusRect,(HBRUSH)GetStockObject(BLACK_BRUSH));
            SetTextColor(dc,RGB(255,255,255));SetBkMode(dc,TRANSPARENT);
            TCHAR line[128];
            if(animate)wsprintf(line,TEXT("V3 %d FPS | Render %d Copy %d Blit %d ms"),fps,renderAvg,copyAvg,blitAvg);
            else wsprintf(line,TEXT("V3 Paused | Render %d Copy %d Blit %d ms"),renderAvg,copyAvg,blitAvg);
            RECT status={0,h-48,w,h-24};DrawText(dc,line,-1,&status,DT_CENTER|DT_SINGLELINE|DT_VCENTER);
            RECT help={0,h-24,w*3/4,h};DrawText(dc,TEXT("Arrows: rotate / Space: play"),-1,&help,DT_CENTER|DT_SINGLELINE|DT_VCENTER);
            DrawText(dc,TEXT("Exit"),-1,&exitRect,DT_CENTER|DT_SINGLELINE|DT_VCENTER);
        }
        EndPaint(hwnd,&ps);return 0;
    }
    case WM_KEYDOWN:
        lastKey=(int)wp;
        if(wp==VK_ESCAPE){DestroyWindow(hwnd);return 0;}
        if(wp==VK_LEFT){setAnimation(hwnd,false);angle=(angle+31)&31;}
        if(wp==VK_RIGHT){setAnimation(hwnd,false);angle=(angle+1)&31;}
        if(wp==VK_UP)tilt=(tilt+1)&31;
        if(wp==VK_DOWN)tilt=(tilt+31)&31;
        if(wp==VK_SPACE)setAnimation(hwnd,!animate);
        InvalidateRect(hwnd,NULL,FALSE);return 0;
    case WM_LBUTTONDOWN:{
        int x=(short)LOWORD(lp),y=(short)HIWORD(lp);
        if(x>=exitRect.left&&x<exitRect.right&&y>=exitRect.top&&y<exitRect.bottom)DestroyWindow(hwnd);
        else setAnimation(hwnd,!animate);return 0;
    }
    case WM_CLOSE:DestroyWindow(hwnd);return 0;
    case WM_DESTROY:
        KillTimer(hwnd,1);if(oldbitmap)SelectObject(memdc,oldbitmap);if(bitmap)DeleteObject(bitmap);if(memdc)DeleteDC(memdc);PostQuitMessage(0);return 0;
    }
    return DefWindowProc(hwnd,msg,wp,lp);
}
int WINAPI WinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int){
    WNDCLASS wc={};wc.hInstance=instance;wc.lpszClassName=TEXT("BrainBloxCEProbe");wc.lpfnWndProc=proc;wc.hCursor=LoadCursor(NULL,IDC_ARROW);
    if(!RegisterClass(&wc))return 1;
    HWND hwnd=CreateWindowEx(0,wc.lpszClassName,TEXT("BrainBlox CE test"),WS_OVERLAPPED|WS_MAXIMIZE,0,0,GetSystemMetrics(SM_CXSCREEN),GetSystemMetrics(SM_CYSCREEN),NULL,NULL,instance,NULL);
    if(!hwnd)return 2;
    ShowWindow(hwnd,SW_SHOW);UpdateWindow(hwnd);
    MSG m={};while(GetMessage(&m,NULL,0,0)>0){TranslateMessage(&m);DispatchMessage(&m);}
    return (int)m.wParam;
}

// Independent Sharp Brain CE software-rendering experiment.
// This is a hardware test, not the OpenBLOX engine.
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <stdint.h>
#include <string.h>

static const int W=256,H=192;
static HDC memdc;
static HBITMAP bitmap;
static HGDIOBJ oldbitmap;
static uint16_t* pixels;
static int angle=0, tilt=3, lastKey=0, fps=0, frames=0;
static bool animate=true;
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
static LRESULT CALLBACK proc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
    switch(msg){
    case WM_CREATE:{
        HDC dc=GetDC(hwnd);memdc=CreateCompatibleDC(dc);ReleaseDC(hwnd,dc);
        BITMAPINFO bi={};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=W;bi.bmiHeader.biHeight=-H;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=16;bi.bmiHeader.biCompression=BI_RGB;
        void* ptr=NULL;bitmap=CreateDIBSection(memdc,&bi,DIB_RGB_COLORS,&ptr,NULL,0);
        if(!bitmap||!ptr){MessageBox(hwnd,TEXT("16-bit DIB allocation failed"),TEXT("BrainBlox CE"),MB_OK);return -1;}
        pixels=(uint16_t*)ptr;oldbitmap=SelectObject(memdc,bitmap);
        interval=GetTickCount();SetTimer(hwnd,1,20,NULL);return 0;
    }
    case WM_TIMER:if(animate)angle=(angle+1)&31;InvalidateRect(hwnd,NULL,FALSE);return 0;
    case WM_ERASEBKGND:return 1;
    case WM_PAINT:{
        PAINTSTRUCT ps;HDC dc=BeginPaint(hwnd,&ps);RECT r;GetClientRect(hwnd,&r);
        int w=r.right,h=r.bottom;FillRect(dc,&r,(HBRUSH)GetStockObject(BLACK_BRUSH));
        if(pixels&&w>0&&h>48){
            render();
            int dw=w,dh=dw*H/W;if(dh>h-48){dh=h-48;dw=dh*W/H;}
            if(!StretchBlt(dc,(w-dw)/2,0,dw,dh,memdc,0,0,W,H,SRCCOPY))
                BitBlt(dc,0,0,lo(w,W),lo(h-48,H),memdc,0,0,SRCCOPY);
            ++frames;DWORD elapsed=GetTickCount()-interval;
            if(elapsed>=1000){fps=(int)(frames*1000/elapsed);frames=0;interval=GetTickCount();}
        }
        SetTextColor(dc,RGB(255,255,255));SetBkMode(dc,TRANSPARENT);
        TCHAR line[100];wsprintf(line,TEXT("CE 256x192 | %d FPS | Key %d"),fps,lastKey);
        RECT status={0,h-48,w,h-24};DrawText(dc,line,-1,&status,DT_CENTER|DT_SINGLELINE|DT_VCENTER);
        exitRect.left=w*3/4;exitRect.top=h-24;exitRect.right=w;exitRect.bottom=h;
        RECT help={0,h-24,w*3/4,h};DrawText(dc,TEXT("Arrows: rotate / Space: pause"),-1,&help,DT_CENTER|DT_SINGLELINE|DT_VCENTER);
        DrawText(dc,TEXT("Exit"),-1,&exitRect,DT_CENTER|DT_SINGLELINE|DT_VCENTER);
        EndPaint(hwnd,&ps);return 0;
    }
    case WM_KEYDOWN:
        lastKey=(int)wp;
        if(wp==VK_ESCAPE){DestroyWindow(hwnd);return 0;}
        if(wp==VK_LEFT){animate=false;angle=(angle+31)&31;}
        if(wp==VK_RIGHT){animate=false;angle=(angle+1)&31;}
        if(wp==VK_UP)tilt=(tilt+1)&31;
        if(wp==VK_DOWN)tilt=(tilt+31)&31;
        if(wp==VK_SPACE)animate=!animate;
        InvalidateRect(hwnd,NULL,FALSE);return 0;
    case WM_LBUTTONDOWN:{
        int x=(short)LOWORD(lp),y=(short)HIWORD(lp);
        if(x>=exitRect.left&&x<exitRect.right&&y>=exitRect.top&&y<exitRect.bottom)DestroyWindow(hwnd);
        else animate=!animate;return 0;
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

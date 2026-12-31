#include "win_tray.h"
#include <windowsx.h>
#include <dwmapi.h>
#include <shellscalingapi.h>
#include <shlwapi.h>
#include <filesystem>

namespace cat::tray {
using namespace Gdiplus;
namespace {
constexpr const wchar_t* styles[]={L"系统箭头",L"仅显示宠物",L"定位圆点"};

std::wstring wide(const char* s) { return std::filesystem::u8path(s).wstring(); }
void pill(Graphics& g,Color color,float x,float y,float w,float h,float radius) {
    const float d=radius*2;
    GraphicsPath path;
    path.AddArc(x,y,d,d,180,90);
    path.AddArc(x+w-d,y,d,d,270,90);
    path.AddArc(x+w-d,y+h-d,d,d,0,90);
    path.AddArc(x,y+h-d,d,d,90,90);
    path.CloseFigure();
    SolidBrush brush(color);
    g.FillPath(&brush,&path);
}
void rounded(Pen& pen) {
    pen.SetStartCap(LineCapRound);
    pen.SetEndCap(LineCapRound);
    pen.SetLineJoin(LineJoinRound);
}
void drawIcon(Graphics& g,Icon symbol,Color ink) {
    Pen p(ink,1.6f);
    rounded(p);
    switch(symbol) {
    case Icon::Pet: {
        Gdiplus::Point v[]={{-8,0},{-7,-7},{-3,-4},{3,-4},{7,-7},{8,0}};
        g.DrawLines(&p,v,6);
        g.DrawBezier(&p,8,0,9,10,-9,10,-8,0);
        g.DrawLine(&p,-3,0,-3,1);
        g.DrawLine(&p,3,0,3,1);
        break;
    }
    case Icon::Size:
        for(int i=0;i<4;++i) {
            g.DrawLine(&p,-7,-3,-7,-7);
            g.DrawLine(&p,-7,-7,-3,-7);
            g.RotateTransform(90);
        }
        g.DrawLine(&p,-2,0,2,0);
        g.DrawLine(&p,0,-2,0,2);
        break;
    case Icon::Pointer: {
        Gdiplus::Point v[]={{-6,-8},{7,-2},{2,0},{6,6},{3,8},{-1,2},{-4,6}};
        g.DrawPolygon(&p,v,7);
        break;
    }
    case Icon::Speaker: {
        Gdiplus::Point v[]={{-8,-3},{-5,-3},{0,-7},{0,7},{-5,3},{-8,3}};
        g.DrawPolygon(&p,v,6);
        g.DrawArc(&p,-3,-4,8,8,-40,80);
        g.DrawArc(&p,-7,-8,16,16,-40,80);
        break;
    }
    case Icon::Ball:
        g.DrawEllipse(&p,-8,-7,13,13);
        g.DrawArc(&p,-15,-8,15,15,-50,100);
        g.DrawArc(&p,-11,-8,15,15,-50,100);
        g.DrawBezier(&p,-1,6,3,8,6,2,8,6);
        break;
    case Icon::Reset: {
        Gdiplus::Point v[]={{-8,-5},{-7,0},{-2,-1}};
        g.DrawArc(&p,-7,-7,14,14,180,295);
        g.DrawLines(&p,v,3);
        break;
    }
    case Icon::Play: {
        Gdiplus::Point v[]={{-2,-3},{3,0},{-2,3}};
        g.DrawEllipse(&p,-8,-8,16,16);
        g.DrawPolygon(&p,v,3);
        break;
    }
    case Icon::Grid:
        for(int i=0;i<4;++i) g.DrawRectangle(&p,-7+i%2*9,-7+i/2*9,5,5);
        break;
    case Icon::Pause:
        g.DrawRectangle(&p,-6,-6,3,12);
        g.DrawRectangle(&p,3,-6,3,12);
        break;
    case Icon::Quit:
        g.DrawArc(&p,-7,-7,14,14,-55,290);
        g.DrawLine(&p,0,-8,0,0);
        break;
    default: break;
    }
}
enum FontIndex { Body, Title, StatusText, Hint, ChildBody };
HFONT makeFont(float pixels,bool title=false) {
    return CreateFontW(-int(std::ceil(pixels)),0,0,0,title?FW_BOLD:FW_NORMAL,
        FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,DEFAULT_QUALITY,
        DEFAULT_PITCH|FF_DONTCARE,title?L"Segoe UI":L"Microsoft YaHei UI");
}
} // namespace

Menu::Menu(const Settings& s,bool paused,bool hotkey,bool dark,float scale,int workHeight)
    : dark(dark),paused(paused),scale(std::max(scale,1.f)),workHeight(workHeight) {
    root.rows={
        {L"Cat Cursor",0,Icon::Brand,L"",false,s.coat},
        {L"",0,Icon::Rule},
        {L"切换角色",Coat,Icon::Pet,s.pack?L"工坊作品":wide(names[s.coat])},
        {L"宠物大小",Scale,Icon::Size,std::to_wstring(s.scale)+L"%"},
        {L"指针样式",Cursor,Icon::Pointer,styles[s.cursor]},
        {L"",0,Icon::Rule},
        {L"音效",Sound,Icon::Speaker,L"",s.sound},
        {L"毛线球",Yarn,Icon::Ball,L"",s.yarn},
        {L"找回毛线球",Recall,Icon::Reset},
        {L"",0,Icon::Rule},
        {L"演示动作",Action,Icon::Play},
        {L"试玩与图鉴",View,Icon::Grid},
        {L"",0,Icon::Rule},
        {paused?L"恢复跟随":L"暂停跟随",Toggle,paused?Icon::Play:Icon::Pause,hotkey?L"Ctrl + Alt + F8":L""},
        {L"退出并恢复箭头",Exit,Icon::Quit}
    };
    layout(root);
    constexpr float sizesPx[]={14,17,12,12.5f};
    for(int i=0;i<int(std::size(sizesPx));++i)
        fonts[i]=makeFont(sizesPx[i]*root.zoom,i==Title);
}
Menu::~Menu() { for(auto font:fonts) if(font) DeleteObject(font); }

void Menu::populate(int id,const Settings& s) {
    child.rows.clear();
    child.selected=-1;
    switch(id) {
    case Coat:
        for(int i=0;i<int(std::size(names));++i)
            child.rows.push_back({wide(names[i]),Coat+i,Icon::None,L"",!s.pack && s.coat==i,i});
        break;
    case Scale:
        for(int i=0;i<int(std::size(sizes));++i)
            child.rows.push_back({std::to_wstring(sizes[i])+L"%",Scale+i,Icon::None,L"",s.scale==sizes[i]});
        break;
    case Cursor:
        for(int i:{1,2,0}) child.rows.push_back({styles[i],Cursor+i,Icon::None,L"",s.cursor==i});
        break;
    case Action:
        for(int i=0;i<int(std::size(labels));++i) child.rows.push_back({wide(labels[i]),Action+i});
        break;
    case View:
        child.rows={{L"离线试玩",View},{L"动作图鉴",View+1},{L"方形视图与骨骼",View+2},
                    {L"创意工坊",View+3},{L"支持原版 · 打开官网",Support}};
        break;
    }
    const float previous=child.zoom;
    layout(child);
    if(!fonts[ChildBody] || previous!=child.zoom) {
        if(fonts[ChildBody]) DeleteObject(fonts[ChildBody]);
        fonts[ChildBody]=makeFont(14*child.zoom);
    }
}

void Menu::layout(Panel& panel) {
    const bool main=&panel==&root;
    // A short submenu can still use the full monitor DPI when the root is height-limited.
    const float units=main?502.f:14.f+36.f*panel.rows.size();
    panel.zoom=std::min(scale,std::max(1,workHeight-22)/units);
    auto px=[&](int n){ return panel.px(float(n)); };
    const int pad=px(7);
    panel.width=px(main?278:204);
    // ContextMenuStrip's flow layout starts two device pixels below its client origin.
    int y=pad+2;
    panel.bounds.clear();
    for(const auto& row:panel.rows) {
        const int height=px(row.icon==Icon::Brand?56:row.icon==Icon::Rule?13:main?38:36);
        panel.bounds.push_back({pad,y,panel.width-pad,y+height});
        y+=height;
    }
    panel.height=y+pad-2;
}

Gdiplus::Bitmap* Menu::badge(int index) {
    auto& image=badges[index];
    if(!image) {
        auto resource=FindResourceW(nullptr,wide(coats[index]).c_str(),RT_RCDATA);
        if(!resource) return nullptr;
        auto data=static_cast<const BYTE*>(LockResource(LoadResource(nullptr,resource)));
        IStream* stream=data?SHCreateMemStream(data,SizeofResource(nullptr,resource)):nullptr;
        if(!stream) return nullptr;
        {
            Gdiplus::Bitmap png(stream);
            if(png.GetLastStatus()==Ok) {
                image=std::make_unique<Gdiplus::Bitmap>(png.GetWidth(),png.GetHeight());
                Graphics copy(image.get());
                copy.DrawImage(&png,0,0,int(png.GetWidth()),int(png.GetHeight()));
            }
        }
        stream->Release();
    }
    return image.get();
}

void Menu::paintRow(HDC dc,const Panel& panel,int index) {
    const auto& rect=panel.bounds[index];
    const auto& row=panel.rows[index];
    const bool selected=panel.selected==index;
    auto px=[&](int n){ return panel.px(float(n)); };
    const int w=rect.right-rect.left, h=rect.bottom-rect.top, mid=h/2;
    const float z=panel.zoom;
    const bool quit=row.id==Exit;
    const auto ink=quit?color(0xbb4638,0xff9c90):color(0x262622,0xf7f6f2);
    const auto muted=color(0x73736f,0xbcbcb7);
    const auto line=color(0xe6e6e2,0x494946);
    const auto status=paused?muted:color(0x287a50,0x9de1b6);
    {
        Graphics g(dc);
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
        g.TranslateTransform(float(rect.left),float(rect.top));
        if(row.icon==Icon::Rule) {
            Pen pen(line);
            g.DrawLine(&pen,px(11),mid,w-px(11),mid);
            return;
        }
        if(row.icon==Icon::Brand) {
            pill(g,Color(0xffffe7a4),10*z,mid-20*z,40*z,40*z,20*z);
            if(auto* image=badge(row.portrait)) g.DrawImage(image,11*z,mid-19*z,38*z,38*z);
            pill(g,paused?line:color(0xe7f5ec,0x263e34),w-73*z,mid-12*z,64*z,24*z,12*z);
            SolidBrush dot(status);
            g.FillEllipse(&dot,w-64*z,mid-3*z,6*z,6*z);
        } else {
            if(selected) pill(g,quit?color(0xfcece9,0x482f2d):color(0xfff1ce,0x46433a),0,0,w-1,h-1,8*z);
            g.TranslateTransform(0,float(mid));
            g.ScaleTransform(z,z);
            if(row.portrait>=0) {
                if(auto* image=badge(row.portrait)) g.DrawImage(image,9,-13,26,26);
            } else if(row.icon!=Icon::None) {
                auto state=g.Save();
                g.TranslateTransform(21,0);
                drawIcon(g,row.icon,ink);
                g.Restore(state);
            }
            const float edge=w/z;
            if(row.toggle()) {
                pill(g,row.checked?Color(0xfff3bd45):color(0xcccdc9,0x61615f),edge-46,-9,34,18,9);
                SolidBrush knob(Color::White);
                g.FillEllipse(&knob,edge-(row.checked?28:44),-7.f,14.f,14.f);
            } else if(row.group()) {
                Pen pen(muted,1.6f);
                rounded(pen);
                PointF points[]={{edge-19,-4},{edge-15,0},{edge-19,4}};
                g.DrawLines(&pen,points,3);
            } else if(row.checked) {
                Pen pen(color(0x996006,0xffc858),2);
                rounded(pen);
                PointF points[]={{edge-26,0},{edge-22,4},{edge-15,-4}};
                g.DrawLines(&pen,points,3);
            }
        }
    }

    // All edges are measured inside the padded row, including right-aligned labels.
    auto label=[&](const std::wstring& value,int left,int right,FontIndex font,Color c,bool alignRight=false) {
        RECT box{left,rect.top,right,rect.bottom};
        if(left>=right) return;
        auto old=SelectObject(dc,fonts[font]);
        SetTextColor(dc,c.ToCOLORREF());
        DrawTextW(dc,value.c_str(),-1,&box,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|DT_END_ELLIPSIS|
                  (alignRight?DT_RIGHT:DT_LEFT));
        SelectObject(dc,old);
    };
    if(row.icon==Icon::Brand) {
        label(row.text,rect.left+px(61),rect.right-px(75),Title,ink);
        label(paused?L"已暂停":L"运行中",rect.right-px(57),rect.right-px(17),StatusText,status,true);
        return;
    }
    const int left=rect.left+px(row.icon==Icon::None && row.portrait<0?15:41);
    const int hintStart=rect.left+px(105);
    const int end=row.hint.empty()?rect.right-px(row.toggle()?50:31):hintStart-px(4);
    label(row.text,left,end,&panel==&root?Body:ChildBody,ink);
    if(!row.hint.empty())
        label(row.hint,hintStart,rect.right-px(row.group()?32:13),Hint,muted,true);
}

bool Menu::paint(HDC dc,const Panel& panel) {
    if(!runtime.token || !dc) return false;
    RECT bounds{0,0,panel.width,panel.height};
    auto background=CreateSolidBrush(color(0xfdfdfb,0x282826).ToCOLORREF());
    FillRect(dc,&bounds,background);
    DeleteObject(background);
    SetBkMode(dc,TRANSPARENT);
    for(int i=0;i<int(panel.rows.size());++i)
        paintRow(dc,panel,i);
    return true;
}

namespace {
bool darkTheme() {
    DWORD light=1,bytes=sizeof(light);
    return RegGetValueW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                       L"AppsUseLightTheme",RRF_RT_REG_DWORD,nullptr,&light,&bytes)==ERROR_SUCCESS && !light;
}
constexpr wchar_t popupClass[]=L"CatCursorXi.TrayPopup";
}

Popup::Popup(const Settings& s,bool paused,bool hotkey,float scale,RECT work)
    : settings(s),work(work),dark(darkTheme()),menu(s,paused,hotkey,dark,scale,work.bottom-work.top) {}

Popup::~Popup() {
    if(child) DestroyWindow(child);
    if(root) DestroyWindow(root);
}

HWND Popup::create(HWND owner,const Panel& panel,POINT pos,bool submenu) {
    pos.x=std::max(work.left,std::min(pos.x,work.right-panel.width));
    pos.y=std::max(work.top,std::min(pos.y,work.bottom-panel.height));
    DWORD style=WS_EX_TOPMOST|WS_EX_TOOLWINDOW;
    if(submenu) style|=WS_EX_NOACTIVATE;
    HWND hwnd=CreateWindowExW(style,popupClass,L"Cat Cursor",WS_POPUP,pos.x,pos.y,panel.width,panel.height,
                              owner,nullptr,GetModuleHandleW(nullptr),this);
    if(hwnd) {
        int round=2,theme=dark;
        DwmSetWindowAttribute(hwnd,33,&round,sizeof(round));
        DwmSetWindowAttribute(hwnd,20,&theme,sizeof(theme));
    }
    return hwnd;
}

bool Popup::show(HWND host,POINT pos) {
    WNDCLASSW wc{};
    wc.lpfnWndProc=procedure;
    wc.style=CS_DROPSHADOW;
    wc.hInstance=GetModuleHandleW(nullptr);
    wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    wc.lpszClassName=popupClass;
    if(!RegisterClassW(&wc) && GetLastError()!=ERROR_CLASS_ALREADY_EXISTS) return false;
    root=create(host,menu.root,pos,false);
    if(!root) return false;
    SetForegroundWindow(host);
    ShowWindow(root,SW_SHOW);
    SetForegroundWindow(root);
    SetFocus(root);
    return true;
}

void Popup::hideChild() {
    inChild=false;
    if(child) {
        DestroyWindow(child);
        child=nullptr;
    }
}

void Popup::select(Panel& panel,int index) {
    if(panel.selected==index) return;
    const bool main=&panel==&menu.root;
    if(main) hideChild();
    panel.selected=index;
    InvalidateRect(main?root:child,nullptr,FALSE);
}

void Popup::openChild(bool keyboard) {
    auto& panel=menu.root;
    const int i=panel.selected;
    if(i<0 || !panel.rows[i].group()) return;
    if(!child) {
        menu.populate(panel.rows[i].id,settings);
        RECT rect{};
        GetWindowRect(root,&rect);
        LONG x=rect.right+menu.child.width<=work.right?rect.right:rect.left-menu.child.width;
        child=create(root,menu.child,{x,rect.top+panel.bounds[i].top},true);
        if(!child) return;
        ShowWindow(child,SW_SHOWNOACTIVATE);
    }
    if(keyboard) {
        inChild=true;
        select(menu.child,0);
    }
}

void Popup::activate(Panel& panel) {
    if(panel.selected<0) return;
    const auto& row=panel.rows[panel.selected];
    if(row.group()) openChild(true);
    else command=row.id;
}

void Popup::key(WPARAM key) {
    Panel& panel=inChild?menu.child:menu.root;
    switch(key) {
    case VK_ESCAPE:
        if(!child) command=0;
        else hideChild();
        break;
    case VK_LEFT: hideChild(); break;
    case VK_RIGHT: if(!inChild) openChild(true); break;
    case VK_RETURN: case VK_SPACE: activate(panel); break;
    case VK_UP: case VK_DOWN: case VK_HOME: case VK_END: {
        if(!inChild) hideChild();
        const int n=int(panel.rows.size());
        const int step=(key==VK_UP || key==VK_END)?-1:1;
        int i=panel.selected;
        if(i<0 || key==VK_HOME || key==VK_END) i=step==1?n-1:0;
        do { i=(i+step+n)%n; } while(!panel.rows[i].id);
        select(panel,i);
        break;
    }
    }
}

void Popup::paint(HWND hwnd,const Panel& panel) {
    PAINTSTRUCT ps{};
    HDC dc=BeginPaint(hwnd,&ps);
    HDC buffer=CreateCompatibleDC(dc);
    BITMAPINFO info{};
    info.bmiHeader={sizeof(BITMAPINFOHEADER),panel.width,-panel.height,1,32,BI_RGB};
    void* bits=nullptr;
    HBITMAP bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&bits,nullptr,0);
    if(buffer && bitmap) {
        auto old=SelectObject(buffer,bitmap);
        menu.paint(buffer,panel);
        BitBlt(dc,0,0,panel.width,panel.height,buffer,0,0,SRCCOPY);
        SelectObject(buffer,old);
    } else menu.paint(dc,panel);
    if(bitmap) DeleteObject(bitmap);
    if(buffer) DeleteDC(buffer);
    EndPaint(hwnd,&ps);
}

LRESULT CALLBACK Popup::procedure(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp) {
    if(msg==WM_NCCREATE) {
        auto cs=reinterpret_cast<CREATESTRUCTW*>(lp);
        SetWindowLongPtrW(hwnd,GWLP_USERDATA,LONG_PTR(cs->lpCreateParams));
    }
    auto* self=reinterpret_cast<Popup*>(GetWindowLongPtrW(hwnd,GWLP_USERDATA));
    if(!self) return DefWindowProcW(hwnd,msg,wp,lp);
    const bool main=hwnd==self->root;
    auto& panel=main?self->menu.root:self->menu.child;
    switch(msg) {
    case WM_MOUSEACTIVATE: return main?MA_ACTIVATE:MA_NOACTIVATE;
    case WM_PAINT: self->paint(hwnd,panel); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_ACTIVATE:
        if(main && LOWORD(wp)==WA_INACTIVE && self->command<0) self->command=0;
        break;
    case WM_CANCELMODE: case WM_CLOSE: case WM_DISPLAYCHANGE: case WM_DPICHANGED:
        if(self->command<0) self->command=0;
        return 0;
    case WM_KEYDOWN:
        if(self->command<0) self->key(wp);
        return 0;
    case WM_MOUSEMOVE: case WM_LBUTTONDOWN: case WM_RBUTTONDOWN: {
        if(self->command>=0) return 0;
        int i=panel.hit({GET_X_LPARAM(lp),GET_Y_LPARAM(lp)});
        // Keep the submenu open across the padded strip between the windows.
        if(i<0 && main && self->child) return 0;
        self->inChild=!main;
        self->select(panel,i);
        if(i<0) return 0;
        if(msg!=WM_MOUSEMOVE) self->activate(panel);
        else if(main && panel.rows[i].group()) self->openChild(false);
        return 0;
    }
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}
} // namespace cat::tray

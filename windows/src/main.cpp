#define _WIN32_WINNT 0x0A00
#include "browser.h"
#include "renderer.h"
#include <windowsx.h>
#include <commctrl.h>
#include <dwmapi.h>
#include <shellscalingapi.h>
#include <shellapi.h>
#include <algorithm>

namespace {
enum { Menu = 10, Close, Address, Settings, Try, Retry, Previous, Next, First = 100 };
enum { SystemTheme = 1, Light, Dark, Names, Copy, Defaults, Shortcuts, About };
const bool chinese = PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_CHINESE;
const wchar_t* tr(const wchar_t* zh, const wchar_t* en) { return chinese ? zh : en; }

struct Colors { unsigned background, text, secondary, field, border, hover, pressed, accent, onAccent; };
constexpr Colors light{0xf5f5f5,0x191919,0x565656,0xffffff,0xd6d6d6,0xe5e5e5,0xd9d9d9,0x0067c0,0xffffff};
constexpr Colors dark{0x282828,0xffffff,0xc7c7c7,0x1c1c1c,0x484848,0x424242,0x505050,0x60cdff,0x101010};
COLORREF rgb(unsigned c) { return RGB(c >> 16, c >> 8, c); }

class Window {
    HWND hwnd{}, edit{}, tip{};
    HFONT font{};
    HBRUSH field{};
    Renderer draw;
    Colors colors = light;
    UINT dpi = 96;
    int width{}, height{}, columns{}, rows{}, topRow{};
    DWORD theme = setting(L"Theme");
    bool names = setting(L"Names") != 0;
    wstring link, scheme, status, exe;
    std::vector<Browser> apps;
    HWND hovered{};
    int px(int n) const { return MulDiv(n,dpi,96); }
    int count() const { return int(apps.size()); }
    HWND control(int id) const { return GetDlgItem(hwnd,id); }
    void refreshTheme() {
        DWORD useLight = 1, bytes = sizeof useLight;
        RegGetValueW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                     L"AppsUseLightTheme",RRF_RT_REG_DWORD,nullptr,&useLight,&bytes);
        BOOL night = theme == Dark || (!theme && !useLight);
        colors = night ? dark : light;
        HIGHCONTRASTW hc{};
        hc.cbSize = sizeof hc;
        if (SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof hc, &hc, 0) && (hc.dwFlags & HCF_HIGHCONTRASTON)) {
            unsigned bg = rgb(GetSysColor(COLOR_WINDOW)), fg = rgb(GetSysColor(COLOR_WINDOWTEXT));
            colors = {bg,fg,fg,bg,fg,bg,bg,rgb(GetSysColor(COLOR_HIGHLIGHT)),rgb(GetSysColor(COLOR_HIGHLIGHTTEXT))};
        }
        DwmSetWindowAttribute(hwnd,20,&night,sizeof night);
        int corner = 2;
        DwmSetWindowAttribute(hwnd,33,&corner,sizeof corner);
        if (field) DeleteObject(field);
        field = CreateSolidBrush(rgb(colors.field));
        RedrawWindow(hwnd,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN);
    }
    void hover(HWND now) {
        if (hovered == now) return;
        if (hovered) InvalidateRect(hovered,nullptr,FALSE);
        hovered = now;
        if (now) InvalidateRect(now,nullptr,FALSE);
    }
    static LRESULT CALLBACK buttonProc(HWND button, UINT message, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR data) {
        auto& self = *reinterpret_cast<Window*>(data);
        if (message == WM_MOUSEMOVE && self.hovered != button) {
            TRACKMOUSEEVENT track{sizeof track,TME_LEAVE,button,0};
            TrackMouseEvent(&track);
            self.hover(button);
        }
        if (message == WM_MOUSELEAVE && self.hovered == button) self.hover(nullptr);
        if (message == WM_MBUTTONUP && GetDlgCtrlID(button) >= First) {
            self.launch(GetDlgCtrlID(button)-First,true);
            return 0;
        }
        return DefSubclassProc(button,message,wp,lp);
    }
    HWND button(int id, const wchar_t* name, int x, int y, int w, int h) {
        auto child = CreateWindowW(L"BUTTON", name, WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_OWNERDRAW,
            px(x),px(y),px(w),px(h),hwnd,reinterpret_cast<HMENU>(INT_PTR(id)),nullptr,nullptr);
        SetWindowSubclass(child,buttonProc,1,reinterpret_cast<DWORD_PTR>(this));
        if (id >= First) {
            TOOLINFOW info{};
            info.cbSize = sizeof info;
            info.hwnd = hwnd;
            info.uFlags = TTF_IDISHWND|TTF_SUBCLASS;
            info.uId = reinterpret_cast<UINT_PTR>(child);
            info.lpszText = const_cast<wchar_t*>(name);
            SendMessageW(tip,TTM_ADDTOOLW,0,reinterpret_cast<LPARAM>(&info));
        }
        return child;
    }
    void drawButton(const DRAWITEMSTRUCT& item) {
        if (!draw.begin(item.hDC,item.rcItem,dpi,colors.background)) return;
        int id = item.CtlID;
        float w = item.rcItem.right * 96.f / dpi, h = item.rcItem.bottom * 96.f / dpi;
        bool hot = hovered == item.hwndItem, pressed = item.itemState & ODS_SELECTED;
        bool focus = item.itemState & ODS_FOCUS;
        bool action = id == Settings || id == Try || id == Retry;
        float radius = id >= First ? 18 : action ? 7 : h/2;
        if (hot || pressed || action || id == Close) {
            auto fill = pressed ? colors.pressed : hot ? colors.hover : colors.field;
            if (id == Settings && !pressed) fill = colors.accent;
            draw.box(1,1,w-2,h-2,radius,fill);
        }
        if (focus && !(item.itemState & ODS_NOFOCUSRECT) && id != Settings)
            draw.box(2,2,w-4,h-4,radius,colors.accent,true);
        if (id >= First) {
            auto& app = apps[id-First];
            float size = pressed ? 86 : 92;
            draw.icon(app.exe,(w-size)/2,(h-size)/2-(names ? 11 : 0),size);
            if (names) draw.label(app.name,h-29,w,22,14,colors.text);
        } else if (action) {
            wchar_t text[128];
            GetWindowTextW(item.hwndItem,text,128);
            draw.label(text,0,w,h,14,id == Settings && !pressed ? colors.onAccent : colors.text,true);
        } else {
            const wchar_t* glyph = id == Menu ? L"\uE700" : id == Close ? L"\uE711" :
                                   id == Previous ? L"\uE70E" : L"\uE70D";
            draw.label(glyph,0,w,h,id == Menu ? 16 : 12,colors.text,false,true);
        }
        draw.end();
    }
    void paint() {
        PAINTSTRUCT ps;
        auto dc = BeginPaint(hwnd,&ps);
        RECT area;
        GetClientRect(hwnd,&area);
        if (draw.begin(dc,area,dpi,colors.background)) {
            if (link.empty()) {
                draw.icon(exe,(width-64)/2,23,64);
                draw.label(L"Junction",95,width,36,26,colors.text,true);
                draw.label(tr(L"为每个链接选择浏览器",L"Choose a browser for each link"),133,width,24,15,colors.secondary);
                draw.label(status,177,width,28,14,colors.text);
            } else {
                draw.box(58,height-49,width-116,36,18,colors.field);
                draw.box(58,height-49,width-116,36,18,GetFocus()==edit ? colors.accent : colors.border,true);
                if (apps.empty()) draw.label(tr(L"未找到可用的浏览器",L"No browsers found"),25,width,40,17,colors.text);
            }
            draw.end();
        }
        EndPaint(hwnd,&ps);
    }
    void updateStatus() {
        bool http = isDefault(L"http"), https = isDefault(L"https");
        status = http && https ? tr(L"已设为默认浏览器",L"Junction is your default browser") :
                 http ? tr(L"请将 HTTPS 设为 Junction",L"Set Junction as the HTTPS default") :
                 https ? tr(L"请将 HTTP 设为 Junction",L"Set Junction as the HTTP default") :
                 tr(L"尚未设为默认浏览器",L"Junction is not your default browser");
        InvalidateRect(hwnd,nullptr,FALSE);
    }
    wstring address() const {
        if (!edit) return link;
        wstring value(GetWindowTextLengthW(edit)+1,0);
        value.resize(GetWindowTextW(edit,value.data(),int(value.size())));
        return value;
    }
    void layout(RECT work, int selected = 0) {
        hovered = nullptr;
        if (tip) DestroyWindow(tip);
        while (auto child = GetWindow(hwnd,GW_CHILD)) DestroyWindow(child);
        edit = tip = nullptr;
        if (font) DeleteObject(font);
        font = CreateFontW(-px(15),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
        int maxW = MulDiv(work.right-work.left,96,dpi), maxH = MulDiv(work.bottom-work.top,96,dpi);
        columns = std::clamp((maxW-42)/146,1,std::clamp(count(),1,5));
        int total = (count()+columns-1)/columns;
        rows = std::clamp((maxH-72)/146,1,std::max(total,1));
        topRow = std::clamp(topRow,0,std::max(0,total-rows));
        width = std::min(maxW,link.empty() ? 416 : std::max(360,columns*146+42));
        height = link.empty() ? 288 : 72+rows*146;
        SetWindowPos(hwnd,nullptr,(work.left+work.right-px(width))/2,(work.top+work.bottom-px(height))/2,
                     px(width),px(height),SWP_NOZORDER|SWP_NOACTIVATE);
        button(Menu,tr(L"菜单",L"Menu"),12,link.empty()?10:height-49,36,36);
        button(Close,tr(L"关闭",L"Close"),width-44,link.empty()?12:height-47,32,32);
        if (link.empty()) {
            updateStatus();
            SetFocus(button(Settings,tr(L"打开默认应用设置",L"Open Default apps"),width/2-160,224,178,40));
            button(Try,tr(L"测试链接",L"Try a link"),width/2+28,224,132,40);
        } else {
            tip = CreateWindowExW(WS_EX_TOPMOST,TOOLTIPS_CLASSW,nullptr,WS_POPUP|TTS_ALWAYSTIP|TTS_NOPREFIX,
                                  0,0,0,0,hwnd,nullptr,nullptr,nullptr);
            edit = CreateWindowW(L"EDIT",link.c_str(),WS_CHILD|WS_VISIBLE|WS_TABSTOP|ES_CENTER|ES_AUTOHSCROLL,
                px(74),px(height-41),px(width-148),px(21),hwnd,HMENU(Address),nullptr,nullptr);
            SendMessageW(edit,WM_SETFONT,WPARAM(font),TRUE);
            SendMessageW(edit,EM_SETLIMITTEXT,32766,0);
            if (!count()) SetFocus(button(Retry,tr(L"重新扫描",L"Scan again"),width/2-65,80,130,38));
            for (int i=topRow*columns; i<std::min(count(),(topRow+rows)*columns); ++i) {
                int n = std::min(columns,count()-i+i%columns);
                int x = (width-n*146+12)/2 + i%columns*146;
                button(First+i,apps[i].name.c_str(),x,18+(i/columns-topRow)*146,134,134);
            }
            if (topRow) button(Previous,tr(L"向上滚动",L"Scroll up"),width-26,20,24,24);
            if (topRow+rows<total) button(Next,tr(L"向下滚动",L"Scroll down"),width-26,height-94,24,24);
            if (count()) SetFocus(control(First+selected));
        }
        InvalidateRect(hwnd,nullptr,FALSE);
    }

    RECT workArea() const {
        MONITORINFO info{};
        info.cbSize = sizeof info;
        GetMonitorInfoW(MonitorFromWindow(hwnd,MONITOR_DEFAULTTONEAREST),&info);
        return info.rcWork;
    }
    void focusApp(int index) {
        if (index<0 || index>=count()) return;
        int row = index/columns;
        if (row<topRow || row>=topRow+rows) {
            topRow = row<topRow ? row : row-rows+1;
            auto current = address();
            layout(workArea(),index);
            SetWindowTextW(edit,current.c_str());
        }
        SetFocus(control(First+index));
    }
    void show(const wstring& value) {
        link = value;
        scheme = schemeOf(link);
        apps = browsers(scheme);
        topRow = 0;
        layout(workArea());
    }
    void notify(const wchar_t* message) {
        MessageBoxW(hwnd,message,L"Junction",MB_OK|MB_ICONINFORMATION);
    }
    void launch(int index, bool keep) {
        if (index<0 || index>=count()) return;
        auto url = address();
        auto protocol = schemeOf(url);
        if (protocol.empty()) {
            notify(tr(L"请输入有效的 HTTP 或 HTTPS 链接。",L"Enter a valid HTTP or HTTPS link."));
            SetFocus(edit);
            return;
        }
        Browser browser = apps[index];
        if (protocol != scheme) {
            auto choices = browsers(protocol);
            auto match = std::find_if(choices.begin(),choices.end(),[&](const Browser& app){return app.exe == browser.exe;});
            if (match == choices.end()) { show(url); return; }
            browser = *match;
        }
        if (!browser.launch(url)) notify(tr(L"无法启动浏览器，请重新扫描。",L"Unable to start browser. Scan again."));
        else if (!keep) PostMessageW(hwnd,WM_CLOSE,0,0);
    }
    void copy() {
        auto value = address();
        auto bytes = (value.size()+1)*sizeof(wchar_t);
        HGLOBAL data = GlobalAlloc(GMEM_MOVEABLE,bytes);
        auto ptr = GlobalLock(data);
        if (ptr) {
            memcpy(ptr,value.c_str(),bytes);
            GlobalUnlock(data);
            if (OpenClipboard(hwnd)) {
                bool success = EmptyClipboard() && SetClipboardData(CF_UNICODETEXT,data);
                CloseClipboard();
                if (success) return;
            }
        }
        GlobalFree(data);
        notify(tr(L"无法复制链接。",L"Could not copy link."));
    }
    void menu() {
        auto popup = CreatePopupMenu();
        auto appearance = CreatePopupMenu();
        AppendMenuW(appearance,0,SystemTheme,tr(L"跟随系统",L"System"));
        AppendMenuW(appearance,0,Light,tr(L"浅色",L"Light"));
        AppendMenuW(appearance,0,Dark,tr(L"深色",L"Dark"));
        CheckMenuRadioItem(appearance,SystemTheme,Dark,theme ? theme : DWORD(SystemTheme),MF_BYCOMMAND);
        AppendMenuW(popup,MF_POPUP,UINT_PTR(appearance),tr(L"外观",L"Appearance"));
        AppendMenuW(popup,names ? MF_CHECKED : 0,Names,tr(L"显示浏览器名称",L"Show browser names"));
        if (edit) {
            AppendMenuW(popup,0,Copy,tr(L"复制链接\tCtrl+C",L"Copy link\tCtrl+C"));
            AppendMenuW(popup,0,Retry,tr(L"重新扫描",L"Scan again"));
            AppendMenuW(popup,0,Defaults,tr(L"默认应用设置",L"Default apps"));
        }
        AppendMenuW(popup,MF_SEPARATOR,0,nullptr);
        AppendMenuW(popup,0,Shortcuts,tr(L"键盘快捷键",L"Keyboard shortcuts"));
        AppendMenuW(popup,0,About,tr(L"关于 Junction",L"About Junction"));
        RECT rect;
        GetWindowRect(control(Menu),&rect);
        int id = TrackPopupMenu(popup,TPM_RETURNCMD|TPM_RIGHTBUTTON|(edit ? TPM_BOTTOMALIGN : 0),
                                rect.left,edit ? rect.top : rect.bottom,0,hwnd,nullptr);
        DestroyMenu(popup);
        if (id) SendMessageW(hwnd,WM_COMMAND,id,0);
    }
    void command(int id) {
        switch (id) {
        case Close: PostMessageW(hwnd,WM_CLOSE,0,0); break;
        case Menu: menu(); break;
        case Settings: case Defaults:
            if (INT_PTR(ShellExecuteW(hwnd,L"open",L"ms-settings:defaultapps",nullptr,nullptr,SW_SHOW))<=32)
                notify(tr(L"无法打开系统设置。",L"Could not open Settings."));
            break;
        case Try: show(L"https://example.com/"); break;
        case Retry: {
            auto value = address();
            if (schemeOf(value).empty()) notify(tr(L"请输入有效网址。",L"Enter a valid URL."));
            else show(value);
            break;
        }
        case Next: focusApp((topRow+rows)*columns); break;
        case Previous: focusApp((topRow-1)*columns); break;
        case Copy: copy(); break;
        case Light: case Dark: case SystemTheme:
            theme = id == SystemTheme ? 0 : id;
            saveSetting(L"Theme",theme);
            refreshTheme();
            break;
        case Names:
            names = !names;
            saveSetting(L"Names",names);
            RedrawWindow(hwnd,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN);
            break;
        case Shortcuts:
            notify(tr(L"1–9　快速打开\n方向键　选择浏览器\nEnter / Space　打开\nCtrl + 单击或中键　保持窗口打开\nCtrl+L　编辑链接\nCtrl+C　复制链接\nEsc　关闭",
                L"1–9   Open browser\nArrows   Select browser\nEnter / Space   Open\nCtrl+click or middle click   Keep open\nCtrl+L   Edit link\nCtrl+C   Copy link\nEsc   Close"));
            break;
        case About: notify(L"Junction 1.1.0\nGPL-3.0\nhttps://github.com/6078HITHEDAY/Junction_win"); break;
        default: if (id>=First) launch(id-First,GetKeyState(VK_CONTROL)<0);
        }
    }
    bool key(const MSG& msg) {
        if (msg.message != WM_KEYDOWN) return false;
        int k = int(msg.wParam);
        if (k==VK_TAB || (k>=VK_LEFT && k<=VK_DOWN))
            SendMessageW(hwnd,WM_CHANGEUISTATE,MAKEWPARAM(UIS_CLEAR,UISF_HIDEFOCUS),0);
        bool ctrl = GetKeyState(VK_CONTROL)<0;
        if (k==VK_ESCAPE) { command(Close); return true; }
        if (k==VK_F10) { menu(); return true; }
        if (k==VK_TAB) {
            auto next = GetNextDlgTabItem(hwnd,GetFocus(),GetKeyState(VK_SHIFT)<0);
            if (next) SetFocus(next);
            return true;
        }
        if (edit && ctrl && (k=='L' || (GetFocus()==edit && k=='A'))) {
            SetFocus(edit);
            SendMessageW(edit,EM_SETSEL,0,-1);
            return true;
        }
        if (edit && ctrl && k=='C') {
            DWORD start, end;
            SendMessageW(edit,EM_GETSEL,WPARAM(&start),LPARAM(&end));
            if (GetFocus()==edit && start!=end) return false;
            copy();
            return true;
        }
        if (edit && GetFocus()==edit) {
            if (k!=VK_RETURN) return false;
            if (schemeOf(address()).empty()) notify(tr(L"请输入有效网址。",L"Enter a valid URL."));
            else show(address());
            return true;
        }
        int id = GetDlgCtrlID(GetFocus());
        if (k==VK_RETURN || k==VK_SPACE) {
            if (!(msg.lParam & (1<<30))) command(id);
            return true;
        }
        if (!edit || !count()) return false;
        if (k>=VK_NUMPAD1 && k<=VK_NUMPAD9) k = k-VK_NUMPAD1+'1';
        if (k>='1' && k<='9') {
            if (!(msg.lParam & (1<<30))) launch(k-'1',ctrl);
            return true;
        }
        if (k>=VK_LEFT && k<=VK_DOWN) {
            int delta = k==VK_LEFT ? -1 : k==VK_RIGHT ? 1 : k==VK_UP ? -columns : columns;
            focusApp(id<First ? 0 : (id-First+delta+count())%count());
            return true;
        }
        return false;
    }
    LRESULT handle(UINT message,WPARAM wp,LPARAM lp) {
        switch (message) {
        case WM_PAINT: paint(); return 0;
        case WM_ERASEBKGND: return 1;
        case WM_DRAWITEM: drawButton(*reinterpret_cast<DRAWITEMSTRUCT*>(lp)); return TRUE;
        case WM_CTLCOLOREDIT:
            SetTextColor(HDC(wp),rgb(colors.text));
            SetBkColor(HDC(wp),rgb(colors.field));
            return LRESULT(field);
        case WM_COMMAND:
            if (LOWORD(wp)==Address) {
                if (HIWORD(wp)==EN_SETFOCUS || HIWORD(wp)==EN_KILLFOCUS) InvalidateRect(hwnd,nullptr,FALSE);
            } else if (!HIWORD(wp)) command(LOWORD(wp));
            return 0;
        case WM_NCHITTEST: {
            POINT point{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
            ScreenToClient(hwnd,&point);
            return ChildWindowFromPointEx(hwnd,point,CWP_SKIPINVISIBLE)==hwnd ? HTCAPTION : HTCLIENT;
        }
        case WM_MOUSEWHEEL:
            if (edit) command(GET_WHEEL_DELTA_WPARAM(wp)>0 ? Previous : Next);
            return 0;
        case WM_ACTIVATE:
            if (LOWORD(wp)!=WA_INACTIVE && link.empty()) updateStatus();
            break;
        case WM_SETTINGCHANGE: case WM_THEMECHANGED: refreshTheme(); break;
        case WM_DPICHANGED: {
            dpi = HIWORD(wp);
            auto rect = reinterpret_cast<RECT*>(lp);
            SetWindowPos(hwnd,nullptr,rect->left,rect->top,rect->right-rect->left,rect->bottom-rect->top,SWP_NOZORDER);
            if (width) PostMessageW(hwnd,WM_APP,0,0);
            return 0;
        }
        case WM_APP: case WM_DISPLAYCHANGE: {
            auto value = address();
            layout(workArea(),topRow*columns);
            if (edit) SetWindowTextW(edit,value.c_str());
            return 0;
        }
        case WM_DESTROY: PostQuitMessage(0); return 0;
        }
        return DefWindowProcW(hwnd,message,wp,lp);
    }
    static LRESULT CALLBACK proc(HWND window,UINT message,WPARAM wp,LPARAM lp) {
        auto self = reinterpret_cast<Window*>(GetWindowLongPtrW(window,GWLP_USERDATA));
        if (message==WM_NCCREATE) {
            self = static_cast<Window*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);
            self->hwnd = window;
            SetWindowLongPtrW(window,GWLP_USERDATA,LONG_PTR(self));
        }
        if (self) return self->handle(message,wp,lp);
        return DefWindowProcW(window,message,wp,lp);
    }
public:
    ~Window() {
        DeleteObject(font);
        DeleteObject(field);
    }
    int run(HINSTANCE instance, const wstring& value) {
        if (!draw.init()) return 1;
        wchar_t path[32768];
        GetModuleFileNameW(nullptr,path,32768);
        exe = path;
        WNDCLASSW wc{};
        wc.lpfnWndProc = proc;
        wc.hInstance = instance;
        wc.hIcon = LoadIconW(instance,MAKEINTRESOURCEW(1));
        wc.hCursor = LoadCursorW(nullptr,IDC_ARROW);
        wc.lpszClassName = L"JunctionPicker";
        if (!RegisterClassW(&wc)) return 1;
        POINT cursor;
        GetCursorPos(&cursor);
        if (!CreateWindowExW(WS_EX_APPWINDOW,wc.lpszClassName,L"Junction",WS_POPUP|WS_CLIPCHILDREN|WS_SYSMENU,
                             cursor.x,cursor.y,1,1,nullptr,nullptr,instance,this)) return 1;
        dpi = GetDpiForWindow(hwnd);
        refreshTheme();
        if (value.empty()) layout(workArea());
        else show(value);
        ShowWindow(hwnd,SW_SHOW);
        SendMessageW(hwnd,WM_CHANGEUISTATE,MAKEWPARAM(UIS_SET,UISF_HIDEFOCUS),0);
        SetForegroundWindow(hwnd);
        SetFocus(control(edit ? (count() ? First : Retry) : Settings));
        UpdateWindow(hwnd);
        MSG msg;
        while (GetMessageW(&msg,nullptr,0,0)>0) {
            if (key(msg)) continue;
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        return 0;
    }
};
}

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int) {
    int argc;
    auto argv = CommandLineToArgvW(GetCommandLineW(),&argc);
    if (!argv) return 1;
    wstring link = argc==2 ? argv[1] : L"";
    LocalFree(argv);
    if (argc>2 || (argc==2 && schemeOf(link).empty())) {
        MessageBoxW(nullptr,tr(L"请提供一个有效的 HTTP 或 HTTPS 链接。",L"Provide one valid HTTP or HTTPS link."),L"Junction",MB_ICONERROR);
        return 1;
    }
    if (FAILED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED))) return 1;
    INITCOMMONCONTROLSEX controls{sizeof controls,ICC_WIN95_CLASSES};
    InitCommonControlsEx(&controls);
    int result = Window().run(instance,link);
    CoUninitialize();
    return result;
}

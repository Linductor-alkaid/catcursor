using System;
using System.Drawing;
using System.Runtime.InteropServices;
using System.Windows.Forms;

internal static class Win
{
    [DllImport("user32.dll")] public static extern bool SetProcessDpiAwarenessContext(IntPtr value);
    [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr h,IntPtr after,int x,int y,int width,int height,uint flags);
    [DllImport("user32.dll")] public static extern bool SetLayeredWindowAttributes(IntPtr h,int color,byte alpha,int flags);
    [DllImport("user32.dll")] public static extern bool RegisterHotKey(IntPtr h,int id,int modifiers,int key);
    [DllImport("user32.dll")] public static extern bool UnregisterHotKey(IntPtr h,int id);
    [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] public static extern IntPtr WindowFromPoint(Point pt);
    [DllImport("user32.dll")] public static extern bool GetCursorPos(out Point pt);
    [DllImport("user32.dll")] public static extern bool GetCursorInfo(ref CursorState cursor);
    [DllImport("user32.dll")] public static extern IntPtr LoadCursor(IntPtr module, int id);
    [DllImport("user32.dll")] public static extern short GetAsyncKeyState(int key);
    [DllImport("wtsapi32.dll")] static extern bool WTSRegisterSessionNotification(IntPtr hWnd,int flags);
    [DllImport("wtsapi32.dll")] static extern bool WTSUnRegisterSessionNotification(IntPtr hWnd);
    static IntPtr sessionWindow;
    // Register for session unlock notifications. The registration is owned by
    // the window, so it must be removed before that window is destroyed; a
    // failed registration is logged once so a missing unlock notification can
    // be diagnosed.
    public static void WatchSession(IntPtr window) {
        try {
            if(WTSRegisterSessionNotification(window,0))sessionWindow=window;
            else Program.Log("WTSRegisterSessionNotification failed: "+Marshal.GetLastWin32Error());
        } catch(DllNotFoundException){} catch(EntryPointNotFoundException){}
    }
    public static void UnwatchSession() {
        IntPtr window=sessionWindow;
        sessionWindow=IntPtr.Zero;
        if(window==IntPtr.Zero)return;
        try {WTSUnRegisterSessionNotification(window);} catch(DllNotFoundException){} catch(EntryPointNotFoundException){}
    }
    [DllImport("user32.dll")] public static extern bool EnableWindow(IntPtr window,bool enabled);
    [DllImport("user32.dll")] static extern uint GetDpiForWindow(IntPtr window);
    // DPI scale of the window, matching the scale used for the overlay's
    // pointer coordinates. Missing on pre-1607 Windows, where 96 DPI is assumed.
    public static double Scale(IntPtr window)
    {
        try {
            uint dpi=GetDpiForWindow(window);
            if(dpi!=0)return dpi/96.0;
        } catch(EntryPointNotFoundException){}
        return 1;
    }
    [StructLayout(LayoutKind.Sequential)]
    public struct CursorState { public int size,flags; public IntPtr cursor; public Point position; }

    [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern IntPtr FindWindowEx(IntPtr parent,IntPtr after,string name,string title);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr window,out uint pid);
    [DllImport("user32.dll")] static extern int GetWindowLong(IntPtr h,int index);
    [DllImport("user32.dll")] static extern int SetWindowLong(IntPtr h,int index,int value);
    [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr h,out NativeRect rect);
    [StructLayout(LayoutKind.Sequential)]
    struct NativeRect {public int left,top,right,bottom;}

    // A composition WebView can create its own layered popup at the bottom
    // of the z-order, above Progman. It is separate from the visible Surface.
    // Match only our browser's desktop-sized proxy, never the preview or
    // another app's WebView. Recheck when the controller is shown/recreated.
    public static void PassThroughProxy(uint browser,Rectangle area)
    {
        const int ExStyle=-20, layeredTool=0x08080080, transparent=0x20;
        if(browser==0)return;
        IntPtr w=IntPtr.Zero;
        while((w=FindWindowEx(IntPtr.Zero,w,"Chrome_WidgetWin_1",null))!=IntPtr.Zero){
            uint pid;
            GetWindowThreadProcessId(w,out pid);
            if(pid!=browser)continue;
            int style=GetWindowLong(w,ExStyle);
            if((style&layeredTool)!=layeredTool || (style&transparent)!=0)continue;
            NativeRect r;
            if(!GetWindowRect(w,out r)||Rectangle.FromLTRB(r.left,r.top,r.right,r.bottom)!=area)continue;
            SetWindowLong(w,ExStyle,style|transparent);
        }
    }

    public static void MaintainOverlay(IntPtr surface,uint browser,Rectangle bounds)
    {
        PassThroughProxy(browser,bounds);
        AssertTopmost(surface,browser);
    }

    // A newly shown topmost window (toasts, taskbar thumbnails, tooltips)
    // joins the top of the topmost band, above our overlay, while our window
    // keeps WS_EX_TOPMOST. Walk the z-order above the surface and re-raise it
    // when another app's visible topmost window slipped on top. Windows of
    // this process (yarn target) and the WebView browser are ignored, and
    // higher-band shell surfaces (Start, Quick Settings) stay above by design.
    [DllImport("user32.dll")] static extern IntPtr GetWindow(IntPtr window,uint command);
    [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr window);
    // Visible window of another process above the overlay that can actually
    // cover the pet, or zero. Every visible window above the surface in the
    // z-order (topmost or not) hides it: the WS_EX_TOPMOST bit alone does not
    // guarantee the window stays in the topmost band. Falling out of the band
    // (for example after a shell/Win+D z-order shuffle) leaves the overlay
    // below ordinary windows while the style bit is still set, so a normal
    // window found in the walk must trigger a re-raise as well. Tiny helper
    // windows (IME/GDI+ hooks, shell staging windows, 1x1 ghosts) can never
    // hide the pet and are skipped.
    static IntPtr TopmostCover(IntPtr surface,uint browser)
    {
        uint self;
        GetWindowThreadProcessId(surface,out self);
        for(IntPtr w=GetWindow(surface,3);w!=IntPtr.Zero;w=GetWindow(w,3)) {
            if(!IsWindowVisible(w))continue;
            uint pid;
            GetWindowThreadProcessId(w,out pid);
            if(pid==self || (browser!=0 && pid==browser))continue;
            NativeRect r;
            if(!GetWindowRect(w,out r) || r.right-r.left<24 || r.bottom-r.top<24)continue;
            return w;
        }
        return IntPtr.Zero;
    }
    static IntPtr blockedBy;
    static int blockedAt;
    public static void AssertTopmost(IntPtr surface,uint browser)
    {
        if((GetWindowLong(surface,-20)&8)==0) {
            SetWindowPos(surface,new IntPtr(-1),0,0,0,0,0x13);
            return;
        }
        IntPtr cover=TopmostCover(surface,browser);
        if(cover==IntPtr.Zero)return;
        // If re-raising did not lift the overlay above a window (it lives in a
        // higher band we cannot pass, such as shell tooltips), back off for a
        // while instead of calling SetWindowPos on every check.
        if(cover==blockedBy && unchecked(Environment.TickCount-blockedAt)<2000)return;
        SetWindowPos(surface,new IntPtr(-1),0,0,0,0,0x13);
        IntPtr left=TopmostCover(surface,browser);
        blockedBy=left;
        if(left!=IntPtr.Zero)blockedAt=Environment.TickCount;
    }

    // Only the first entries of each DirectComposition vtable are needed.
    [ComImport,Guid("C37EA93A-E7AA-450D-B16F-9746CB0407F3"),InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
    internal interface Device {
        void Commit();
        void WaitForCommitCompletion();
        void GetFrameStatistics(IntPtr stats);
        void CreateTargetForHwnd(IntPtr hwnd,[MarshalAs(UnmanagedType.Bool)] bool top,out Target target);
        void CreateVisual([MarshalAs(UnmanagedType.IUnknown)] out object visual);
    }
    [ComImport,Guid("EACDD04C-117E-4E17-88F4-D1B12B0E3D89"),InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
    internal interface Target { void SetRoot([MarshalAs(UnmanagedType.IUnknown)] object root); }
    [DllImport("dcomp.dll",PreserveSig=false)]
    public static extern void DCompositionCreateDevice(IntPtr dxgi,ref Guid iid,out Device device);
}

internal sealed class Surface : Form
{
    Win.Device device;
    Win.Target target;
    public object Visual;
    public Action Toggle;
    public Action<IntPtr> RawMouse;
    public Action Resized;
    public Action Resumed;
    public Surface()
    {
        Text="Cat Cursor · Desktop";
        FormBorderStyle=FormBorderStyle.None;
        StartPosition=FormStartPosition.Manual;
        AutoScaleMode=AutoScaleMode.None;
        ShowInTaskbar=false;
        TopMost=true;
        Bounds=SystemInformation.VirtualScreen;
    }
    protected override bool ShowWithoutActivation { get { return true; } }
    protected override CreateParams CreateParams {
        get {
            CreateParams p=base.CreateParams;
            // Transparent, non-activating tool window without an opaque GDI surface.
            p.ExStyle |= 0x08000000 | 0x00200000 | 0x80000 | 0x80 | 0x20;
            return p;
        }
    }
    protected override void OnPaintBackground(PaintEventArgs e) {}
    protected override void WndProc(ref Message m)
    {
        if(m.Msg==0xff && RawMouse!=null)RawMouse(m.LParam);
        if(m.Msg==0x21){m.Result=(IntPtr)3;return;}
        if(m.Msg==0x84) { m.Result=new IntPtr(-1); return; }
        if(m.Msg==0x312 && Toggle!=null) { Toggle();return; }
        // Resume from standby and session unlock: display/DPI state is
        // re-negotiated while the process is frozen, so let the host re-assert
        // the overlay scale and bounds once things settle.
        if(m.Msg==0x218 && Resumed!=null) {
            long reason=m.WParam.ToInt64();
            if(reason==0x6 || reason==0x7 || reason==0x12)Resumed();
        }
        if(m.Msg==0x2B1 && Resumed!=null && m.WParam.ToInt64()==0x8)Resumed();
        base.WndProc(ref m);
        if((m.Msg==0x7e || m.Msg==0x2e0) && Resized!=null) BeginInvoke(Resized);
    }
    public void Attach()
    {
        Win.SetLayeredWindowAttributes(Handle,0,255,2);
        Win.WatchSession(Handle);
        var guid=typeof(Win.Device).GUID;
        Win.DCompositionCreateDevice(IntPtr.Zero,ref guid,out device);
        device.CreateTargetForHwnd(Handle,true,out target);
        device.CreateVisual(out Visual);
        target.SetRoot(Visual);
    }
    public void Commit() {device.Commit();}
    public void Release()
    {
        // The session notification is tied to this window: unregister before
        // the handle is destroyed.
        Win.UnwatchSession();
        if(Visual!=null) Marshal.ReleaseComObject(Visual);
        if(target!=null) Marshal.ReleaseComObject(target);
        if(device!=null) Marshal.ReleaseComObject(device);
    }
}

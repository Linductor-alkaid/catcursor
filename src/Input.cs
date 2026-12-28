using System;
using System.Drawing;
using System.Diagnostics;
using System.Text;
using System.Runtime.InteropServices;
using System.Windows.Forms;

internal sealed class Input : IDisposable
{
    readonly Action<string> send;
    readonly Surface surface;
    readonly YarnTarget target=new YarnTarget();
    public Rectangle Screen;
    public int[] Ball;
    public bool Active;
    public bool OnDesktop {get;private set;}
    public bool OnPanel {get;private set;}
    IntPtr lastRoot;
    int lastPid;
    bool shellRoot,desktopRoot;
    [DllImport("user32.dll")] static extern IntPtr GetAncestor(IntPtr window,int flags);
    [DllImport("user32.dll")] static extern int GetWindowThreadProcessId(IntPtr window,out int pid);
    [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern int GetClassName(IntPtr window,StringBuilder name,int length);

    // Quick Settings lives in a higher shell band than normal HWND_TOPMOST windows.
    // Check the window at the pointer, not the focused app (sliders keep capture).
    bool ShellPanel(Point point)
    {
        IntPtr hit=Win.WindowFromPoint(point);
        IntPtr root=GetAncestor(hit,2);
        if(root==IntPtr.Zero){OnDesktop=false;return false;}
        int pid;
        GetWindowThreadProcessId(root,out pid);
        if(root==lastRoot && pid==lastPid){OnDesktop=desktopRoot;return shellRoot;}
        OnDesktop=desktopRoot=false;
        lastRoot=root;lastPid=pid;
        var name=new StringBuilder(128);
        GetClassName(root,name,name.Capacity);
        switch(name.ToString()) {
            case "Shell_TrayWnd": case "Shell_SecondaryTrayWnd":
            case "NotifyIconOverflowWindow": case "XamlExplorerHostIslandWindow":
            case "TaskListThumbnailWnd": return shellRoot=true;
            case "Progman": case "WorkerW": OnDesktop=desktopRoot=true;return shellRoot=false;
            case "ControlCenterWindow": case "ControlCenterWindowClass":
            case "TopLevelWindowForOverflowXamlIsland": return shellRoot=true;
        }
        shellRoot=false;
        try {
            using(var p=Process.GetProcessById(pid)){
                string app=p.ProcessName;
                shellRoot=PanelProcess(app) || (app=="explorer" && name.ToString()=="Windows.UI.Core.CoreWindow");
            }
        } catch(ArgumentException){} catch(InvalidOperationException){} catch(System.ComponentModel.Win32Exception){}
        return shellRoot;
    }
    int buttons;
    public bool LeftHeld {get{return (buttons&1)!=0;}}
    Point last;
    bool lastBusy;
    int loops;
    readonly IntPtr wait=Win.LoadCursor(IntPtr.Zero,32514),starting=Win.LoadCursor(IntPtr.Zero,32650);
    internal static bool PanelProcess(string name)
    {
        switch(name.ToLowerInvariant()){
            case "shellexperiencehost": case "shellhost": case "startmenuexperiencehost":
            case "searchhost": case "searchapp": case "searchui": case "textinputhost":
            case "shellexperiencehostbroker": case "widgets": case "widgetservice": return true;
            default:return false;
        }
    }
    [StructLayout(LayoutKind.Sequential)]
    struct Device {public ushort page,usage;public uint flags;public IntPtr window;}
    [StructLayout(LayoutKind.Sequential)]
    struct Packet {
        public uint type,size;
        public IntPtr device,parameter;
        public ushort flags,padding,buttonFlags,buttonData;
        public uint rawButtons;public int dx,dy;public uint extra;
    }
    [DllImport("user32.dll",SetLastError=true)]
    static extern bool RegisterRawInputDevices(Device[] items,uint count,int size);
    [DllImport("user32.dll")]
    static extern uint GetRawInputData(IntPtr source,uint command,out Packet packet,ref uint size,uint headerSize);
    static bool Subscribe(IntPtr window)
    {
        // RIDEV_INPUTSINK observes mouse events without cancelling normal mouse messages.
        var mouse=new Device{page=1,usage=2,flags=window==IntPtr.Zero?1u:0x100u,window=window};
        return RegisterRawInputDevices(new[]{mouse},1,Marshal.SizeOf(mouse));
    }
    public Input(Action<string> receiver,Surface owner)
    {
        send=receiver;surface=owner;
        surface.RawMouse=Read;
        if(!Subscribe(owner.Handle))throw new System.ComponentModel.Win32Exception();
    }
    public void Reset()
    {
        OnPanel=OnDesktop=false;lastRoot=IntPtr.Zero;buttons=0;lastBusy=false;
        target.Hide();
        last=new Point(int.MinValue,int.MinValue);
        send("cancel 0 0 0 0 0");
    }
    string Position(string action,Point point,int button,bool ctrl)
    {
        last=point;
        return action+" "+(point.X-Screen.Left)+" "+(point.Y-Screen.Top)+" "+button+" "+buttons+" "+(ctrl?1:0);
    }
    void Button(Point pos,int button,int mask,bool down,bool ctrl)
    {
        if(down)buttons|=mask;else buttons&=~mask;
        send(Position(down?"down":"up",pos,button,ctrl));
    }
    void Read(IntPtr source)
    {
        if(!Active)return;
        uint size=(uint)Marshal.SizeOf(typeof(Packet));
        Packet packet;
        if(GetRawInputData(source,0x10000003,out packet,ref size,(uint)(8+2*IntPtr.Size))!=size || packet.type!=0)return;
        int bits=packet.buttonFlags;
        if(bits==0)return;
        Point p;
        if(!Win.GetCursorPos(out p))return;
        bool ctrl=Win.GetAsyncKeyState(17)<0;
        if((bits&1)!=0)Button(p,0,1,true,ctrl);
        if((bits&2)!=0)Button(p,0,1,false,ctrl);
        if((bits&4)!=0)Button(p,2,2,true,ctrl);
        if((bits&8)!=0)Button(p,2,2,false,ctrl);
        if((bits&16)!=0)Button(p,1,4,true,ctrl);
        if((bits&32)!=0)Button(p,1,4,false,ctrl);
        int delta=(short)packet.buttonData*100/120;
        if(!ctrl && (bits&0x400)!=0)send("wheel 0 "+(-delta));
        if(!ctrl && (bits&0x800)!=0)send("wheel "+delta+" 0");
    }
    public void Tick()
    {
        Point point;
        if(Win.GetCursorPos(out point)){
            if(point!=last || loops%4==0)OnPanel=ShellPanel(point);
            if(point!=last)send(Position("move",point,-1,false));
        }
        target.UpdateArea(Screen,Ball,!OnPanel && Win.GetAsyncKeyState(17)>=0);
        if(++loops%5==0) {
            var info=new Win.CursorState();
            info.size=Marshal.SizeOf(info);
            if(Win.GetCursorInfo(ref info)) {
                bool busy=info.cursor==wait||info.cursor==starting;
                if(busy!=lastBusy){send("busy "+(busy?1:0));lastBusy=busy;}
            }
        }
    }
    public void Suspend() {if(Active)Reset();Active=false;target.Hide();}
    public void Dispose(){surface.RawMouse=null;Subscribe(IntPtr.Zero);target.Dispose();}
}

// The yarn is the sole mouse target. Its shape follows the visible ball and
// thread. Windows chooses the recipient of a drag at the original mouse-down.
internal sealed class YarnTarget : Form
{
    int[] shape;
    Point origin;
    public YarnTarget(){
        AutoScaleMode=AutoScaleMode.None;ShowInTaskbar=false;TopMost=true;
        StartPosition=FormStartPosition.Manual;FormBorderStyle=FormBorderStyle.None;
        BackColor=Color.Black;Opacity=1.0/255;Cursor=Cursors.Default;
    }
    protected override bool ShowWithoutActivation {get{return true;}}
    protected override CreateParams CreateParams {
        get {var p=base.CreateParams;p.ExStyle|=0x08000080;return p;}
    }
    protected override void WndProc(ref Message m) {
        if(m.Msg==0x21){m.Result=(IntPtr)3;return;}
        base.WndProc(ref m);
    }
    internal void UpdateArea(Rectangle screen,int[] ball,bool active)
    {
        if(!active || ball==null || ball.Length<3){if(Visible)Hide();return;}
        if(shape!=ball||origin!=screen.Location){
            shape=ball;origin=screen.Location;
            int radius=Math.Max(2,ball[2]), tail=Math.Max(4,radius/3);
            var bounds=new Rectangle(ball[0]-radius,ball[1]-radius,radius*2,radius*2);
            using(var path=new System.Drawing.Drawing2D.GraphicsPath(System.Drawing.Drawing2D.FillMode.Winding)){
                path.AddEllipse(bounds);
                for(int i=3;i+1<ball.Length;i+=2)
                    path.AddEllipse(ball[i]-tail,ball[i+1]-tail,tail*2,tail*2);
                bounds=Rectangle.Ceiling(path.GetBounds());
                var clip=new Region(path);clip.Translate(-bounds.X,-bounds.Y);
                Region=clip;
            }
            bounds.Offset(origin);Bounds=bounds;
        }
        if(!Visible)Show();
    }
}

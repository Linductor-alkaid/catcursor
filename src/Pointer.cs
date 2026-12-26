using System;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.IO;
using System.IO.MemoryMappedFiles;
using System.Threading;
using System.Runtime.InteropServices;
using System.Windows.Forms;

internal sealed class Pointer : IDisposable
{
    // A second process owns temporary cursor changes. On a stalled
    // renderer or a dead host it restores the original arrow independently.
    readonly MemoryMappedFile map;
    readonly MemoryMappedViewAccessor channel;
    readonly Process guard;
    readonly EventWaitHandle wake;
    const int Capacity=256*1024;
    int last, sequence;
    static string Key(int pid) {return @"Local\CatCursor.Pulse."+pid;}
    public Pointer()
    {
        int pid=Process.GetCurrentProcess().Id;
        wake=new EventWaitHandle(false,EventResetMode.AutoReset,Key(pid)+".wake");
        map=MemoryMappedFile.CreateNew(Key(pid),Capacity+32);
        channel=map.CreateViewAccessor();
        guard=Process.Start(new ProcessStartInfo(Application.ExecutablePath,"--pointer "+pid) {UseShellExecute=false,CreateNoWindow=true});
    }
    public int Applied { get {return channel.ReadInt32(8);} }
    public void Set(int mode) {
        channel.Write(4,Environment.TickCount);
        if(last!=mode) {last=mode;channel.Write(0,mode);wake.Set();}
    }
    // One frame in flight. If the consumer is busy, drop the newer frame.
    public void Frame(byte[] png) {
        if(png.Length>Capacity || channel.ReadInt32(16)!=sequence)return;
        channel.WriteArray(32,png,0,png.Length);
        channel.Write(20,png.Length);
        channel.Write(24,Environment.TickCount);
        Thread.MemoryBarrier();
        channel.Write(12,++sequence);
        if(last==3)wake.Set();
    }
    public void Dispose() {
        Set(-1);
        guard.WaitForExit(900);guard.Dispose();wake.Dispose();
        channel.Dispose();map.Dispose();
    }
    [DllImport("user32.dll")] static extern bool SetSystemCursor(IntPtr h,int id);
    [DllImport("user32.dll")] static extern bool DestroyIcon(IntPtr h);
    [DllImport("user32.dll")] static extern IntPtr CopyImage(IntPtr h,int type,int w,int hgt,int flags);
    [DllImport("user32.dll")] static extern bool SystemParametersInfo(int action,int param,IntPtr data,int flags);
    [StructLayout(LayoutKind.Sequential)]
    struct Info {public int icon,x,y;public IntPtr mask,color;}
    [DllImport("user32.dll")] static extern bool GetIconInfo(IntPtr h,out Info info);
    [DllImport("user32.dll")] static extern IntPtr CreateIconIndirect(ref Info info);
    [DllImport("gdi32.dll")] static extern bool DeleteObject(IntPtr obj);
    const int Arrow=32512,Hand=32649,TextCursor=32513;
    static IntPtr Native(Bitmap img,int x,int y)
    {
        IntPtr icon=img.GetHicon();
        Info data;
        try {if(!GetIconInfo(icon,out data))return IntPtr.Zero;}
        finally {DestroyIcon(icon);}
        data.icon=0;data.x=x;data.y=y;
        try {return CreateIconIndirect(ref data);}
        finally {DeleteObject(data.mask);DeleteObject(data.color);}
    }
    static IntPtr CursorImage(bool dot)
    {
        var size=SystemInformation.CursorSize;
        using(var img=new Bitmap(size.Width,size.Height)){
            int x=img.Width/2,y=img.Height/2;
            using(var g=Graphics.FromImage(img)) {
                g.Clear(Color.Transparent);
                if(dot){
                    g.SmoothingMode=SmoothingMode.AntiAlias;
                    int r=Math.Max(3,img.Width/10);
                    g.FillEllipse(Brushes.Black,x-r,y-r,2*r,2*r);
                    g.DrawEllipse(Pens.White,x-r,y-r,2*r,2*r);
                }
            }
            return Native(img,x,y);
        }
    }
    static void Restore(ref IntPtr saved,int id)
    {
        if(saved==IntPtr.Zero)return;
        if(!SetSystemCursor(saved,id))SystemParametersInfo(0x57,0,IntPtr.Zero,0);
        saved=IntPtr.Zero;
    }
    static IntPtr Save(int id) {return CopyImage(Win.LoadCursor(IntPtr.Zero,id),2,0,0,0);}
    static bool Apply(IntPtr image,int id) {return image!=IntPtr.Zero && SetSystemCursor(image,id);}
    public static void Watch(int pid)
    {
        IntPtr saved=IntPtr.Zero,hand=IntPtr.Zero,beam=IntPtr.Zero;
        try {
            using(var owner=Process.GetProcessById(pid))
            using(var shared=MemoryMappedFile.OpenExisting(Key(pid)))
            using(var data=shared.CreateViewAccessor())
            using(var wake=EventWaitHandle.OpenExisting(Key(pid)+".wake")) {
                int applied=0,seen=0;
                while(!owner.HasExited){
                    wake.WaitOne(100);
                    int mode=data.ReadInt32(0), now=Environment.TickCount;
                    if(mode<0)break;
                    if(unchecked(now-data.ReadInt32(4))>1800)mode=0;
                    int next=data.ReadInt32(12);
                    if(mode==3 && (next==0 || unchecked(now-data.ReadInt32(24))>350))mode=0;
                    if(mode==applied && (mode!=3 || next==seen)){
                        if(mode!=3)data.Write(16,next);
                        continue;
                    }
                    if(mode!=3){Restore(ref hand,Hand);Restore(ref beam,TextCursor);}
                    if(mode==0) Restore(ref saved,Arrow);
                    else {
                        if(saved==IntPtr.Zero)saved=Save(Arrow);
                        if(saved==IntPtr.Zero)break;
                        if(mode==3){
                            if(hand==IntPtr.Zero)hand=Save(Hand);
                            if(beam==IntPtr.Zero)beam=Save(TextCursor);
                            int length=data.ReadInt32(20);
                            if(length<=0||length>Capacity)break;
                            byte[] png=new byte[length];
                            data.ReadArray(32,png,0,length);
                            using(var stream=new MemoryStream(png))
                            using(var image=new Bitmap(stream)){
                                int x=image.Width/2,y=image.Height*3/4;
                                if(!Apply(Native(image,x,y),Arrow))break;
                                if(hand!=IntPtr.Zero && !Apply(Native(image,x,y),Hand))break;
                                if(beam!=IntPtr.Zero && !Apply(Native(image,x,y),TextCursor))break;
                            }
                            seen=next;
                        } else if(!Apply(CursorImage(mode==2),Arrow))break;
                    }
                    applied=mode;data.Write(8,mode);
                    data.Write(16,next);
                }
            }
        } catch(Exception ex){Program.Log(ex.Message);}
        finally{Restore(ref beam,TextCursor);Restore(ref hand,Hand);Restore(ref saved,Arrow);}
    }
}

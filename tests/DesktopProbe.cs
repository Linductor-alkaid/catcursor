using System;
using System.Diagnostics;
using System.Drawing;
using System.Runtime.InteropServices;
using System.Text;
using System.Windows.Forms;

// Read-only diagnostic. No input injection or reading icon names.
static class DesktopProbe {
    [DllImport("user32.dll")] static extern IntPtr GetTopWindow(IntPtr parent);
    [DllImport("user32.dll")] static extern IntPtr GetWindow(IntPtr h, int cmd);
    [DllImport("user32.dll")] static extern IntPtr GetAncestor(IntPtr h, int flags);
    [DllImport("user32.dll")] static extern bool IsWindowEnabled(IntPtr h);
    [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
    [DllImport("user32.dll")] static extern int GetWindowLong(IntPtr h,int key);
    [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr h,out Rect r);
    [DllImport("user32.dll")] static extern int GetWindowThreadProcessId(IntPtr h,out int pid);
    [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern int GetClassName(IntPtr h,StringBuilder s,int n);
    [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern IntPtr FindWindowEx(IntPtr p,IntPtr after,string cls,string title);
    [StructLayout(LayoutKind.Sequential)] struct Rect {public int x,y,r,b;}
    static string Class(IntPtr h){var s=new StringBuilder(140);GetClassName(h,s,140);return s.ToString();}
    static string Name(IntPtr h){
        int pid;GetWindowThreadProcessId(h,out pid);
        try {using(var proc=Process.GetProcessById(pid))return proc.ProcessName;}catch{return "?";}
    }
    static int Main(string[] args){
        Win.SetProcessDpiAwarenessContext(new IntPtr(-4));
        var icons=new System.Collections.Generic.HashSet<IntPtr>();
        var targets=new System.Collections.Generic.List<IntPtr>();
        int blocked=0,desktop=0;
        for(var w=GetTopWindow(IntPtr.Zero);w!=IntPtr.Zero;w=GetWindow(w,2)){
            if(!IsWindowVisible(w))continue;
            var cls=Class(w);
            if(cls=="WorkerW"||cls=="Progman"){
                var view=FindWindowEx(w,IntPtr.Zero,"SHELLDLL_DefView",null);
                if(view==IntPtr.Zero)continue;
                var list=FindWindowEx(view,IntPtr.Zero,"SysListView32",null);
                if(list!=IntPtr.Zero&&IsWindowVisible(list)&&IsWindowEnabled(list))icons.Add(list);
            }
            if(!cls.StartsWith("WindowsForms10.")||Name(w)!="CatCursor")continue;
            Rect r;GetWindowRect(w,out r);
            if(IsWindowEnabled(w)){
                var center=new Point(r.x+(r.r-r.x)/4,r.y+(r.b-r.y)*2/5);
                if(Win.WindowFromPoint(center)==w&&Screen.FromPoint(center).WorkingArea.Contains(center)){
                    targets.Add(w);
                    Console.WriteLine("Yarn target hit within working area "+center);
                }
            }else if((GetWindowLong(w,-20)&0x28)!=0x28)blocked++;
        }
        foreach(var screen in Screen.AllScreens){
            var rect=screen.WorkingArea;
            int count=0;
            for(int x=rect.Left+16;x<rect.Right;x+=56)for(int y=rect.Top+16;y<rect.Bottom;y+=56){
                var hit=Win.WindowFromPoint(new Point(x,y));
                if(icons.Contains(hit)){count++;continue;}
                var root=GetAncestor(hit,2);
                if(root==IntPtr.Zero||targets.Contains(root))continue;
                Rect r; GetWindowRect(root,out r);
                var full=Rectangle.FromLTRB(r.x,r.y,r.r,r.b)==SystemInformation.VirtualScreen;
                if(full && (GetWindowLong(root,-20)&0x08080080)==0x08080080 &&
                    (Name(root)=="msedgewebview2"||Name(root)=="CatCursor"))blocked++;
            }
            Console.WriteLine("Work area "+rect+" Explorer desktop hits="+count);
            desktop+=count;
        }
        Console.WriteLine("Total desktop hits="+desktop+" blocked="+blocked+" ball targets="+targets.Count);
        if(blocked!=0 || (Array.IndexOf(args,"--yarn")>=0 && targets.Count!=1))return 1;
        // All desktop pixels may be covered by ordinary apps.
        return desktop>0?0:2;
    }
}

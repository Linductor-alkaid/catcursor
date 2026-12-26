using System;
using System.Drawing;
using System.Runtime.InteropServices;
using System.Threading;
using System.IO;

internal static class Program {
    public static void Log(string s){Console.WriteLine(s);}
    [StructLayout(LayoutKind.Sequential)]
    struct Info {public int icon,x,y;public IntPtr mask,color;}
    [DllImport("user32.dll")] static extern bool GetIconInfo(IntPtr h,out Info info);
    [DllImport("gdi32.dll")] static extern bool DeleteObject(IntPtr obj);
    [DllImport("user32.dll")] static extern bool SystemParametersInfo(int action,int param,IntPtr data,int flags);
    static string Inspect(int id) {
        Info info;
        if(!GetIconInfo(Win.LoadCursor(IntPtr.Zero,id),out info))throw new Exception("GetIconInfo");
        try {
            using(var bmp=Image.FromHbitmap(info.mask))
                return bmp.Width+"x"+bmp.Height+"@"+info.x+","+info.y;
        } finally { DeleteObject(info.mask);DeleteObject(info.color); }
    }
    [STAThread] static void Main(string[] args) {
        if(args.Length>0){ Pointer.Watch(int.Parse(args[1]));return; }
        // Start from the active Windows scheme. Don't run alongside a live cursor app.
        if(!SystemParametersInfo(0x57,0,IntPtr.Zero,0))throw new Exception("Cannot reload cursor scheme");
        int[] ids={32512,32649,32513};
        string before=Inspect(ids[0])+" "+Inspect(ids[1])+" "+Inspect(ids[2]);
        Console.WriteLine("Before "+before);
        using(var p=new Pointer())
        using(var img=new Bitmap(224,224))
        using(var src=new Bitmap("test-output/intro.png"))
        using(var data=new MemoryStream()){
            using(var g=Graphics.FromImage(img))g.DrawImage(src,new Rectangle(0,0,200,200),new Rectangle(280,110,460,460),GraphicsUnit.Pixel);
            img.Save(data,System.Drawing.Imaging.ImageFormat.Png);
            p.Frame(data.ToArray());p.Set(3);
            Thread.Sleep(230);
            Console.WriteLine("Live "+p.Applied+" "+Inspect(ids[0])+" "+Inspect(ids[1])+" "+Inspect(ids[2]));
            Thread.Sleep(520);
            Console.WriteLine("Stale "+p.Applied+" "+Inspect(ids[0])+" "+Inspect(ids[1])+" "+Inspect(ids[2]));
            p.Frame(data.ToArray());
            Thread.Sleep(120);
            Console.WriteLine("Live "+p.Applied+" "+Inspect(ids[0])+" "+Inspect(ids[1])+" "+Inspect(ids[2]));
        }
        string after=Inspect(ids[0])+" "+Inspect(ids[1])+" "+Inspect(ids[2]);
        Console.WriteLine("After "+after);
        if(after!=before)throw new Exception("Cursor not restored");
    }
}

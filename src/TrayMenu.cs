using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Runtime.InteropServices;
using System.Windows.Forms;
using Microsoft.Win32;

// Keep native menu navigation, submenus, focus dismissal and accessibility.
// Only the layout and painting of the entries are custom.
internal sealed class TrayMenu : ContextMenuStrip
{
    [DllImport("user32.dll")] static extern uint GetDpiForWindow(IntPtr hwnd);
    [DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr hwnd,int key,ref int value,int size);
    readonly bool root;
    float zoom=1;
    bool dark;
    static Color Hex(int value){return Color.FromArgb(unchecked((int)0xff000000)|value);}
    Color TextColor {get{return Hex(dark?0xf7f6f2:0x262622);}}
    Color Muted {get{return Hex(dark?0xbcbcb7:0x73736f);}}
    Color Line {get{return Hex(dark?0x494946:0xe6e6e2);}}
    Color Hover {get{return Hex(dark?0x46433a:0xfff1ce);}}
    Color Accent {get{return Hex(0xf3bd45);}}
    Color Danger {get{return Hex(dark?0xff9c90:0xbb4638);}}
    int Px(float v){return (int)Math.Round(v*zoom);}
    internal TrayMenu(bool main)
    {
        root=main;
        ShowImageMargin=false;ShowCheckMargin=false;ShowItemToolTips=false;
        AutoSize=false;DropShadowEnabled=true;
        LayoutStyle=ToolStripLayoutStyle.Flow;
        var flow=(FlowLayoutSettings)LayoutSettings;
        flow.FlowDirection=FlowDirection.TopDown;flow.WrapContents=false;
        Renderer=new Background();
        Opening+=delegate{Fit();};
    }
    class Background : ToolStripRenderer {
        protected override void OnRenderToolStripBackground(ToolStripRenderEventArgs e) {
            e.Graphics.Clear(e.ToolStrip.BackColor);
        }
        protected override void OnRenderToolStripBorder(ToolStripRenderEventArgs e) {}
    }
    protected override void OnOpened(EventArgs e) {
        base.OnOpened(e);
        int round=2,attr=dark?1:0;
        DwmSetWindowAttribute(Handle,33,ref round,4);
        DwmSetWindowAttribute(Handle,20,ref attr,4);
    }
    internal void Fit() {
        dark=Convert.ToInt32(Registry.GetValue(@"HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Themes\Personalize","AppsUseLightTheme",1))==0;
        BackColor=Hex(dark?0x282826:0xfdfdfb);
        uint dpi=96;
        try {dpi=GetDpiForWindow(Handle);}catch(EntryPointNotFoundException){}
        float full=14;
        foreach(Row r in Items)full+=r.HeightUnits;
        zoom=Math.Min(Math.Max(dpi,96)/96f,(Screen.FromPoint(Cursor.Position).WorkingArea.Height-22)/full);
        int width=Px(root?278:204);
        SuspendLayout();
        Padding=Padding.Empty;
        int height=0;
        int pad=Px(7);
        foreach(Row r in Items){
            r.Margin=new Padding(pad,r==Items[0]?pad:0,pad,r==Items[Items.Count-1]?pad:0);
            r.Size=new Size(width-2*pad,Px(r.HeightUnits));
            height+=r.Height+r.Margin.Vertical;
            if(r.State!=null)r.Checked=r.State();
            if(r.Caption!=null)r.Text=r.Caption();
        }
        Size=new Size(width,height);
        ResumeLayout(true);
    }
    internal Row Entry(string text,string symbol,Action action) {
        var row=new Row(this,text,symbol);
        if(action!=null)row.Click+=delegate{action();};
        Items.Add(row);return row;
    }
    internal TrayMenu Group(string title,string symbol,Func<string> hint) {
        var item=Entry(title,symbol,null);
        item.Hint=hint;
        var child=new TrayMenu(false);
        item.DropDown=child;
        return child;
    }
    internal void Divide(){Entry("","rule",null);}
    static void Pill(Graphics g,Color color,float x,float y,float w,float h,float radius) {
        float d=radius*2;
        using(var p=new GraphicsPath())
        using(var b=new SolidBrush(color)) {
            p.AddArc(x,y,d,d,180,90);p.AddArc(x+w-d,y,d,d,270,90);
            p.AddArc(x+w-d,y+h-d,d,d,0,90);p.AddArc(x,y+h-d,d,d,90,90);
            p.CloseFigure();g.FillPath(b,p);
        }
    }
    internal sealed class Row : ToolStripMenuItem
    {
        readonly TrayMenu menu;
        internal string Symbol;
        internal Func<bool> State;
        internal Func<string> Hint,Caption;
        internal Func<Image> Avatar;
        internal bool Switch;
        internal int HeightUnits {get{return Symbol=="brand"?56:Symbol=="rule"?13:menu.root?38:36;}}
        public override bool CanSelect {get{return Symbol!="rule"&&Symbol!="brand";}}
        internal Row(TrayMenu owner,string label,string symbol):base(label) {
            menu=owner;Symbol=symbol;AutoSize=false;
            Margin=Padding.Empty;Padding=Padding.Empty;
            if(symbol=="rule")AccessibleRole=AccessibleRole.Separator;
            if(symbol=="brand")AccessibleRole=AccessibleRole.StaticText;
        }
        void Label(Graphics g,string text,int x,int right,float size,Color color,bool alignRight=false,bool bold=false)
        {
            int start=menu.Px(x),end=Width-menu.Px(right);
            using(var font=new Font(bold?"Segoe UI":"Microsoft YaHei UI",size*menu.zoom,bold?FontStyle.Bold:FontStyle.Regular,GraphicsUnit.Pixel))
            TextRenderer.DrawText(g,text,font,new Rectangle(start,0,Math.Max(0,end-start),Height),color,
                TextFormatFlags.NoPrefix|TextFormatFlags.NoPadding|TextFormatFlags.VerticalCenter|
                TextFormatFlags.SingleLine|TextFormatFlags.EndEllipsis|(alignRight?TextFormatFlags.Right:TextFormatFlags.Left));
        }
        protected override void OnPaint(PaintEventArgs e)
        {
            var g=e.Graphics;
            g.SmoothingMode=SmoothingMode.AntiAlias;
            g.InterpolationMode=InterpolationMode.HighQualityBicubic;
            int mid=Height/2;
            float z=menu.zoom;
            var ink=Symbol=="quit"?menu.Danger:menu.TextColor;
            if(Symbol=="rule"){
                using(var pen=new Pen(menu.Line))g.DrawLine(pen,menu.Px(11),mid,Width-menu.Px(11),mid);
                return;
            }
            if(Symbol=="brand"){
                var avatar=Avatar==null?null:Avatar();
                Pill(g,Hex(0xffe7a4),10*z,mid-20*z,40*z,40*z,20*z);
                if(avatar!=null)g.DrawImage(avatar,11*z,mid-19*z,38*z,38*z);
                Label(g,"Cat Cursor",61,69,17,ink,false,true);
                bool running=State==null||State();
                var status=running?Hex(menu.dark?0x9de1b6:0x287a50):menu.Muted;
                Pill(g,running?Hex(menu.dark?0x263e34:0xe7f5ec):menu.Line,Width-73*z,mid-12*z,64*z,24*z,12*z);
                using(var b=new SolidBrush(status))g.FillEllipse(b,Width-64*z,mid-3*z,6*z,6*z);
                Label(g,running?"运行中":"已暂停",0,17,12,status,true);
                return;
            }
            if(Selected||Pressed)Pill(g,Symbol=="quit"?Hex(menu.dark?0x482f2d:0xfcece9):menu.Hover,0,0,Width-1,Height-1,8*z);
            var state=g.Save();
            g.TranslateTransform(0,mid);g.ScaleTransform(z,z);
            var pic=Avatar==null?null:Avatar();
            if(pic!=null)g.DrawImage(pic,9,-13,26,26);
            else if(Symbol!=""){
                var icon=g.Save();
                g.TranslateTransform(21,0);
                DrawIcon(g,Symbol,ink);g.Restore(icon);
            }
            float edge=Width/z;
            if(Switch) {
                Pill(g,Checked?menu.Accent:Hex(menu.dark?0x61615f:0xcccdc9),edge-46,-9,34,18,9);
                g.FillEllipse(Brushes.White,edge-(Checked?28:44),-7,14,14);
            } else if(HasDropDownItems) {
                using(var pen=Stroke(menu.Muted,1.6f))g.DrawLines(pen,new[]{new PointF(edge-19,-4),new PointF(edge-15,0),new PointF(edge-19,4)});
            } else if(Checked) {
                using(var pen=Stroke(Hex(menu.dark?0xffc858:0x996006),2))
                    g.DrawLines(pen,new[]{new PointF(edge-26,0),new PointF(edge-22,4),new PointF(edge-15,-4)});
            }
            g.Restore(state);
            Label(g,Text,(Symbol==""&&pic==null)?15:41,31,14,ink);
            if(Hint!=null)Label(g,Hint(),105,HasDropDownItems?32:13,12.5f,menu.Muted,true);
        }
        static Pen Stroke(Color color,float width){
            return new Pen(color,width){StartCap=LineCap.Round,EndCap=LineCap.Round,LineJoin=LineJoin.Round};
        }
        static void DrawIcon(Graphics g,string symbol,Color ink)
        {
            using(var p=Stroke(ink,1.6f)) {
                switch(symbol){
                    case "pet":
                        g.DrawLines(p,new[]{new Point(-8,0),new Point(-7,-7),new Point(-3,-4),new Point(3,-4),new Point(7,-7),new Point(8,0)});
                        g.DrawBezier(p,8,0,9,10,-9,10,-8,0);
                        g.DrawLine(p,-3,0,-3,1);g.DrawLine(p,3,0,3,1);break;
                    case "size":
                        for(int i=0;i<4;i++){g.DrawLine(p,-7,-3,-7,-7);g.DrawLine(p,-7,-7,-3,-7);g.RotateTransform(90);}
                        g.DrawLine(p,-2,0,2,0);g.DrawLine(p,0,-2,0,2);break;
                    case "cursor":
                        g.DrawPolygon(p,new[]{new Point(-6,-8),new Point(7,-2),new Point(2,0),new Point(6,6),new Point(3,8),new Point(-1,2),new Point(-4,6)});break;
                    case "sound":
                        g.DrawPolygon(p,new[]{new Point(-8,-3),new Point(-5,-3),new Point(0,-7),new Point(0,7),new Point(-5,3),new Point(-8,3)});
                        g.DrawArc(p,-3,-4,8,8,-40,80);g.DrawArc(p,-7,-8,16,16,-40,80);break;
                    case "yarn":
                        g.DrawEllipse(p,-8,-7,13,13);g.DrawArc(p,-15,-8,15,15,-50,100);
                        g.DrawArc(p,-11,-8,15,15,-50,100);g.DrawBezier(p,-1,6,3,8,6,2,8,6);break;
                    case "reset":
                        g.DrawArc(p,-7,-7,14,14,180,295);g.DrawLines(p,new[]{new Point(-8,-5),new Point(-7,0),new Point(-2,-1)});break;
                    case "play":
                        g.DrawEllipse(p,-8,-8,16,16);g.DrawPolygon(p,new[]{new Point(-2,-3),new Point(3,0),new Point(-2,3)});break;
                    case "grid":for(int i=0;i<4;i++)g.DrawRectangle(p,-7+i%2*9,-7+i/2*9,5,5);break;
                    case "pause":g.DrawRectangle(p,-6,-6,3,12);g.DrawRectangle(p,3,-6,3,12);break;
                    case "quit":g.DrawArc(p,-7,-7,14,14,-55,290);g.DrawLine(p,0,-8,0,0);break;
                }
            }
        }
    }
}

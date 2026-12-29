using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Linq;
using System.Threading.Tasks;
using System.Windows.Forms;
using Microsoft.Web.WebView2.Core;

internal sealed class Program : ApplicationContext
{
    const string Signals=@"Local\CatCursorXi.Controls.";
    readonly Dictionary<string,System.Threading.EventWaitHandle> signals=new Dictionary<string,System.Threading.EventWaitHandle>();
    static int Control(string command) {
        try {
            using(var flag=System.Threading.EventWaitHandle.OpenExisting(Signals+command)){
                if(command=="active")return flag.WaitOne(0)?0:2;
                flag.Set();return 0;
            }
        } catch(System.Threading.WaitHandleCannotBeOpenedException){return 1;}
    }
    static readonly string Data=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"CatCursorXi");
    static readonly string Root=AppDomain.CurrentDomain.BaseDirectory;
    static readonly string Config=Path.Combine(Data,"settings.txt");
    static readonly string Site="https://catcursor.local/index.html";
    static readonly string[] Coats={"black","orange","dog","pug","dachshund","hamster","rabbit"};
    static readonly string[] Names={"黑猫","橘色虎斑猫","棕色小狗","巴哥犬","腊肠犬","金丝熊","灰兔"};
    static readonly string[] Actions={"move","left","right","both","drag","load","scroll","meow","gentle","hard","rest"};
    static readonly string[] Labels={"走动","左爪","右爪","双爪","拖毛线球","加载","翻滚","叫一声","轻摇 · 打呼噜","猛摇 · 转晕","趴下休息"};
    readonly Surface surface=new Surface();
    readonly Timer timer=new Timer {Interval=12};
    readonly Volume volume=new Volume();
    readonly Icon icon=Icon.ExtractAssociatedIcon(Application.ExecutablePath);
    NotifyIcon tray;
    readonly Dictionary<string,Bitmap> badges=new Dictionary<string,Bitmap>();
    CoreWebView2Environment env;
    CoreWebView2CompositionController layer;
    CoreWebView2Controller viewer;
    Form preview;
    Input input;
    Pointer pointer;
    string coat="black";
    int scale=100, cursorMode=1;
    bool sound=true,yarn=true,paused,shown,online,attached,menuOpen,hotkey,disposed;
    int alive,frames;
    uint browserPid;
    bool nativePanel,precision;
    readonly bool test;

    readonly string testDir=Path.Combine(Root,"..","test-output");
    Form backdrop;
    void CheckCompositing() {
        if(Win.WindowFromPoint(new Point(110,120))!=backdrop.Handle)throw new Exception("Test card occluded");
        using(var card=new Bitmap(960,600)){
            using(var g=Graphics.FromImage(card))g.CopyFromScreen(50,70,0,0,card.Size,CopyPixelOperation.SourceCopy);
            int bg=card.GetPixel(60,50).ToArgb(),ink=0,white=0;
            for(int y=80;y<510;y+=4)for(int x=260;x<740;x+=4) {
                var pixel=card.GetPixel(x,y);
                if(pixel.R<20 && pixel.G<20 && pixel.B<20)ink++;
                if(pixel.R>235 && pixel.G>235 && pixel.B>235)white++;
            }
            File.WriteAllText(Path.Combine(testDir,"composite.txt"),bg.ToString("X")+" ink="+ink+" white="+white);
            if(bg!=backdrop.BackColor.ToArgb()||ink<100||white<25)throw new Exception("Check desktop composition");
        }
    }
    internal static void Log(string s) {
        try {File.AppendAllText(Path.Combine(Data,"errors.log"),DateTime.Now+" "+s+Environment.NewLine);} catch{}
    }
    [STAThread]
    static void Main(string[] args)
    {
        Directory.CreateDirectory(Data);
        try {Win.SetProcessDpiAwarenessContext(new IntPtr(-4));}catch(EntryPointNotFoundException){}
        if(args.Length==2 && args[0]=="--pointer") {Pointer.Watch(int.Parse(args[1]));return;}
        if(args.Length==1 && new[]{"--exit","--toggle","--active","--recall"}.Contains(args[0])) {
            Environment.ExitCode=Control(args[0].Substring(2));return;
        }
        bool check=args.Contains("--test");
        bool first;
        using(var gate=new System.Threading.Mutex(true,@"Local\CatCursorXi"+(check?".test":""),out first)){
            if(!first){if(!check)Control("show");return;}
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            try {
                var app=new Program(check);
                Application.ThreadException+=(sender,e)=>app.Fail(e.Exception);
                Application.Run(app);
            } catch(Exception ex) {
                Log(ex.ToString()); Environment.ExitCode=1;
                if(!check)MessageBox.Show(ex.Message,"Cat Cursor");
            }
        }
    }
    Program(bool check)
    {
        test=check;
        if(test){
            sound=false;cursorMode=0;Directory.CreateDirectory(testDir);
            File.WriteAllText(Path.Combine(testDir,"nav.txt"),"");
            File.Delete(Path.Combine(testDir,"failure.txt"));
            File.Delete(Path.Combine(testDir,"complete.txt"));
        }
        else LoadSettings();
        if(test) {
            backdrop=new Form{Text="Cat Cursor · Test Card",FormBorderStyle=FormBorderStyle.None,StartPosition=FormStartPosition.Manual,Bounds=new Rectangle(40,60,1050,670),BackColor=Color.FromArgb(190,213,219)};
            backdrop.Show();
        }
        surface.Attach();
        surface.Show();
        Win.EnableWindow(surface.Handle,false);
        surface.Toggle=Toggle;
        surface.Resized=Resize;
        surface.Resumed=ScheduleResync;
        Resize();
        if(!test) {
            foreach(string name in new[]{"exit","toggle","show","active","recall"})
                signals[name]=new System.Threading.EventWaitHandle(false,name=="active"?System.Threading.EventResetMode.ManualReset:System.Threading.EventResetMode.AutoReset,Signals+name);
            tray=new NotifyIcon{Icon=icon,Text="Cat Cursor · 右键设置，双击预览",Visible=true};
            tray.DoubleClick+=delegate{Open("#play");};
            tray.ContextMenuStrip=Menu();
            hotkey=Win.RegisterHotKey(surface.Handle,1,0x4003,0x77);
        }
        surface.BeginInvoke(new Action(Start));
    }
    void LoadSettings() {
        if(!File.Exists(Config))return;
        string[] p=File.ReadAllLines(Config);
        if(p.Length!=5)return;
        if(Coats.Contains(p[0]))coat=p[0];
        sound=p[1]=="1";yarn=p[2]=="1";
        int n;
        if(int.TryParse(p[3],out n)&&n>=50&&n<=200)scale=n;
        if(int.TryParse(p[4],out n)&&n>=0&&n<=2)cursorMode=n;
    }
    void Save() {
        if(!test)File.WriteAllLines(Config,new[]{coat,sound?"1":"0",yarn?"1":"0",scale.ToString(),cursorMode.ToString()});
    }
    string Settings {get{return "settings "+coat+" "+(sound?1:0);}}
    void Sync(){
        Save();Send(Settings);
        if(viewer!=null)viewer.CoreWebView2.PostWebMessageAsString(Settings);
    }
    void Send(string command)
    {
        if(online && !disposed)layer.CoreWebView2.PostWebMessageAsString(command);
    }
    async void Start()
    {
        try {
            var opts=new CoreWebView2EnvironmentOptions("--autoplay-policy=no-user-gesture-required");
            env=await CoreWebView2Environment.CreateAsync(null,Path.Combine(Data,test?"TestView":"WebView"),opts);
            if(disposed)return;
            layer=await env.CreateCoreWebView2CompositionControllerAsync(surface.Handle);
            layer.DefaultBackgroundColor=Color.Transparent;
            // Own the rasterization scale explicitly: in composition hosting
            // WebView2 does not follow monitor DPI changes reliably by itself.
            // Scale, bounds mode and bounds are kept in one place (SyncOverlay)
            // and re-asserted after DPI/display changes and resume from standby
            // or lock, so CSS pixels, pointer coordinates and the composed
            // pixels always share the same space.
            layer.BoundsMode=CoreWebView2BoundsMode.UseRawPixels;
            layer.ShouldDetectMonitorScaleChanges=false;
            layer.RasterizationScale=Win.Scale(surface.Handle);
            layer.Bounds=surface.ClientRectangle;
            layer.RootVisualTarget=surface.Visual;
            layer.IsVisible=true;
            surface.Commit();
            browserPid=layer.CoreWebView2.BrowserProcessId;
            Win.MaintainOverlay(surface.Handle,browserPid,surface.Bounds);
            Configure(layer.CoreWebView2,true);
            if(!test){
                input=new Input(Send,surface){Screen=surface.Bounds};
                pointer=new Pointer();
            }
            timer.Tick+=Tick;timer.Start();
            layer.CoreWebView2.Navigate(Site+"?desktop"+(test?"&test":""));
            await Task.Delay(15000);
            if(!disposed&&!online)throw new TimeoutException("动画加载超时，请检查 WebView2 运行环境。");
        } catch(Exception ex){Fail(ex);}
    }
    void Configure(CoreWebView2 web,bool desktop)
    {
        web.SetVirtualHostNameToFolderMapping("catcursor.local",Path.Combine(Root,"web"),CoreWebView2HostResourceAccessKind.DenyCors);
        web.Settings.AreDefaultContextMenusEnabled=false;
        web.Settings.AreDevToolsEnabled=false;
        web.Settings.AreBrowserAcceleratorKeysEnabled=false;
        web.Settings.IsZoomControlEnabled=false;
        web.Settings.IsPinchZoomEnabled=false;
        web.Settings.IsStatusBarEnabled=false;
        web.Settings.AreHostObjectsAllowed=false;
        if(test)web.NavigationCompleted+=(source,e)=>File.AppendAllText(Path.Combine(testDir,"nav.txt"),web.Source+" "+e.IsSuccess+" "+e.WebErrorStatus+Environment.NewLine);
        web.NavigationStarting+=(sender,e)=>{if(!e.Uri.StartsWith(Site,StringComparison.Ordinal))e.Cancel=true;};
        web.NewWindowRequested+=(sender,e)=>{
            e.Handled=true;
            if(!desktop&&e.Uri=="https://x.com/bitan_builds")Process.Start(new ProcessStartInfo(e.Uri){UseShellExecute=true});
        };
        web.ProcessFailed+=(sender,e)=>{
            if(!disposed&&(e.ProcessFailedKind==CoreWebView2ProcessFailedKind.RenderProcessExited||e.ProcessFailedKind==CoreWebView2ProcessFailedKind.BrowserProcessExited))
                Fail(new Exception("WebView2 渲染进程已退出"));
        };
        web.WebMessageReceived+=(sender,e)=>{
            if(disposed||!e.Source.StartsWith(Site,StringComparison.Ordinal))return;
            string message=e.TryGetWebMessageAsString();
            if(message.StartsWith("error ")){Fail(new Exception(message));return;}
            if(message=="ready"){
                if(desktop) {
                    pageDpr=0;pageW=pageH=0;
                    Win.MaintainOverlay(surface.Handle,browserPid,surface.Bounds);
                    online=true;shown=true;alive=Environment.TickCount;
                    Send(Settings); Send("size "+scale);
                    SendWorkAreas();
                    if(yarn)PlaceYarn(false);else Send("yarn 0");
                    if(test)Test();
                    else {input.Reset();RefreshActive();}
                } else web.PostWebMessageAsString(Settings);
                return;
            }
            string[] a=message.Split(' ');
            if(a[0]=="settings"&&!desktop && Coats.Contains(a[1])){
                coat=a[1];sound=a[2]=="1";Save();Send(Settings);
            }
            if(!desktop)return;
            if(a[0]=="alive"){
                alive=Environment.TickCount;pageBeat++;
                if(a.Length>=6)UpdatePageView(a[3],a[4],a[5]);
                if(a[2]=="1"&&!attached){attached=true;if(input!=null)input.Reset();}
            }
            if(a[0]=="badge" && a.Length==3 && Coats.Contains(a[1])){
                using(var stream=new MemoryStream(Convert.FromBase64String(a[2])))
                using(var img=new Bitmap(stream)){
                    if(badges.ContainsKey(a[1]))badges[a[1]].Dispose();
                    badges[a[1]]=new Bitmap(img);
                }
            }
            if(a[0]=="cursor" && pointer!=null && (nativePanel||test)){
                var png=Convert.FromBase64String(a[1]);
                if(test)File.WriteAllBytes(Path.Combine(testDir,"shell.png"),png);
                pointer.Frame(png);
            }
            if(a[0]=="ball"&&input!=null)input.Ball=a[1]=="-"?null:a.Skip(1).Select(int.Parse).ToArray();
        };
    }
    // Physical pixels relative to the virtual surface, including left/top monitors.
    void SendWorkAreas()
    {
        var origin=surface.Location;
        var areas=test?new[]{surface.Bounds}:Screen.AllScreens.Select(s=>s.WorkingArea).ToArray();
        Send("areas "+string.Join(" ",areas.Select(r=>
            (r.Left-origin.X)+" "+(r.Top-origin.Y)+" "+(r.Right-origin.X)+" "+(r.Bottom-origin.Y))));
    }
    void PlaceYarn(bool highlight)
    {
        var work=test?surface.Bounds:Screen.FromPoint(Cursor.Position).WorkingArea;
        int x=work.Left-surface.Left+work.Width*(highlight?50:70)/100;
        int y=work.Top-surface.Top+work.Height*(highlight?50:72)/100;
        if(input!=null)input.Ball=null;
        Send("yarn 1 reset "+x+" "+y+" "+(highlight?1:0));
    }
    void RecallYarn()
    {
        if(paused)Toggle();
        if(PreviewActive())preview.WindowState=FormWindowState.Minimized;
        RefreshActive();
        yarn=true;PlaceYarn(true);Save();
    }
    // Last layout state reported by the page (devicePixelRatio and CSS
    // viewport size). Used to notice when the WebView's compositor and the
    // page disagree after a display/DPI/power transition.
    double pageDpr;
    int pageW,pageH,resyncAt;
    // Forced re-layout bookkeeping: pageBeat counts page heartbeats, syncBeat
    // records the heartbeat a forced re-layout was issued against, and
    // syncFailures counts consecutive attempts that left the overlay out of
    // sync, so a persistent mismatch backs off instead of re-laying out on
    // every watchdog tick.
    int pageBeat,syncBeat,syncFailures,syncWaitUntil;
    bool pendingResync;
    void UpdatePageView(string dpr,string w,string h) {
        double d; int iw,ih;
        if(double.TryParse(dpr,System.Globalization.NumberStyles.Float,System.Globalization.CultureInfo.InvariantCulture,out d))pageDpr=d;
        if(int.TryParse(w,out iw))pageW=iw;
        if(int.TryParse(h,out ih))pageH=ih;
    }
    // Re-apply bounds mode, scale and bounds together. In composition hosting
    // WebView2 does not track monitor scale changes itself, and after a DPI or
    // display change a scale write alone does not make it re-lay out content
    // whose bounds are unchanged (the page keeps stale layout sizes and the
    // visual stays at the old scale). Re-asserting the bounds makes WebView2
    // re-lay out the page with the current scale; forceLayout additionally
    // bounces the height by one pixel so even an equal-rect write is seen as a
    // size change.
    void SyncOverlay(bool forceLayout)
    {
        if(layer==null)return;
        var rect=surface.ClientRectangle;
        double scale=Win.Scale(surface.Handle);
        layer.BoundsMode=CoreWebView2BoundsMode.UseRawPixels;
        bool scaleChanged=Math.Abs(layer.RasterizationScale-scale)>0.0005;
        if(scaleChanged)layer.RasterizationScale=scale;
        layer.Bounds=rect;
        if(forceLayout){
            layer.Bounds=new Rectangle(rect.X,rect.Y,rect.Width,Math.Max(1,rect.Height-1));
            layer.Bounds=rect;
        }
        layer.NotifyParentWindowPositionChanged();
        surface.Commit();
    }
    bool OverlayOutOfSync()
    {
        if(layer==null)return false;
        double scale=Win.Scale(surface.Handle);
        if(Math.Abs(layer.RasterizationScale-scale)>0.001)return true;
        if(pageDpr>0) {
            if(Math.Abs(pageDpr-scale)>0.01)return true;
            var rect=surface.ClientRectangle;
            if(Math.Abs(pageW-rect.Width/scale)>1.5 || Math.Abs(pageH-rect.Height/scale)>1.5)return true;
        }
        return false;
    }
    void ResetSyncBackoff(){syncBeat=0;syncFailures=0;syncWaitUntil=0;}
    void ScheduleResync(){
        resyncAt=Environment.TickCount+800;
        ResetSyncBackoff();
    }
    // Resume from standby or unlock: the display topology may have changed
    // while the process was frozen (even without WM_DISPLAYCHANGE), so re-read
    // the whole virtual desktop through the regular resize path and force a
    // re-layout. If the overlay is hidden (paused or preview active), keep the
    // request until it is shown again.
    void ApplyResync()
    {
        if(!shown){pendingResync=true;return;}
        Resize(true);
    }
    // Keep the overlay in sync with the page. Only a fresh heartbeat can tell
    // whether the previous forced re-layout worked: if the page still reports
    // the same stale layout, re-asserting the bounds every watchdog tick would
    // just bounce them forever. Consecutive failed attempts back off
    // (1s, 2s, 4s, 8s); a matching report, display change or wake resets it.
    void CheckOverlay()
    {
        if(!OverlayOutOfSync()){ResetSyncBackoff();return;}
        if(pageBeat==syncBeat)return; // wait for the next page heartbeat
        if(syncBeat!=0) {
            if(unchecked(Environment.TickCount-syncWaitUntil)<0)return;
            syncFailures++;
            syncWaitUntil=Environment.TickCount+Math.Min(8000,1000<<Math.Min(syncFailures-1,3));
        }
        SyncOverlay(true);
        syncBeat=pageBeat;
    }
    void Resize(){Resize(false);}
    void Resize(bool forceLayout)
    {
        ResetSyncBackoff();
        var rect=test?new Rectangle(40,60,1050,670):SystemInformation.VirtualScreen;
        Win.SetWindowPos(surface.Handle,new IntPtr(-1),rect.Left,rect.Top,rect.Width,rect.Height,0x10);
        SyncOverlay(forceLayout);
        Win.PassThroughProxy(browserPid,surface.Bounds);
        if(input!=null)input.Screen=surface.Bounds;
        if(online)SendWorkAreas();
    }
    void Toggle(){paused=!paused;RefreshActive();}
    bool PreviewActive(){return preview!=null && preview.WindowState!=FormWindowState.Minimized && Win.GetForegroundWindow()==preview.Handle;}
    void RefreshActive()
    {
        if(test||!online||disposed)return;
        bool visible=!paused&&!PreviewActive();
        if(visible!=shown){
            shown=visible;
            input.Suspend();
            layer.IsVisible=shown;surface.Visible=shown;
            if(shown){bool force=pendingResync;pendingResync=false;Resize(force);Send("resume");alive=Environment.TickCount;}
        }
        bool healthy=shown && unchecked(Environment.TickCount-alive)<1600;
        if(healthy&&!menuOpen&&attached) input.Active=true;
        else input.Suspend();
        UpdatePointer();
    }
    void UpdatePointer() {
        bool requested=input.Active && input.OnPanel;
        if(requested!=nativePanel) {
            nativePanel=requested;
            Send(requested?"panel 1":"panel 0");
        }
        bool aim=input.Active&&!nativePanel&&cursorMode==1&&(input.OnDesktop||input.LeftHeld);
        if(aim!=precision){precision=aim;Send(aim?"aim 1":"aim 0");}
        int mode=!input.Active?0:nativePanel?3:cursorMode;
        pointer.Set(mode);
        if(input.Active && surface.Visible && pointer.Applied==mode)signals["active"].Set();
        else signals["active"].Reset();
    }
    void Tick(object sender,EventArgs args)
    {
        if(test||!online||disposed)return;
        if(resyncAt!=0 && unchecked(Environment.TickCount-resyncAt)>=0) {
            resyncAt=0;
            ApplyResync();
        }
        if(shown && frames%60==0) {
            Win.MaintainOverlay(surface.Handle,browserPid,surface.Bounds);
            CheckOverlay();
        }
        else if(shown && frames%6==0)Win.AssertTopmost(surface.Handle,browserPid);
        if(++frames%5==1) {
            if(signals["exit"].WaitOne(0)){ExitThread();return;}
            if(signals["toggle"].WaitOne(0))Toggle();
            if(signals["recall"].WaitOne(0))RecallYarn();
            if(signals["show"].WaitOne(0))Open("#play");
            RefreshActive();
        }
        if(input.Active){
            input.Tick();
            UpdatePointer();
        }
        if(frames%8==0) {
            var change=volume.Read();
            if(input.Active&&change!=null)Send(change);
        }
    }
    Image Badge(string id) {return badges.ContainsKey(id)?badges[id]:null;}
    TrayMenu Menu()
    {
        var menu=new TrayMenu(true);
        var header=menu.Entry("Cat Cursor","brand",null);
        header.Avatar=()=>Badge(coat);header.State=()=>!paused;
        menu.Divide();
        var pets=menu.Group("切换角色","pet",()=>Names[Array.IndexOf(Coats,coat)]);
        for(int i=0;i<Names.Length;i++){
            string id=Coats[i];
            var item=pets.Entry(Names[i],"",()=>{coat=id;Sync();});
            item.State=()=>coat==id;item.Avatar=()=>Badge(id);
        }
        var sizes=menu.Group("宠物大小","size",()=>scale+"%");
        foreach(int value in new[]{50,75,100,125,150,200})
            sizes.Entry(value+"%","",()=>{scale=value;Send("size "+scale);Save();}).State=()=>scale==value;
        string[] styles={"系统箭头","仅显示宠物","定位圆点"};
        var modes=menu.Group("指针样式","cursor",()=>styles[cursorMode]);
        foreach(int value in new[]{1,2,0})
            modes.Entry(styles[value],"",()=>{cursorMode=value;Save();}).State=()=>cursorMode==value;
        menu.Divide();
        var audio=menu.Entry("音效","sound",()=>{sound=!sound;Sync();});
        audio.Switch=true;audio.State=()=>sound;
        var ball=menu.Entry("毛线球","yarn",() =>{
            yarn=!yarn;
            if(yarn)PlaceYarn(false);
            else {if(input!=null)input.Ball=null;Send("yarn 0");}
            Save();
        });
        ball.Switch=true;ball.State=()=>yarn;
        menu.Entry("找回毛线球","reset",RecallYarn);
        menu.Divide();
        var acts=menu.Group("演示动作","play",null);
        for(int i=0;i<Actions.Length;i++){
            string id=Actions[i];
            acts.Entry(Labels[i],"",()=>{
                if(paused)Toggle();
                if(id=="drag"&&!yarn){yarn=true;PlaceYarn(false);Save();}
                Send("action "+id);
            });
        }
        var views=menu.Group("试玩与图鉴","grid",null);
        views.Entry("离线试玩","",()=>Open("#play"));
        views.Entry("动作图鉴","",()=>Open("#sheet"));
        views.Entry("方形视图与骨骼","",()=>Open("#x-mechanism"));
        views.Entry("支持原版 · 打开官网","",()=>{
            try {Process.Start(new ProcessStartInfo("https://cat-cursor-xi.vercel.app/"){UseShellExecute=true});}
            catch(System.ComponentModel.Win32Exception ex){MessageBox.Show(ex.Message,"Cat Cursor");}
        });
        menu.Divide();
        var pause=menu.Entry("暂停跟随","pause",Toggle);
        pause.Hint=()=>hotkey?"Ctrl + Alt + F8":"";
        pause.Caption=()=>paused?"恢复跟随":"暂停跟随";
        menu.Entry("退出并恢复箭头","quit",()=>ExitThread());
        menu.Opening+=delegate{
            pause.Symbol=paused?"play":"pause";
            menuOpen=true;RefreshActive();
        };
        menu.Closed+=delegate{menuOpen=false;Send("syncBall");};
        return menu;
    }
    async void Open(string page)
    {
        try {
            if(env==null)return;
            if(preview!=null) {
                if(preview.WindowState==FormWindowState.Minimized)preview.WindowState=FormWindowState.Normal;
                preview.Activate();
                if(viewer!=null)viewer.CoreWebView2.PostWebMessageAsString("view "+page);
                return;
            }
            var area=Screen.FromPoint(Cursor.Position).WorkingArea;
            var form=preview=new Form {Text="Cat Cursor  ·  非官方桌面复刻",Icon=icon,BackColor=Color.FromArgb(234,234,234),
                StartPosition=FormStartPosition.Manual,MinimumSize=new Size(540,440),
                Size=new Size(Math.Min(area.Width,1320),Math.Min(area.Height,860))};
            form.Location=new Point(area.X+(area.Width-form.Width)/2,area.Y+(area.Height-form.Height)/2);
            form.Resize+=delegate{if(viewer!=null)viewer.Bounds=form.ClientRectangle;};
            form.Activated+=delegate{if(viewer!=null)viewer.MoveFocus(CoreWebView2MoveFocusReason.Programmatic);};
            form.FormClosed+=delegate{
                if(viewer!=null)viewer.Close();
                preview=null;viewer=null;RefreshActive();
            };
            form.Show();
            var web=await env.CreateCoreWebView2ControllerAsync(form.Handle);
            if(form.IsDisposed){web.Close();return;}
            viewer=web;web.Bounds=form.ClientRectangle;
            Configure(web.CoreWebView2,false);web.IsVisible=true;
            web.CoreWebView2.Navigate(Site+(test?"?test":"")+page);
        }catch(Exception ex){Fail(ex);}
    }
    async Task Capture(CoreWebView2 web,string name)
    {
        using(var file=File.Create(Path.Combine(testDir,name+".png")))
            await web.CapturePreviewAsync(CoreWebView2CapturePreviewImageFormat.Png,file);
    }
    void MenuImage(TrayMenu menu,string name)
    {
        using(var image=new Bitmap(menu.Width,menu.Height)){
            menu.DrawToBitmap(image,menu.ClientRectangle);
            image.Save(Path.Combine(testDir,name+".png"),System.Drawing.Imaging.ImageFormat.Png);
        }
    }
    async Task TestShell()
    {
        if(badges.Count!=7)throw new Exception("Missing tray portraits");
        using(var menu=Menu()){
            hotkey=true;
            menu.Show(new Point(180,130));await Task.Delay(240);
            MenuImage(menu,"menu");
            var group=(TrayMenu.Row)menu.Items[2];group.ShowDropDown();await Task.Delay(250);
            MenuImage((TrayMenu)group.DropDown,"pets");menu.Close();
            hotkey=false;
        }
        foreach(var name in new[]{"ShellHost","ShellExperienceHost","StartMenuExperienceHost","SearchHost","SearchApp","SearchUI"})
            if(!Input.PanelProcess(name))throw new Exception("Missed "+name);
        pointer=new Pointer();
        pointer.Set(3);
        Send("panel 1");
        await Task.Delay(700);
        if(pointer.Applied!=3)throw new Exception("Failed to display native shell cursor");
        Send("panel 0");pointer.Set(0);
        await Task.Delay(200);
        if(pointer.Applied!=0)throw new Exception("Failed to restore native cursor");
        pointer.Dispose();pointer=null;
    }
    async void Test()
    {
        try {
            var web=layer.CoreWebView2;
            await Task.Delay(800);
            await Capture(web,"intro");CheckCompositing();
            await Task.Delay(2250);
            if(!attached)throw new Exception("No animation frames after startup");
            if(Win.WindowFromPoint(new Point(surface.Left+200,surface.Top+200))==surface.Handle)
                throw new Exception("Overlay intercepted the hit test");
            Send("move 440 310 -1 0 0");await Task.Delay(600);
            await Capture(web,"desktop");
            await TestShell();
            RecallYarn();
            await Task.Delay(280);
            await Capture(web,"recall");
            if(await web.ExecuteScriptAsync("Math.abs(testApi.ball.center().x*devicePixelRatio-525)<1 && Math.abs(testApi.ball.center().y*devicePixelRatio-335)<1")!="true")
                throw new Exception("Recall center missed the work area");
            var script=File.ReadAllText(Path.Combine(Root,"..","tests","check.js"));
            await web.ExecuteScriptAsync(script);
            for(int i=0;i<260;i++) {
                await Task.Delay(150);
                string status=await web.ExecuteScriptAsync("window.result || null");
                if(status=="null")continue;
                File.WriteAllText(Path.Combine(testDir,"result.json"),status);
                if(!status.Contains("passed"))throw new Exception(status);
                using(var watch=new Pointer()) {
                    foreach(int mode in new[]{2,1,0,2}) {
                        watch.Set(mode);await Task.Delay(375);
                        if(watch.Applied!=mode)throw new Exception("System cursor switch failed: "+mode);
                    }
                    await Task.Delay(1800);
                    if(watch.Applied!=0)throw new Exception("Heartbeat timeout did not restore arrow");
                }
                Open("#sheet");
                for(int n=0;n<60;n++){
                    await Task.Delay(125);
                    if(viewer!=null && await viewer.CoreWebView2.ExecuteScriptAsync("!!window.testApi")=="true")break;
                }
                await Task.Delay(600);
                if(viewer==null)throw new Exception("Viewer not created");
                await Capture(viewer.CoreWebView2,"sheet");
                var check=await viewer.CoreWebView2.ExecuteScriptAsync("document.querySelectorAll('#clips button').length");
                if(check!="16")throw new Exception("Clip count "+check+" "+await viewer.CoreWebView2.ExecuteScriptAsync("location.href+' '+document.documentElement.outerHTML.substring(0,600)"));
                var controls=await viewer.CoreWebView2.ExecuteScriptAsync(@"(()=>{
                    const click=sel=>document.querySelector(sel).click();
                    click('[data-clip=meow]'); click('#next'); click('#bones');
                    click('#dirs button');click('#speed button');
                    const p=window.testApi.state().player;
                    return p.clip==='meow'&&p.frame===1&&!p.on&&p.bones&&p.dir===5&&p.speed===.25;
                })()");
                if(controls!="true")throw new Exception("Invalid player controls "+controls);
                viewer.CoreWebView2.PostWebMessageAsString("view #x-mechanism");
                await Task.Delay(500);
                await Capture(viewer.CoreWebView2,"bones");
                viewer.CoreWebView2.PostWebMessageAsString("view #play");
                await Task.Delay(3000);
                await Capture(viewer.CoreWebView2,"play");
                File.WriteAllText(Path.Combine(testDir,"complete.txt"),"OK "+DateTime.Now);
                ExitThread();return;
            }
            throw new TimeoutException("Test timed out");
        } catch(Exception ex){Fail(ex);}
    }
    void Fail(Exception ex)
    {
        if(disposed)return;
        Environment.ExitCode=1;Log(ex.ToString());
        if(test)File.WriteAllText(Path.Combine(testDir,"failure.txt"),ex.ToString());
        ExitThread();
        if(!test)MessageBox.Show(ex.Message,"Cat Cursor");
    }
    protected override void ExitThreadCore()
    {
        if(disposed)return;
        disposed=true;
        timer.Stop();
        foreach(var flag in signals.Values)flag.Dispose();
        if(input!=null)input.Dispose();
        if(pointer!=null)pointer.Dispose();
        if(hotkey)Win.UnregisterHotKey(surface.Handle,1);
        if(tray!=null){tray.Visible=false;tray.Dispose();}
        foreach(var badge in badges.Values)badge.Dispose();
        volume.Dispose();
        if(preview!=null)preview.Close();
        if(layer!=null){layer.RootVisualTarget=null;layer.Close();}
        surface.Release();surface.Dispose();if(backdrop!=null)backdrop.Dispose();icon.Dispose();
        base.ExitThreadCore();
    }
}

using System;
using System.Runtime.InteropServices;

// Only read the default playback endpoint. No global keyboard hook is needed.
internal sealed class Volume : IDisposable
{
    [ComImport,Guid("BCDE0395-E52F-467C-8E3D-C4579291692E")]
    class Devices {}
    [ComImport,Guid("A95664D2-9614-4F35-A746-DE8DB63617E6"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
    interface Enumerator {
        void EnumAudioEndpoints(int flow,int mask,out IntPtr endpoints);
        void GetDefaultAudioEndpoint(int flow,int role,out Device endpoint);
    }
    [ComImport,Guid("D666063F-1587-4E43-81F1-B948E807363F"),InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
    interface Device { void Activate(ref Guid iid,int context,IntPtr p,out Endpoint endpoint); }
    [ComImport,Guid("5CDF2C82-841E-4546-9722-0CF74078229A"),InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
    interface Endpoint {
        void Register();void Unregister();void ChannelCount();void SetLevel();void SetScalar();void GetLevel();
        void GetMasterVolumeLevelScalar(out float level);
        void SetChannel();void SetChannelScalar();void GetChannel();void GetChannelScalar();void SetMute();
        void GetMute([MarshalAs(UnmanagedType.Bool)]out bool mute);
    }
    Endpoint current;
    int? previous;
    DateTime refresh;
    public string Read()
    {
        try {
            if(DateTime.UtcNow>=refresh) {
                refresh=DateTime.UtcNow.AddSeconds(4);
                Dispose();
                var list=(Enumerator)new Devices();
                Device d=null;
                try {
                    list.GetDefaultAudioEndpoint(0,0,out d);
                    var id=typeof(Endpoint).GUID;
                    d.Activate(ref id,23,IntPtr.Zero,out current);
                } finally {
                    if(d!=null) Marshal.ReleaseComObject(d);
                    Marshal.ReleaseComObject(list);
                }
            }
            if(current==null)return null;
            float value;bool muted;
            current.GetMute(out muted);
            current.GetMasterVolumeLevelScalar(out value);
            int level=muted?-1:(int)Math.Round(value*100);
            int? old=previous;previous=level;
            if(old.HasValue && level!=old.Value) return "volume "+level+" "+(level>old.Value?"1":"0");
        } catch(COMException) {Dispose();}
        return null;
    }
    public void Dispose() {if(current!=null)Marshal.ReleaseComObject(current);current=null;}
}

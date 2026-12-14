using System;
using System.IO;
using System.Text;
using System.Diagnostics;
using System.Threading;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
static class Store {
    delegate bool WindowCallback(IntPtr window,IntPtr data);
    [DllImport("user32.dll")] static extern bool EnumWindows(WindowCallback callback,IntPtr data);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr window,out uint process);
    [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr window);
    [DllImport("user32.dll")] static extern IntPtr GetWindow(IntPtr window,uint command);
    [DllImport("user32.dll")] static extern bool PostMessage(IntPtr window,uint message,IntPtr wParam,IntPtr lParam);
    [DllImport("kernel32.dll",CharSet=CharSet.Unicode,SetLastError=true)] static extern IntPtr LoadLibrary(string path);
    [DllImport("SweepStore.dll",CallingConvention=CallingConvention.Cdecl)] static extern IntPtr sweep_request(byte[] request);
    [DllImport("SweepStore.dll",CallingConvention=CallingConvention.Cdecl)] static extern void sweep_free(IntPtr response);
    static bool loaded;
    public static readonly string Cache=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"Bonnate","TabGroupSweep");
    public static readonly string Root=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"Google","Chrome","User Data");
    public static readonly string Backups=Path.Combine(Cache,"Backups");
    public static string Call(string input){
        if(!loaded){var bytes=Program.Resource("store.dll");string fingerprint;using(var h=SHA256.Create())fingerprint=BitConverter.ToString(h.ComputeHash(bytes)).Replace("-","").Substring(0,16);var dir=Path.Combine(Cache,"engine-"+fingerprint);Directory.CreateDirectory(dir);var dll=Path.Combine(dir,"SweepStore.dll");if(!File.Exists(dll))File.WriteAllBytes(dll,bytes);if(LoadLibrary(dll)==IntPtr.Zero)throw new Exception("engine_load_failed");loaded=true;}
        var result=sweep_request(Encoding.UTF8.GetBytes(input+"\0"));if(result==IntPtr.Zero)throw new Exception("engine_failed");
        try{int length=0;while(Marshal.ReadByte(result,length)!=0){if(++length>64*1024*1024)throw new Exception("engine_response_failed");}var bytes=new byte[length];Marshal.Copy(result,bytes,0,length);return Encoding.UTF8.GetString(bytes);}finally{sweep_free(result);}
    }
    static string ChromePath(){
        foreach(var root in new[]{Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles),Environment.GetFolderPath(Environment.SpecialFolder.ProgramFilesX86),Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData)}){var file=Path.Combine(root,"Google","Chrome","Application","chrome.exe");if(File.Exists(file))return file;}
        throw new Exception("chrome_not_found");
    }
    public static void CloseChrome(string profile){
        // Ask only this data root's Chrome windows to close normally. Keep
        // before-unload prompts; never kill or send synthetic input.
        if(!System.Text.RegularExpressions.Regex.IsMatch(profile,@"^(Default|Profile [0-9]+)$"))throw new Exception("unknown_profile");
        var ids=new System.Collections.Generic.HashSet<int>(ChromePids());
        EnumWindows((window,data)=>{GetWindowThreadProcessId(window,out var id);if(ids.Contains((int)id)&&IsWindowVisible(window)&&GetWindow(window,4)==IntPtr.Zero)PostMessage(window,0x0010,IntPtr.Zero,IntPtr.Zero);return true;},IntPtr.Zero);
        var end=DateTime.UtcNow.AddSeconds(20);
        do{if(ChromePids().Length==0)return;
            Thread.Sleep(250);
        }while(DateTime.UtcNow<end);throw new Exception("chrome_running");
    }
    static int[] ChromePids(){var serializer=new System.Web.Script.Serialization.JavaScriptSerializer();var result=serializer.Deserialize<System.Collections.Generic.Dictionary<string,object>>(Call(serializer.Serialize(new{action="status",root=Root,backups=Backups})));if(!(result["ok"] is bool ok)||!ok)throw new Exception("process_check_failed");var ids=(System.Collections.ArrayList)result["pids"];var output=new int[ids.Count];for(int i=0;i<ids.Count;i++)output[i]=Convert.ToInt32(ids[i]);return output;}
    public static void Reopen(string profile){
        if(!System.Text.RegularExpressions.Regex.IsMatch(profile,@"^(Default|Profile [0-9]+)$"))throw new Exception("unknown_profile");
        Process.Start(new ProcessStartInfo(ChromePath(),"--restore-last-session --profile-directory=\""+profile+"\""){UseShellExecute=true});
    }
}

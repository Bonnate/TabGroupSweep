using System;
using System.IO;
using System.Linq;
using System.Text;
using System.Drawing;
using System.Reflection;
using System.Runtime.CompilerServices;
using System.Windows.Forms;
using System.Threading.Tasks;
using System.Collections.Generic;
using System.Web.Script.Serialization;
using Microsoft.Web.WebView2.Core;
using Microsoft.Web.WebView2.WinForms;
static class Program {
    public static byte[] Resource(string name){using(var s=typeof(Program).Assembly.GetManifestResourceStream(name)!)using(var m=new MemoryStream()){s.CopyTo(m);return m.ToArray();}}
    [STAThread] static void Main(string[] args){
        AppDomain.CurrentDomain.AssemblyResolve+=(_,e)=>{var name=new AssemblyName(e.Name).Name;return name!=null&&name.StartsWith("Microsoft.Web.WebView2.")?Assembly.Load(Resource("sdk."+name+".dll")):null;};
        if(args.Contains("--self-test")){if(!Store.Call("{}").Contains("invalid_request_or_store"))throw new Exception("engine self-test failed");return;}
        if(args.Length==2&&args[0]=="--quit-chrome"){Store.CloseChrome(args[1]);return;}
        if(args.Length==2&&args[0]=="--open-chrome"){Store.Reopen(args[1]);return;}
        if(args.Length==3&&args[0]=="--store-request"){File.WriteAllText(args[2],Store.Call(File.ReadAllText(args[1],Encoding.UTF8)),new UTF8Encoding(false));return;}
        using(var mutex=new System.Threading.Mutex(true,"Local\\Bonnate.TabGroupSweep",out bool first)){if(!first){MessageBox.Show("Tab Group Sweep이 이미 실행 중입니다.");return;}Start();}
    }
    [MethodImpl(MethodImplOptions.NoInlining)] static void Start(){Application.EnableVisualStyles();Application.SetCompatibleTextRenderingDefault(false);Application.Run(new Sweep());}
}
sealed class Request {public bool dark{get;set;} public bool restart{get;set;} public string action{get;set;}="";public string profile{get;set;}="";public string snapshot{get;set;}="";public string backup{get;set;}="";public string[] ids{get;set;}=[];}
class Sweep:Form {
    [System.Runtime.InteropServices.DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr h,int attribute,ref int value,int size);
    void PaintCaption(bool dark){int background=dark?0x111111:0xffffff,foreground=dark?0xf5f5f5:0x141414;DwmSetWindowAttribute(Handle,34,ref background,4);DwmSetWindowAttribute(Handle,35,ref background,4);DwmSetWindowAttribute(Handle,36,ref foreground,4);}
    readonly WebView2 web=new(){Dock=DockStyle.Fill};readonly JavaScriptSerializer json=new(){MaxJsonLength=64*1024*1024};bool busy;
    public Sweep(){Text="Tab Group Sweep";Icon=new Icon(new MemoryStream(Program.Resource("TabGroupSweep.icon.ico")));ClientSize=new Size(620,790);MinimumSize=new Size(560,720);StartPosition=FormStartPosition.CenterScreen;Controls.Add(web);Shown+=async(_,_)=>await Initialize();FormClosing+=(_,e)=>e.Cancel=busy;}
    void Send(object data)=>web.CoreWebView2.PostWebMessageAsJson(json.Serialize(data));
    async Task Initialize(){
        try{
            var ui=Path.Combine(Store.Cache,"ui-2.1.0");Directory.CreateDirectory(ui);foreach(var name in typeof(Program).Assembly.GetManifestResourceNames().Where(n=>n.StartsWith("ui.")))File.WriteAllBytes(Path.Combine(ui,name.Substring(3)),Program.Resource(name));
            var loader=Path.Combine(Store.Cache,"native");Directory.CreateDirectory(loader);File.WriteAllBytes(Path.Combine(loader,"WebView2Loader.dll"),Program.Resource("loader.dll"));CoreWebView2Environment.SetLoaderDllFolderPath(loader);
            var env=await CoreWebView2Environment.CreateAsync(null,Path.Combine(Store.Cache,"WebView2"));await web.EnsureCoreWebView2Async(env);var core=web.CoreWebView2;core.Settings.AreDefaultContextMenusEnabled=false;core.Settings.AreDevToolsEnabled=false;core.Settings.IsStatusBarEnabled=false;
            core.SetVirtualHostNameToFolderMapping("sweep.local",ui,CoreWebView2HostResourceAccessKind.DenyCors);core.NavigationStarting+=(_,e)=>e.Cancel=!e.Uri.StartsWith("https://sweep.local/",StringComparison.Ordinal);core.NewWindowRequested+=(_,e)=>e.Handled=true;
            core.WebMessageReceived+=async(_,e)=>{
                if(!e.Source.StartsWith("https://sweep.local/",StringComparison.Ordinal)||busy)return;Request request;try{request=json.Deserialize<Request>(e.WebMessageAsJson);}catch{return;}
                if(request.action=="theme"){PaintCaption(request.dark);return;}
                if(!new[]{"profiles","scan","preview","delete","backups","restore","reopen"}.Contains(request.action))return;
                busy=true;Send(new{type="busy",phase=request.action=="profiles"?"busy":"closingChrome"});Dictionary<string,object> result;
                try{result=await Task.Run(()=>{
                    if(request.action=="reopen"){Store.Reopen(request.profile);return new Dictionary<string,object>{{"ok",true}};}
                    if(request.action!="profiles")Store.CloseChrome(request.profile);
                    var input=new{action=request.action,root=Store.Root,backups=Store.Backups,profile=request.profile,ids=request.ids,snapshot=request.snapshot,backup=request.backup};
                    var response=json.Deserialize<Dictionary<string,object>>(Store.Call(json.Serialize(input)));
                    if(response.TryGetValue("ok",out var ok)&&ok is bool success&&success&&request.restart&&(request.action=="delete"||request.action=="restore")){try{Store.Reopen(request.profile);response["reopened"]=true;}catch{response["reopenError"]=true;}}
                    return response;
                });}catch(Exception ex){result=new Dictionary<string,object>{{"ok",false},{"error",ex.Message is "chrome_running" or "chrome_not_found"?ex.Message:"operation_failed"}};}
                finally{busy=false;}
                result["type"]="state";result["action"]=request.action;
                if(request.action=="delete")result["operation"]="removeDone";if(request.action=="restore")result["operation"]="restoreDone";if(request.action=="preview")result["operation"]="previewDone";
                Send(result);Activate();
            };
            core.Navigate("https://sweep.local/index.html");
        }catch(Exception){MessageBox.Show(this,"화면 엔진을 시작하지 못했습니다. Microsoft Edge WebView2 런타임을 확인하세요.",Text);Close();}
    }
}

using System;
using System.IO;
using System.Linq;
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
        if(args.Contains("--self-test")){SelfTest();return;}
        using(var mutex=new System.Threading.Mutex(true,"Local\\Bonnate.TabGroupSweep",out bool first)){
            if(!first){MessageBox.Show("Tab Group Sweep이 이미 실행 중입니다.");return;}
            Start();
        }
    }
    static void SelfTest(){var g=new Group("AI",true);Group[] sample=[g,g,new Group("AI",false)];Group.Validate(sample,sample,g);if(Group.Parse("AI 그룹, 닫힘")!=g||Group.Parse("AI group, open")!.Closed||Group.Parse("AI group - Closed")!=g||Group.Parse("AI group - Opened")!.Closed)throw new Exception();if(!ChromeMenu.StandardPrompt(["탭 그룹을 삭제하시겠습니까?","기기에서 그룹이 완전히 삭제됩니다."])||ChromeMenu.StandardPrompt(["탭 그룹을 삭제하시겠습니까?","다른 작업"]))throw new Exception();bool stopped=false;try{Group.Validate(sample,[],g);}catch{stopped=true;}if(!stopped)throw new Exception();}
    [MethodImpl(MethodImplOptions.NoInlining)] static void Start(){Application.EnableVisualStyles();Application.SetCompatibleTextRenderingDefault(false);Application.Run(new Sweep());}
}
sealed class Request {public bool dark{get;set;} public string action{get;set;}="";public string[] names{get;set;}=[];}
class Sweep:Form {
    [System.Runtime.InteropServices.DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr h,int attribute,ref int value,int size);
    void PaintCaption(bool dark){int background=dark?0x111111:0xffffff,foreground=dark?0xf5f5f5:0x141414;DwmSetWindowAttribute(Handle,34,ref background,4);DwmSetWindowAttribute(Handle,35,ref background,4);DwmSetWindowAttribute(Handle,36,ref foreground,4);}
    readonly WebView2 web=new(){Dock=DockStyle.Fill};
    readonly JavaScriptSerializer json=new();
    ChromeMenu? chrome;
    Group[] snapshot=[];
    bool busy;
    public Sweep(){
        Text="Tab Group Sweep";Icon=new Icon(new MemoryStream(Program.Resource("TabGroupSweep.icon.ico")));
        ClientSize=new Size(560,650);MinimumSize=new Size(510,620);StartPosition=FormStartPosition.CenterScreen;
        Controls.Add(web);Shown+=async(_,_)=>await Initialize();FormClosing+=(_,e)=>e.Cancel=busy;
    }
    async Task Initialize(){
        try{
            var cache=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"Bonnate","TabGroupSweep");
            var ui=Path.Combine(cache,"ui-2.0.0");Directory.CreateDirectory(ui);
            foreach(var name in typeof(Program).Assembly.GetManifestResourceNames().Where(n=>n.StartsWith("ui.")))File.WriteAllBytes(Path.Combine(ui,name.Substring(3)),Program.Resource(name));
            var loader=Path.Combine(cache,"native");Directory.CreateDirectory(loader);File.WriteAllBytes(Path.Combine(loader,"WebView2Loader.dll"),Program.Resource("loader.dll"));
            CoreWebView2Environment.SetLoaderDllFolderPath(loader);
            var env=await CoreWebView2Environment.CreateAsync(null,Path.Combine(cache,"WebView2"));
            await web.EnsureCoreWebView2Async(env);
            var core=web.CoreWebView2;core.Settings.AreDefaultContextMenusEnabled=false;core.Settings.AreDevToolsEnabled=false;core.Settings.IsStatusBarEnabled=false;
            core.SetVirtualHostNameToFolderMapping("sweep.local",ui,CoreWebView2HostResourceAccessKind.DenyCors);
            core.NavigationStarting+=(_,e)=>e.Cancel=!e.Uri.StartsWith("https://sweep.local/",StringComparison.Ordinal);
            core.NewWindowRequested+=(_,e)=>e.Handled=true;
            core.WebMessageReceived+=async(_,e)=>{
                if(!e.Source.StartsWith("https://sweep.local/",StringComparison.Ordinal)||busy)return;
                Request request;try{request=json.Deserialize<Request>(e.WebMessageAsJson);}catch{return;}
                if(request.action=="theme"){PaintCaption(request.dark);return;}
                if(request.action is not ("scan" or "preview" or "delete"))return;
                busy=true;core.PostWebMessageAsJson(json.Serialize(new{type="busy"}));
                string? error=null;string? operation=null;int done=0;
                try{
                    await Task.Run(()=>{
                        if(request.action=="scan"){chrome=new ChromeMenu();snapshot=chrome.Scan();return;}
                        if(chrome==null||request.names.Length==0)throw new Exception("목록을 먼저 조회하고 삭제할 그룹을 선택하세요.");
                        var names=new HashSet<string>(request.names);
                        if(!names.All(n=>snapshot.Any(g=>g.Closed&&g.Name==n)))throw new Exception("목록이 변경되었습니다. 다시 조회하세요.");
                        var targets=snapshot.Where(g=>g.Closed&&names.Contains(g.Name)).ToArray();
                        foreach(var group in targets){
                            chrome.Remove(snapshot,group,request.action=="preview");
                            var after=chrome.Scan();var expected=snapshot.ToList();if(request.action=="delete")expected.Remove(group);
                            if(!after.SequenceEqual(expected))throw new Exception("Chrome 확인 창 또는 목록 변경을 확인하고 다시 조회하세요. 완료 "+done);
                            snapshot=after;done++;
                        }
                        operation=request.action=="preview"?"previewDone":"removeDone";
                    });
                }catch(Exception e2){snapshot=[];error=e2.Message;}
                finally{busy=false;core.PostWebMessageAsJson(json.Serialize(new{type="state",groups=snapshot.Where(g=>g.Closed&&!string.IsNullOrWhiteSpace(g.Name)).GroupBy(g=>g.Name).Select(g=>new{name=g.Key,count=g.Count()}).ToArray(),error,operation,count=done}));Activate();}
            };
            core.Navigate("https://sweep.local/index.html");
        }catch(Exception e){MessageBox.Show(this,"화면 엔진을 시작하지 못했습니다. Windows의 Microsoft Edge WebView2 런타임을 확인하세요.\n\n"+e.Message,Text);Close();}
    }
}

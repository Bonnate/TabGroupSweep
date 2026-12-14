using System;
using System.Collections.Generic;
using System.Linq;
using System.Diagnostics;
using System.Runtime.InteropServices;
using System.Threading;
using System.Windows.Automation;
using A = System.Windows.Automation.AutomationElement;
using T = System.Windows.Automation.ControlType;

record Group(string Name, bool Closed)
{
    public static Group? Parse(string text)
    {
        foreach(var suffix in new[]{" 그룹, 닫힘"," 그룹, 열림"," group, closed"," group, open"," group - closed"," group - opened"})
            if(text.EndsWith(suffix,StringComparison.OrdinalIgnoreCase))
                return new(text.Substring(0,text.Length-suffix.Length), suffix.EndsWith("닫힘")||suffix.EndsWith("closed"));
        return null;
    }
    public override string ToString()=>Name;
    public static void Validate(Group[] live, Group[] expected, Group target)
    {
        if(!live.SequenceEqual(expected) || !target.Closed || string.IsNullOrWhiteSpace(target.Name)
            || !live.Contains(target))
            throw new Exception("목록이 변경되었습니다. 다시 조회하세요.");
    }
}

class ChromeMenu
{
    [DllImport("user32.dll")] static extern bool SetForegroundWindow(IntPtr h);
    [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] static extern bool SetCursorPos(int x,int y);
    [DllImport("user32.dll")] static extern void mouse_event(uint f,uint x,uint y,uint d,UIntPtr extra);
    [DllImport("user32.dll")] static extern void keybd_event(byte key,byte scan,uint flags,UIntPtr extra);
    [DllImport("user32.dll")] static extern short GetAsyncKeyState(int key);
    [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
    [DllImport("user32.dll")] static extern bool EnumWindows(Visitor visit,IntPtr data);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h,out int pid);
    delegate bool Visitor(IntPtr h,IntPtr data);
    readonly IntPtr hwnd;
    readonly int pid;
    static bool Kind(A a,T t)=>a.Current.ControlType==t;
    static string Name(A a)=>a.Current.Name??"";
    static IEnumerable<A> Items(A a,T t)=>a.FindAll(TreeScope.Descendants,
        new PropertyCondition(A.ControlTypeProperty,t)).Cast<A>();
    static IEnumerable<A> Children(A a)=>a.FindAll(TreeScope.Children,Condition.TrueCondition).Cast<A>();
    static IEnumerable<A> Native(A root,int depth)
    {
        if(depth<=0) yield break;
        foreach(var child in Children(root)){
            if(Kind(child,T.Document)||Kind(child,T.Tab)||Kind(child,T.List))continue;
            yield return child;
            if(Kind(child,T.Menu)||Kind(child,T.MenuItem)||Kind(child,T.Button))continue;
            foreach(var item in Native(child,depth-1))yield return item;
        }
    }
    static IntPtr[] Windows(int pid=0){
        var result=new List<IntPtr>();
        EnumWindows((h,_)=>{
            if(IsWindowVisible(h)){
                GetWindowThreadProcessId(h,out var id);
                if(pid==0 || pid==id) result.Add(h);
            }
            return true;
        },IntPtr.Zero);
        return result.ToArray();
    }
    public ChromeMenu(){
        var list=Windows().Where(h=>{
            GetWindowThreadProcessId(h,out var id);
            try{return Process.GetProcessById(id).ProcessName=="chrome" &&
                A.FromHandle(h).Current.ClassName=="Chrome_WidgetWin_1" &&
                Name(A.FromHandle(h)).EndsWith("Chrome");}catch{return false;}
        }).ToArray();
        if(list.Length!=1)throw new Exception("일반 Chrome 창 하나만 열고 다시 조회하세요. 감지된 창 "+list.Length);
        hwnd=list[0];
        GetWindowThreadProcessId(hwnd,out pid);
    }
    void Guard(){
        if(GetForegroundWindow()!=hwnd || (GetAsyncKeyState(27)&0x8000)!=0)
            throw new Exception("Chrome 포커스가 바뀌어 중단했습니다.");
    }
    void Click(A a,bool right=false){
        Guard();
        var rect=a.Current.BoundingRectangle;
        if(rect.IsEmpty||a.Current.IsOffscreen||!a.Current.IsEnabled)
            throw new Exception("메뉴가 화면 밖에 있습니다. Chrome을 최대화하세요.");
        int x=(int)(rect.X+rect.Width/2),y=(int)(rect.Y+rect.Height/2);
        SetCursorPos(x,y);
        Thread.Sleep(100);
        var hit=A.FromPoint(new System.Windows.Point(x,y));
        if(!A.Equals(hit,a) && !(hit.Current.ProcessId==pid && Name(hit)==Name(a)
             && hit.Current.ControlType==a.Current.ControlType && hit.Current.BoundingRectangle==rect))
            throw new Exception("메뉴 위치가 달라졌습니다. 마우스를 움직이지 말고 다시 시도하세요.");
        Guard();
        mouse_event(right?8u:2u,0,0,0,UIntPtr.Zero);
        mouse_event(right?16u:4u,0,0,0,UIntPtr.Zero);
        Thread.Sleep(350);
    }
    void Escape(){
        if(GetForegroundWindow()!=hwnd)return;
        keybd_event(27,0,0,UIntPtr.Zero);
        keybd_event(27,0,2,UIntPtr.Zero);
        Thread.Sleep(150);
    }
    A[] MenuItems(){
        var result=new List<A>();
        foreach(var h in Windows(pid)){
            if(h==hwnd) continue;
            A w=A.FromHandle(h);
            if(w.Current.ClassName!="Chrome_WidgetWin_2" && !Kind(w,T.Menu))continue;
            result.AddRange(Items(w,T.MenuItem));
        }
        if(result.Count==0){
            foreach(var menu in Native(A.FromHandle(hwnd),7).Where(a=>Kind(a,T.Menu)))
                result.AddRange(Items(menu,T.MenuItem));
        }
        return result.ToArray();
    }
    (A item,Group group)[] Open(){
        SetForegroundWindow(hwnd);
        Thread.Sleep(350);
        Guard();
        var root=A.FromHandle(hwnd);
        var bar=Native(root,9).FirstOrDefault(a=>Kind(a,T.ToolBar) &&
            (Name(a)=="저장된 탭 그룹" || Name(a).Equals("Saved tab groups",StringComparison.OrdinalIgnoreCase)));
        if(bar==null)throw new Exception("Chrome 북마크바와 탭 그룹 표시를 켜 주세요. 한국어·영어 Chrome을 지원합니다.");
        var button=Items(bar,T.Button).SingleOrDefault(a=>Name(a) is "탭 그룹" or "Tab groups");
        if(button==null)throw new Exception("탭 그룹 메뉴를 찾지 못했습니다.");
        Click(button);
        (A item,Group group)[] rows=[];
        for(int attempt=0;attempt<25;attempt++){
            rows=MenuItems().Select(a=>(item:a,group:Group.Parse(Name(a))))
                .Where(r=>r.group!=null).Select(r=>(r.item,r.group!)).ToArray();
            if(rows.Length>0)break;
            Thread.Sleep(100);
        }
        if(rows.Length==0){
            var items=MenuItems();
            if(items.Length==1 && (Name(items[0]).StartsWith("새 탭 그룹 만들기",StringComparison.Ordinal) ||
                Name(items[0]).StartsWith("Create new tab group",StringComparison.OrdinalIgnoreCase)))return rows;
            Escape();
            throw new Exception("저장 그룹 메뉴에서 열림·닫힘 상태를 확인하지 못했습니다.");
        }
        return rows;
    }
    public Group[] Scan(){
        var rows=Open();
        Escape();
        return rows.Select(r=>r.group).ToArray();
    }
    internal static bool StandardPrompt(string[] labels){
        bool ko=labels.Contains("탭 그룹을 삭제하시겠습니까?") && labels.Any(x=>
            x=="기기에서 그룹이 완전히 삭제됩니다." || x.EndsWith("에 로그인된 모든 기기에서 그룹이 삭제됩니다."));
        bool en=labels.Any(x=>x.Equals("Delete tab group?",StringComparison.OrdinalIgnoreCase)) &&
            labels.Any(x=>x=="This will permanently delete the group from your device." ||
                x.StartsWith("This will delete the group from all devices signed into "));
        return ko||en;
    }
    void ConfirmStandardDialog(IntPtr[] before){
        // Chrome's standard DeleteSingle prompt omits the title. Match both strings
        // and a new native dialog owned by this Chrome process, never web content.
        for(int retry=0;retry<6;retry++){
            Thread.Sleep(180);
            foreach(var h in Windows(pid).Except(before)){
                var dialog=A.FromHandle(h);
                if(dialog.Current.ClassName is not ("Chrome_WidgetWin_1" or "Chrome_WidgetWin_2"))continue;
                if(Items(dialog,T.Document).Any())continue;
                var labels=Items(dialog,T.Text).Select(Name).Append(Name(dialog)).ToArray();
                if(!StandardPrompt(labels))continue;
                var ok=Items(dialog,T.Button).SingleOrDefault(b=>
                    Name(b)=="그룹 삭제"||Name(b).Equals("Delete group",StringComparison.OrdinalIgnoreCase));
                if(ok==null || !ok.Current.IsEnabled || ok.Current.IsOffscreen)continue;
                var foreground=GetForegroundWindow();
                if(foreground!=hwnd && foreground!=h)throw new Exception("대상 창이 변경되었습니다.");
                if(ok.TryGetCurrentPattern(InvokePattern.Pattern,out var invoke)){
                    ((InvokePattern)invoke).Invoke();
                    Thread.Sleep(500);
                    return;
                }
            }
        }
    }
    public void Remove(Group[] expected,Group target,bool preview){
        var rows=Open();
        try{
            Group.Validate(rows.Select(r=>r.group).ToArray(),expected,target);
            var row=rows.First(r=>r.group==target);
            if(Group.Parse(Name(row.item))!=target)throw new Exception("선택 항목이 변경되었습니다.");
            Click(row.item,true);
            var menu=MenuItems();
            if(!menu.Any(a=>Name(a) is "그룹 열기" or "Open group") || menu.Any(a=>Name(a) is "공유 관리" or "Manage sharing" or "그룹 나가기" or "Leave group"))
                throw new Exception("닫힌 그룹 메뉴 확인 실패");
            var delete=menu.SingleOrDefault(a=>Name(a) is "그룹 삭제" or "Delete group");
            if(delete==null)throw new Exception("삭제 명령을 확인하지 못했습니다.");
            if(preview)return;
            var before=Windows(pid);
            Click(delete);
            ConfirmStandardDialog(before);
        }finally{
            if(preview){Escape();Escape();}
        }
    }
}

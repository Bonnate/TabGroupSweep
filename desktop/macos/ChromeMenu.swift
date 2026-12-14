import AppKit
import ApplicationServices
import Foundation

typealias Element = AXUIElement
struct SweepError: LocalizedError {
    var message: String
    init(_ message: String) {self.message=message}
    var errorDescription: String? {message}
}
func value(_ element: Element,_ attr:String)->CFTypeRef? {
    var result:CFTypeRef?
    guard AXUIElementCopyAttributeValue(element,attr as CFString,&result) == .success else {return nil}
    return result
}
func field(_ e:Element,_ attr:String)->String {value(e,attr) as? String ?? ""}
func role(_ e:Element)->String {field(e,"AXRole")}
func title(_ e:Element)->String {field(e,"AXTitle")}
func children(_ e:Element)->[Element] {value(e,"AXChildren") as? [Element] ?? []}
func first(_ root:Element,depth:Int=13,_ test:(Element)->Bool)->Element? {
    if ["AXWebArea","AXMenuBar"].contains(role(root)){return nil}
    if test(root){return root}
    if depth>0 {for e in children(root){if let found=first(e,depth:depth-1,test){return found}}}
    return nil
}
func waitFor<T>(_ seconds:Double=2,_ block:()->T?)->T? {
    let end=ProcessInfo.processInfo.systemUptime+seconds
    repeat {
        if let result=block(){return result}
        Thread.sleep(forTimeInterval:0.05)
    } while ProcessInfo.processInfo.systemUptime<end
    return nil
}
func press(_ e:Element)throws {
    guard AXUIElementPerformAction(e,kAXPressAction as CFString) == .success else {throw SweepError("메뉴가 변경되었습니다. 다시 조회하세요.")}
}
func named(_ e:Element,_ names:[String])->Bool {names.contains{title(e).caseInsensitiveCompare($0) == .orderedSame}}
let groupMenuNames=["Tab groups","탭 그룹","タブグループ","标签页组","分頁群組"]
let deleteNames=["Delete group","그룹 삭제","グループを削除","删除组","刪除群組"]
let createPrefixes=["Create new tab group","새 탭 그룹 만들기","新しいタブグループを作成","创建新标签页组","建立新分頁群組"]

// Native Chrome-menu traversal follows the MIT-licensed Tab Sweep helper.
// Attribution and upstream commit are in desktop/THIRD-PARTY-NOTICES.md.
final class ChromeMenu {
    let app:Element, pid:pid_t, window:Element
    let running:NSRunningApplication
    var ownsMenu=false
    init()throws {
        guard AXIsProcessTrusted() else {throw SweepError("시스템 설정 → 개인정보 보호 및 보안 → 손쉬운 사용에서 Tab Group Sweep을 허용한 뒤 다시 실행하세요.")}
        let apps=NSRunningApplication.runningApplications(withBundleIdentifier:"com.google.Chrome")
        guard apps.count==1,let chrome=apps.first else {throw SweepError("Google Chrome을 열고 다시 조회하세요.")}
        running=chrome
        pid=chrome.processIdentifier
        app=AXUIElementCreateApplication(pid)
        AXUIElementSetMessagingTimeout(app,1.2)
        let windows=(value(app,"AXWindows") as? [Element] ?? []).filter{field($0,"AXSubrole")=="AXStandardWindow"}
        guard windows.count==1,let win=windows.first else {throw SweepError("일반 Chrome 창 하나만 열고 다시 조회하세요.")}
        window=win
    }
    func activate()throws {
        running.activate(options:[.activateIgnoringOtherApps])
        guard waitFor(1.5,{NSWorkspace.shared.frontmostApplication?.processIdentifier==self.pid ? true:nil})==true else {throw SweepError("Chrome 창을 앞으로 가져오세요.")}
    }
    func guardWindow()throws {
        guard NSWorkspace.shared.frontmostApplication?.processIdentifier==pid,
              let main=value(app,"AXMainWindow"),CFEqual(main,window) else {throw SweepError("활성 창이 바뀌어 중단했습니다. 다시 조회하세요.")}
    }
    func menus()->[Element] {
        (value(app,"AXWindows") as? [Element] ?? []).filter{field($0,"AXSubrole")=="AXUnknown"}.compactMap{first($0,depth:4){role($0)=="AXMenu"}}
    }
    func dismiss(){
        guard ownsMenu,(try? guardWindow()) != nil else{return}
        for _ in 0..<4 {
            if menus().isEmpty {break}
            for down in [true,false]{CGEvent(keyboardEventSource:nil,virtualKey:53,keyDown:down)?.postToPid(pid)}
            Thread.sleep(forTimeInterval:0.15)
        }
        ownsMenu=false
    }
    func openMenu()throws->Element {
        try activate()
        try guardWindow()
        guard first(window,depth:3,{role($0)=="AXSheet"})==nil,menus().isEmpty else{throw SweepError("열려 있는 Chrome 메뉴나 대화상자를 닫고 다시 조회하세요.")}
        guard let toolbar=first(window,depth:11,{role($0)=="AXToolbar"}),let button=children(toolbar).last(where:{e in
            role(e)=="AXPopUpButton" && (title(e)+" "+field(e,"AXHelp")).lowercased().contains("chrome")
        }) else{throw SweepError("Chrome 기본 메뉴 버튼을 찾지 못했습니다.")}
        try press(button)
        ownsMenu=true
        guard let entry=waitFor(2,{
            self.menus().flatMap(children).first{role($0)=="AXMenuItem" && named($0,groupMenuNames)}
        }) else {dismiss();throw SweepError("Chrome 메뉴에서 탭 그룹을 찾지 못했습니다.")}
        try press(entry)
        guard let menu=waitFor(2,{
            self.menus().first{named($0,groupMenuNames) && children($0).contains{e in createPrefixes.contains{title(e).lowercased().hasPrefix($0.lowercased())}}}
        }) else{dismiss();throw SweepError("저장 그룹 메뉴가 열리지 않았습니다.")}
        return menu
    }
    func rows(_ menu:Element)throws->[(String,Element)] {
        let items=children(menu)
        guard let header=items.first,createPrefixes.contains(where:{title(header).lowercased().hasPrefix($0.lowercased())}) else{throw SweepError("Chrome 그룹 메뉴 형식이 변경되었습니다.")}
        var result:[(String,Element)]=[]
        for item in items.dropFirst(){
            if title(item).isEmpty && children(item).isEmpty {continue}
            guard role(item)=="AXMenuItem",children(item).contains(where:{role($0)=="AXMenu"}) else{throw SweepError("알 수 없는 메뉴가 있어 중단했습니다.")}
            result.append((title(item),item))
        }
        return result
    }
    func scan()throws->[String] {
        defer{dismiss()}
        return try rows(openMenu()).map{$0.0}
    }
    func remove(name:String,expected:[String],preview:Bool)throws->[String]{
        defer{dismiss()}
        let list=try rows(openMenu())
        guard list.map({$0.0}).sorted()==expected.sorted(),let row=list.first(where:{$0.0==name}) else{throw SweepError("그룹 목록이 변경되었습니다. 다시 조회하세요.")}
        try guardWindow()
        try press(row.1)
        guard let menu=waitFor(2,{self.menus().first{title($0)==name}}) else{throw SweepError("선택한 그룹 메뉴를 찾지 못했습니다.")}
        let commands=children(menu)
        guard !commands.contains(where:{named($0,["Manage sharing","Leave group","공유 관리","그룹 나가기"])}),let command=commands.first(where:{role($0)=="AXMenuItem" && named($0,deleteNames)}) else{throw SweepError("이 그룹은 삭제할 수 없습니다. Chrome의 공유 상태를 확인하세요.")}
        if preview {dismiss();return try scan()}
        try guardWindow()
        try press(command)
        guard waitFor(2.5,{self.menus().isEmpty ? true:nil})==true else{throw SweepError("Chrome 메뉴가 닫히지 않았습니다.")}
        ownsMenu=false
        let promptNames=["Delete tab group?","탭 그룹을 삭제하시겠습니까?","タブグループを削除しますか？","要删除标签页组吗？","要刪除分頁群組嗎？"]
        if let dialog=waitFor(0.8,{first(self.window,depth:3,{(role($0)=="AXSheet" || field($0,"AXSubrole")=="AXApplicationAlertDialog") && named($0,promptNames)})}){
            guard let confirm=first(dialog,{role($0)=="AXButton" && named($0,deleteNames)}) else{throw SweepError("Chrome 확인 창에서 직접 확인한 뒤 다시 조회하세요.")}
            Thread.sleep(forTimeInterval:0.5)
            try guardWindow()
            try press(confirm)
            guard waitFor(3,{first(self.window,depth:3,{named($0,promptNames)})==nil ? true:nil})==true else{throw SweepError("Chrome 확인 창이 아직 열려 있습니다.")}
        }
        return try scan()
    }
}

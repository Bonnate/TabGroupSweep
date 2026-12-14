import AppKit
import Foundation
import WebKit

@_silgen_name("sweep_request") func storeRequest(_ input:UnsafePointer<CChar>)->UnsafePointer<CChar>?
@_silgen_name("sweep_free") func storeFree(_ output:UnsafePointer<CChar>)
let fileManager=FileManager.default
let chromeRoot=fileManager.homeDirectoryForCurrentUser.appendingPathComponent("Library/Application Support/Google/Chrome")
let backupRoot=fileManager.homeDirectoryForCurrentUser.appendingPathComponent("Library/Application Support/Bonnate/TabGroupSweep/Backups")
struct StoreError:LocalizedError {let code:String;var errorDescription:String?{code}}
func callStore(_ request:[String:Any])throws->[String:Any]{
    let data=try JSONSerialization.data(withJSONObject:request)
    let input=String(data:data,encoding:.utf8)!
    return try input.withCString { chars in
        guard let output=storeRequest(chars) else{throw StoreError(code:"engine_failed")}
        defer{storeFree(output)}
        let bytes=String(cString:output).data(using:.utf8)!
        guard let result=try JSONSerialization.jsonObject(with:bytes) as? [String:Any] else{throw StoreError(code:"engine_response_failed")}
        return result
    }
}
func closeChrome()throws{
    // NSRunningApplication requests a normal quit; no Accessibility, input
    // synthesis, Apple Events or forced process termination is used.
    let status=try callStore(["action":"status","root":chromeRoot.path,"backups":backupRoot.path])
    guard (status["ok"] as? Bool)==true,let ids=status["pids"] as? [Int] else{throw StoreError(code:"process_check_failed")}
    let apps=NSRunningApplication.runningApplications(withBundleIdentifier:"com.google.Chrome")
    for app in apps where ids.contains(Int(app.processIdentifier)){_ = app.terminate()}
    let end=Date().addingTimeInterval(20)
    while Date()<end{
        if let status=try? callStore(["action":"status","root":chromeRoot.path,"backups":backupRoot.path]),
           (status["pids"] as? [Int])?.isEmpty==true{return}
        Thread.sleep(forTimeInterval:0.25)
    }
    throw StoreError(code:"chrome_running")
}
func reopenChrome(_ profile:String)throws{
    guard profile.range(of:"^(Default|Profile [0-9]+)$",options:.regularExpression) != nil else{throw StoreError(code:"unknown_profile")}
    guard let url=NSWorkspace.shared.urlForApplication(withBundleIdentifier:"com.google.Chrome") else{throw StoreError(code:"chrome_not_found")}
    let config=NSWorkspace.OpenConfiguration();config.arguments=["--restore-last-session","--profile-directory="+profile]
    DispatchQueue.main.async{NSWorkspace.shared.openApplication(at:url,configuration:config,completionHandler:nil)}
}
final class AppDelegate:NSObject,NSApplicationDelegate,WKScriptMessageHandler,WKNavigationDelegate {
    var window:NSWindow!,web:WKWebView!;var busy=false
    func applicationDidFinishLaunching(_ notification:Notification){
        window=NSWindow(contentRect:NSRect(x:0,y:0,width:620,height:790),styleMask:[.titled,.closable,.miniaturizable,.resizable],backing:.buffered,defer:false)
        window.title="Tab Group Sweep";window.minSize=NSSize(width:560,height:720);window.center()
        let config=WKWebViewConfiguration();config.userContentController.add(self,name:"sweep")
        web=WKWebView(frame:window.contentView!.bounds,configuration:config);web.autoresizingMask=[.width,.height];web.navigationDelegate=self;window.contentView?.addSubview(web)
        let ui=Bundle.main.resourceURL!.appendingPathComponent("ui",isDirectory:true);web.loadFileURL(ui.appendingPathComponent("index.html"),allowingReadAccessTo:ui)
        let menu=NSMenu(),item=NSMenuItem(),submenu=NSMenu();submenu.addItem(withTitle:"Quit Tab Group Sweep",action:#selector(NSApplication.terminate(_:)),keyEquivalent:"q");item.submenu=submenu;menu.addItem(item);NSApp.mainMenu=menu
        window.makeKeyAndOrderFront(nil);NSApp.activate(ignoringOtherApps:true)
    }
    func applicationShouldTerminateAfterLastWindowClosed(_ sender:NSApplication)->Bool{!busy}
    func applicationShouldTerminate(_ sender:NSApplication)->NSApplication.TerminateReply{busy ? .terminateCancel:.terminateNow}
    func webView(_ webView:WKWebView,decidePolicyFor action:WKNavigationAction,decisionHandler:@escaping(WKNavigationActionPolicy)->Void){
        let root=Bundle.main.resourceURL!.appendingPathComponent("ui").path+"/"
        decisionHandler(action.request.url?.isFileURL==true && action.request.url!.path.hasPrefix(root) ? .allow:.cancel)
    }
    func send(_ data:[String:Any]){guard let bytes=try? JSONSerialization.data(withJSONObject:data),let json=String(data:bytes,encoding:.utf8) else{return};web.evaluateJavaScript("window.receive("+json+")",completionHandler:nil)}
    func userContentController(_ controller:WKUserContentController,didReceive message:WKScriptMessage){
        guard message.frameInfo.isMainFrame,message.webView===web,message.frameInfo.request.url?.isFileURL==true,let request=message.body as? [String:Any],let action=request["action"] as? String,!busy else{return}
        if action=="theme"{window.appearance=NSAppearance(named:(request["dark"] as? Bool)==true ? .darkAqua:.aqua);return}
        guard ["profiles","scan","preview","delete","backups","restore","reopen"].contains(action) else{return}
        busy=true;window.standardWindowButton(.closeButton)?.isEnabled=false;send(["type":"busy","phase":action=="profiles" ? "busy":"closingChrome"])
        DispatchQueue.global(qos:.userInitiated).async{
            var result:[String:Any]
            do{
                let profile=request["profile"] as? String ?? ""
                if action=="reopen"{try reopenChrome(profile);result=["ok":true]}
                else{
                    if action != "profiles"{try closeChrome()}
                    var input=request;input["root"]=chromeRoot.path;input["backups"]=backupRoot.path
                    result=try callStore(input)
                    if (result["ok"] as? Bool)==true,(request["restart"] as? Bool)==true,["delete","restore"].contains(action){do{try reopenChrome(profile);result["reopened"]=true}catch{result["reopenError"]=true}}
                }
            }catch let error as StoreError{result=["ok":false,"error":error.code]}catch{result=["ok":false,"error":"operation_failed"]}
            result["type"]="state";result["action"]=action
            if action=="delete"{result["operation"]="removeDone"};if action=="restore"{result["operation"]="restoreDone"};if action=="preview"{result["operation"]="previewDone"}
            let output=result
            DispatchQueue.main.async{self.busy=false;self.window.standardWindowButton(.closeButton)?.isEnabled=true;self.send(output);self.window.makeKeyAndOrderFront(nil);NSApp.activate(ignoringOtherApps:true)}
        }
    }
}
func main(){
    if CommandLine.arguments.contains("--quit-chrome"){do{try closeChrome();print("Chrome quit normally")}catch{print("chrome_running");exit(1)};return}
    if CommandLine.arguments.contains("--self-test"){precondition((try? callStore([:])["error"] as? String)=="invalid_request_or_store");print("native bridge passed");return}
    if CommandLine.arguments.count==4,CommandLine.arguments[1]=="--store-request"{
        do{let input=try Data(contentsOf:URL(fileURLWithPath:CommandLine.arguments[2]));let request=try JSONSerialization.jsonObject(with:input) as! [String:Any];let response=try callStore(request);try JSONSerialization.data(withJSONObject:response).write(to:URL(fileURLWithPath:CommandLine.arguments[3]),options:.atomic)}catch{exit(1)};return
    }
    let app=NSApplication.shared,delegate=AppDelegate();app.setActivationPolicy(.regular);app.delegate=delegate;withExtendedLifetime(delegate){app.run()}
}
main()

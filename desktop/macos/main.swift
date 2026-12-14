import AppKit
import Foundation
import ApplicationServices
import WebKit

final class AppDelegate:NSObject,NSApplicationDelegate,WKScriptMessageHandler,WKNavigationDelegate {
    var window:NSWindow!,web:WKWebView!
    var busy=false,snapshot:[String]=[],browser:ChromeMenu?
    func applicationDidFinishLaunching(_ notification:Notification){
        window=NSWindow(contentRect:NSRect(x:0,y:0,width:560,height:650),styleMask:[.titled,.closable,.miniaturizable,.resizable],backing:.buffered,defer:false)
        window.title="Tab Group Sweep";window.minSize=NSSize(width:510,height:640);window.center()
        let config=WKWebViewConfiguration();config.userContentController.add(self,name:"sweep")
        web=WKWebView(frame:window.contentView!.bounds,configuration:config);web.autoresizingMask=[.width,.height];web.navigationDelegate=self;window.contentView?.addSubview(web)
        let ui=Bundle.main.resourceURL!.appendingPathComponent("ui",isDirectory:true)
        web.loadFileURL(ui.appendingPathComponent("index.html"),allowingReadAccessTo:ui)
        let menu=NSMenu(),item=NSMenuItem(),submenu=NSMenu();submenu.addItem(withTitle:"Quit Tab Group Sweep",action:#selector(NSApplication.terminate(_:)),keyEquivalent:"q");item.submenu=submenu;menu.addItem(item);NSApp.mainMenu=menu
        window.makeKeyAndOrderFront(nil);NSApp.activate(ignoringOtherApps:true)
    }
    func applicationShouldTerminateAfterLastWindowClosed(_ sender:NSApplication)->Bool{!busy}
    func applicationShouldTerminate(_ sender:NSApplication)->NSApplication.TerminateReply {busy ? .terminateCancel:.terminateNow}
    func webView(_ webView:WKWebView,decidePolicyFor navigationAction:WKNavigationAction,decisionHandler:@escaping(WKNavigationActionPolicy)->Void){
        let url=navigationAction.request.url
        let root=Bundle.main.resourceURL!.appendingPathComponent("ui").path+"/"
        decisionHandler(url?.isFileURL==true && url!.path.hasPrefix(root) ? .allow:.cancel)
    }
    func send(_ data:[String:Any]){
        guard let bytes=try? JSONSerialization.data(withJSONObject:data),let json=String(data:bytes,encoding:.utf8) else{return}
        web.evaluateJavaScript("window.receive("+json+")",completionHandler:nil)
    }
    func userContentController(_ controller:WKUserContentController,didReceive message:WKScriptMessage){
        guard message.frameInfo.isMainFrame,message.webView===web,message.frameInfo.request.url?.isFileURL==true,let request=message.body as? [String:Any],let action=request["action"] as? String,!busy else{return}
        if action=="theme"{window.appearance=NSAppearance(named:(request["dark"] as? Bool)==true ? .darkAqua:.aqua);return}
        if action=="permission"{_ = AXIsProcessTrustedWithOptions(["AXTrustedCheckOptionPrompt":true] as CFDictionary);return}
        guard ["scan","preview","delete"].contains(action) else{return}
        guard AXIsProcessTrusted() else{send(["type":"state","groups":[],"permission":true,"error":"손쉬운 사용 권한이 필요합니다. · Accessibility permission required."]);return}
        let names=request["names"] as? [String] ?? []
        busy=true;window.standardWindowButton(.closeButton)?.isEnabled=false;send(["type":"busy"])
        DispatchQueue.global(qos:.userInitiated).async {
            var error:String?,done=0,operation:String?
            do{
                if action=="scan"{let chrome=try ChromeMenu();self.browser=chrome;self.snapshot=try chrome.scan()}
                else{
                    guard let browser=self.browser,!names.isEmpty,Set(names).isSubset(of:Set(self.snapshot)) else{throw SweepError("목록을 다시 조회하세요. · Refresh the list.")}
                    let targets=self.snapshot.filter{Set(names).contains($0)}
                    for name in targets {
                        let after=try browser.remove(name:name,expected:self.snapshot,preview:action=="preview")
                        var expected=self.snapshot;if action=="delete",let index=expected.firstIndex(of:name){expected.remove(at:index)}
                        guard after.sorted()==expected.sorted() else{throw SweepError("목록이 변경되었습니다. · The group list changed.")}
                        self.snapshot=after;done+=1
                    }
                    operation=action=="preview" ? "previewDone":"removeDone"
                }
            }catch let e{error=e.localizedDescription;self.snapshot=[]}
            DispatchQueue.main.async {
                self.busy=false;self.window.standardWindowButton(.closeButton)?.isEnabled=true
                let counts=self.snapshot.reduce(into:[String:Int]()){$0[$1,default:0]+=1}
                var message:[String:Any]=["type":"state","groups":counts.keys.sorted().map{["name":$0,"count":counts[$0]!] as [String:Any]},"count":done]
                if let error{message["error"]=error};if let operation{message["operation"]=operation}
                self.send(message);self.window.makeKeyAndOrderFront(nil);NSApp.activate(ignoringOtherApps:true)
            }
        }
    }
}
func main(){
    if CommandLine.arguments.contains("--self-test"){
        precondition("초안 ✅ 완료".range(of:"[✅☑✔✓]",options:.regularExpression) != nil)
        print("matching checks passed");return
    }
    if CommandLine.arguments.contains("--permission-status"){print(AXIsProcessTrusted() ? "trusted":"permission-required");return}
    let app=NSApplication.shared,delegate=AppDelegate();app.setActivationPolicy(.regular);app.delegate=delegate;withExtendedLifetime(delegate){app.run()}
}
main()

// Historical 2.0 screen fixture. Current native hosts use the offline engine.
import AppKit
import WebKit
final class Preview:NSObject,NSApplicationDelegate,WKNavigationDelegate {
    var window:NSWindow!,web:WKWebView!
    func applicationDidFinishLaunching(_ note:Notification){
        let root=URL(fileURLWithPath:CommandLine.arguments[1],isDirectory:true)
        window=NSWindow(contentRect:NSRect(x:0,y:0,width:560,height:650),styleMask:[.titled],backing:.buffered,defer:false)
        web=WKWebView(frame:NSRect(x:0,y:0,width:560,height:650));web.navigationDelegate=self;window.contentView=web
        window.makeKeyAndOrderFront(nil)
        web.loadFileURL(root.appendingPathComponent("index.html"),allowingReadAccessTo:root)
    }
    func webView(_ view:WKWebView,didFinish navigation:WKNavigation!){
        let groups:[[String:Any]]=[
            ["name":"✅ 자료 조사","count":1],["name":"✅ 회의록 정리","count":1],
            ["name":"⌛ 초안 검토","count":1],["name":"AI","count":3],
            ["name":"📚 읽을거리","count":1],["name":"🧭 여행 계획","count":1]]
        let data=try! JSONSerialization.data(withJSONObject:["type":"state","groups":groups])
        let json=String(data:data,encoding:.utf8)!
        let dark=CommandLine.arguments[3]=="dark"
        let script="receive("+json+");state.selected.add('✅ 자료 조사');render();document.documentElement.dataset.theme='"+(dark ? "dark":"light")+"'; document.body.innerText.includes('저장 그룹 정리')"
        view.evaluateJavaScript(script){value,error in
            guard error==nil,value as? Bool==true else{fputs("UI load failed\n",stderr);exit(2)}
            DispatchQueue.main.asyncAfter(deadline:.now()+0.5){
                view.takeSnapshot(with:nil){image,error in
                    guard let image,let tiff=image.tiffRepresentation,let bitmap=NSBitmapImageRep(data:tiff),let png=bitmap.representation(using:.png,properties:[:]) else{exit(3)}
                    try! png.write(to:URL(fileURLWithPath:CommandLine.arguments[2]));print("UI rendered");NSApp.terminate(nil)
                }
            }
        }
    }
}
let app=NSApplication.shared
app.setActivationPolicy(.accessory)
let delegate=Preview();app.delegate=delegate
withExtendedLifetime(delegate){app.run()}

import {createServer} from "node:http";
import {readFileSync} from "node:fs";
const popup = readFileSync("extension/popup.html","utf8").split("<header>")[1];
const mock = [
  ["✅ 자료 조사","purple",3],["AI","cyan",2],["⌛ 초안 검토","orange",1],
  ["회의록 정리 ✅","blue",4],["개인","pink",2],["기획","purple",1],["기획","blue",3],["","grey",1]
];
const page = `<!doctype html><meta charset=utf-8><title>Tab Group Sweep · Demo</title>
<link rel="stylesheet" href="style.css">
<style>
html{color-scheme:light;background:#111}body{margin:0;width:auto;background:transparent}
article{display:flex;align-items:center;justify-content:space-evenly;width:1280px;height:800px;background:radial-gradient(ellipse at top right,#383838,transparent 70%),#111}
aside{color:white;width:530px;font-size:24px;line-height:1.65}
aside h2{font-size:53px;line-height:1.36;letter-spacing:-2px;margin:40px 0 20px}
aside em{color:#fff;font-style:normal}aside h3{font-size:21px;letter-spacing:1px}
aside h4{font-weight:400;color:#ccc;font-size:18px;margin-top:60px}
.popup{background:var(--bg);color:var(--ink);border-radius:18px;padding:16px 18px;width:368px;box-shadow:0 15px 60px #0006;transform:scale(1.14)}
</style>
<script>
const data=${JSON.stringify(mock)};
const tabs=data.flatMap(([title,color,n],groupId)=>Array.from({length:n},(_,i)=>({id:10*groupId+i,groupId})));
window.chrome ??= {};
chrome.windows={getCurrent:async()=>({id:1})};
chrome.tabGroups={query:async()=>data.map(([title,color],id)=>({id,title,color,windowId:1}))};
chrome.tabs={query:async()=>tabs,ungroup:async ids=>tabs.forEach(t=>{if(ids.includes(t.id))t.groupId=-1})};
</script>
<article><aside><h3>Tab Group Sweep</h3><h2>작업을 마친 그룹만<br><em>한 번에 정리하세요.</em></h2>
이름과 표시로 찾고, 남길 그룹은 제외하세요.<br>열어 둔 탭은 그대로 유지됩니다.
<h4>Chrome 137+　 ·　 Bonnate　 /　 Open source</h4></aside>
<section class="popup" style="display:block"><header>${popup}</section></article>`;
createServer((req,res)=>{
 const name=req.url.slice(1);
 if(!name){res.setHeader("Content-Type","text/html;charset=utf-8");return res.end(page)}
 const mime={"strings.js":"text/javascript","style.css":"text/css","popup.js":"text/javascript","core.js":"text/javascript","48.png":"image/png"};
 if(!Object.hasOwn(mime,name)){res.writeHead(404);return res.end()}
 res.setHeader("Content-Type",mime[name]);res.end(readFileSync("extension/"+name));
}).listen(18376,"127.0.0.1");

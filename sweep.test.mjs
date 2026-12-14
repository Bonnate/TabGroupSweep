import {test} from "node:test";
import assert from "node:assert/strict";
import {suggested,readGroups,sweep} from "./extension/core.js";

test("AI names are suggestions only",()=>{
  assert.deepEqual(["AI","✅관리","⏳ 작업","mail","AI 연구",""].map(suggested),[true,true,true,false,false,false]);
});
test("skip shared, closed, changed and failed groups, preserve unrelated tabs",async()=>{
  const groups = [1,2,3,4,5,6].map(id=>({id,title:String(id),shared:id===2}));
  const tabs = [1,2,3,4,5,5,-1].map((groupId,id)=>({groupId,id}));
  const calls = [];
  const api = {tabGroups:{query:async()=>groups},tabs:{
    query:async()=>tabs,
    ungroup:async ids=>{if(ids[0]===3) throw Error(); calls.push(ids)}
  }};
  const selected = await readGroups(api);
  assert.deepEqual(selected.map(g=>g.id),[1,3,4,5]);
  groups[0].title="changed";
  tabs.push({id:7,groupId:3});
  assert.equal(await sweep(api,selected),1);
  assert.deepEqual(calls,[[4,5]]);
});

import {filterGroups} from "./extension/core.js";
const fixture=["AI","ai","✅ 문서","⏳ 문서"," ","개인","✅ 개인"].map((title,id)=>({
  id,title,windowId:id===1?2:1,ids:id?[id]:[7,8],color:id===3?"red":"blue"
}));
for(const [preset, expected] of Object.entries({
  ai:[0,1,2,3,6], done:[2,6],waiting:[3],duplicates:[0,1],single:[1,2,3,4,5,6],empty:[4]
})) test(preset,()=>assert.deepEqual(filterGroups(fixture,{preset}).map(g=>g.id),expected));
test("combined filters prioritize exclusions",()=>{
  assert.deepEqual(filterGroups(fixture,{include:"문서, AI",exclude:"ai, 개인",color:"blue",windowId:1}).map(g=>g.id),[2]);
  assert.deepEqual(filterGroups(fixture,{preset:"duplicates",windowId:1}),[]);
});
test("Chrome hourglass variants",()=>{
  for(const title of ["⌛관리자","⏳ 작업","⌛️ 대기"]){
    assert.ok(suggested(title));
    assert.equal(filterGroups([{title}],{preset:"waiting"}).length,1);
  }
});

import {locale,messages} from "./extension/strings.js";
import {readFileSync} from "node:fs";
test("checkmarks anywhere, independent of group color",()=>{
  const names=["✅관리자","검토 ✅ 완료","초안☑️","✔작업","✓","초록","🔲"];
  const rows=names.map((title,id)=>({title,color:id===5?"green":"purple"}));
  assert.deepEqual(filterGroups(rows,{preset:"done"}),rows.slice(0,5));
  assert.deepEqual(filterGroups(rows,{preset:"done",color:"green"}),[]);
  assert.equal(filterGroups(rows,{preset:"done",exclude:"관리자，초안、검토"}).length,2);
});
test("auto language selection",()=>{
  assert.deepEqual(["ko-KR","ja","zh-Hant","zh_HK","zh_CN","fr"].map(locale),["ko","ja","zh_TW","zh_TW","zh_CN","en"]);
});
test("popup translations and localized manifest",()=>{
  const html=readFileSync("extension/popup.html","utf8");
  for(const [id,t] of Object.entries(messages)){
    const catalog=JSON.parse(readFileSync("extension/_locales/"+id+"/messages.json"));
    assert.ok(catalog.appName.message.includes(t.title));
    assert.ok(catalog.description.message.length<=132);
    assert.equal(t.palette.length,9);
    for(const [,key] of html.matchAll(/data-(?:t|label)="(\w+)"/g))assert.ok(t[key]);
    for(const [key,value] of Object.entries(messages.en)){
      if(key==="palette") continue;
      assert.deepEqual(t[key].match(/\{.\}/g),value.match(/\{.\}/g));
    }
  }
});

import {keepSelection} from "./extension/core.js";
test("repeat mode keeps only unchanged choices and never selects an unseen group by default",()=>{
  const marked=new Set(fixture);
  const next=[{...fixture[0],ids:[11]},structuredClone(fixture[1]),{...fixture[2],id:92}];
  assert.deepEqual(keepSelection(next,marked),[next[1]]);
});

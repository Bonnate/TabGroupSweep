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

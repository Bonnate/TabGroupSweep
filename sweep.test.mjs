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

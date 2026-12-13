import {readGroups,filterGroups,sweep} from "./core.js";
import {messages, locale} from "./strings.js";
const $ = s => document.querySelector(s);
const list=$("main"), status=$("strong"), apply=$("#apply"), lang=$("#lang");
const colors={grey:"#89919b",blue:"#4285f4",red:"#d9473a",yellow:"#e3ad00",green:"#17a56a",pink:"#ee67ae",purple:"#a475df",cyan:"#009bad",orange:"#f58436"};
const selected=new Set();
let groups=[], windowId, preset="", armed=false, t;
const visible=()=>filterGroups(groups,{
  preset, include:$("#include").value, exclude:$("#exclude").value,
  color:$("#color").value, windowId:$("#scope").value?windowId:null
});

let dark=localStorage.getItem("theme")==="dark";
function paint(){
  document.documentElement.style.colorScheme=dark?"dark":"light";
  $("#theme span").textContent=dark?t.light:t.dark;
}
$("#theme").onclick=()=>{
  dark=!dark;
  localStorage.setItem("theme",dark?"dark":"light");
  paint();
  update();
};

function translate(){
  const id=locale(lang.value==="auto" ? chrome.i18n?.getUILanguage() || navigator.language : lang.value);
  t=messages[id];
  paint();
  document.documentElement.lang=id.replace("_","-");
  document.title=t.title;
  document.querySelectorAll("[data-t]").forEach(el=>el.textContent=t[el.dataset.t]);
  document.querySelectorAll("[data-label]").forEach(el=>{
    el.title=t[el.dataset.label];
    el.setAttribute("aria-label",el.title);
    if(el.matches("input")) el.placeholder=el.title;
  });
  const color=$("#color"), previous=color.value;
  color.replaceChildren(new Option(t.colors,""));
  Object.keys(colors).forEach((key,i)=>color.add(new Option(t.palette[i],key)));
  color.value=previous;
}

function update(){
  armed=false;
  status.textContent="";
  $("footer").hidden=!selected.size;
  $("#cancel").hidden=true;
  const tabs=[...selected].reduce((sum,g)=>sum+g.ids.length,0);
  apply.textContent=t.action.replace("{n}",selected.size).replace("{m}",tabs);
  $("#toggle").textContent=selected.size===visible().length?t.clear:t.select;
}

function render(){
  const result=visible();
  const advanced=$("#extra").value || $("#scope").value || $("#color").value || $("#exclude").value;
  $("#filters").classList.toggle("active",!!advanced);
  $("#toggle").hidden=!result.length;
  const note=$("#scopeNote");
  note.hidden=!result.length;
  note.textContent=t.scopeNote.replace("{n}",groups.length);
  document.querySelectorAll("[data-id]").forEach(el=>{
    el.setAttribute("aria-pressed",String(el.dataset.id===preset));
    el.textContent=t[el.dataset.t]+(el.dataset.id===preset?" "+result.length:"");
  });
  list.replaceChildren();
  for(const g of result){
    const row=document.createElement("label");
    const box=document.createElement("input");
    box.type="checkbox";
    box.checked=selected.has(g);
    box.onchange=()=>{
      if(box.checked) selected.add(g);
      else selected.delete(g);
      update();
    };
    const dot=document.createElement("i");
    dot.style.background=colors[g.color];
    const title=document.createElement("span");
    title.textContent=title.title=g.title || t.empty;
    const count=document.createElement("small");
    count.textContent=g.ids.length===1?t.single:t.tabs.replace("{n}",g.ids.length);
    row.append(box,dot,title,count);
    list.append(row);
  }
  if(!result.length){
    const p=document.createElement("p");
    p.textContent=t.none;
    list.append(p);
  }
  update();
}

async function load(message=""){
  document.body.inert=true;
  selected.clear();
  groups=[];
  try {
    windowId=(await chrome.windows.getCurrent()).id;
    groups=await readGroups(chrome);
  } catch {
    message+=" "+t.error;
  } finally {
    render();
    status.textContent=message;
    document.body.inert=false;
  }
}

function change(next=preset){
  preset=next;
  selected.clear();
  render();
}
document.querySelectorAll("[data-id]").forEach(btn=>btn.onclick=()=>{
  $("#extra").value="";
  change(btn.dataset.id);
});
for(const el of document.querySelectorAll("#include,#exclude,#scope,#color")) el.oninput=()=>change();
$("#extra").onchange=()=>change($("#extra").value);
$("#reset").onclick=()=>{
  for(const el of document.querySelectorAll("#include,#options input,#options select")) el.value="";
  change("");
};
$("#filters").onclick=()=>{
  const panel=$("#options");
  panel.hidden=!panel.hidden;
  $("#filters").setAttribute("aria-expanded",String(!panel.hidden));
  update();
};
$("#refresh").onclick=()=>load();
$("#toggle").onclick=()=>{
  const result=visible();
  if(selected.size===result.length) selected.clear();
  else result.forEach(g=>selected.add(g));
  render();
};
$("#cancel").onclick=update;
apply.onclick=async()=>{
  if(!selected.size)return;
  if(!armed){
    armed=true;
    $("#cancel").hidden=false;
    apply.textContent=t.confirm.replace("{n}",selected.size);
    status.textContent=t.warning;
    return;
  }
  document.body.inert=true;
  const done=await sweep(chrome,[...selected]);
  await load(t.report.replace("{n}",done).replace("{m}",selected.size-done));
};
lang.value=localStorage.getItem("language") || "auto";
lang.onchange=()=>{
  localStorage.setItem("language",lang.value);
  translate();
  render();
};
translate();
load();

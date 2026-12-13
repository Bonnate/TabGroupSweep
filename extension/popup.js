import {readGroups, filterGroups, sweep} from "./core.js";
const $ = s => document.querySelector(s);
const list = $("main"), search = $("#include"), apply = $("#apply"), status = $("strong");
const colors = {grey:"#89919b",cyan:"#009bad",yellow:"#e3ad00",pink:"#ee67ae"};
let groups = [], armed = false;
const selected = new Set();

let preset = "", windowId;
const visible = () => filterGroups(groups, {
  preset, include:search.value, exclude:$("#exclude").value,
  color:$("#color").value, windowId:$("#scope").value ? windowId : null
});
for (const [key, name] of Object.entries({grey:"회색",blue:"파랑",red:"빨강",yellow:"노랑",green:"초록",pink:"분홍",purple:"보라",cyan:"청록",orange:"주황"})) {
  $("#color").add(new Option(name,key));
}
function update() {
  armed = false;
  apply.disabled = !selected.size;
  const tabs = [...selected].reduce((n,g)=>n+g.ids.length,0);
  apply.textContent = selected.size ? selected.size+"개 그룹 해제 · 탭 "+tabs+"개 유지" : "해제할 그룹을 선택하세요";
  status.textContent = "";
}

function render() {
  update();
  list.replaceChildren();
  const result = visible();
  $("b").textContent = "결과 "+result.length+" / "+groups.length;
  for (const g of result) {
    const row = document.createElement("label");
    const box = document.createElement("input");
    box.type = "checkbox";
    box.checked = selected.has(g);
    box.onchange = () => {
      if (box.checked) selected.add(g);
      else selected.delete(g);
      update();
    };
    const dot = document.createElement("i");
    dot.style.background = colors[g.color] || g.color;
    const title = document.createElement("span");
    title.textContent = g.title || "이름 없음";
    const count = document.createElement("small");
    count.textContent = g.ids.length+"개 탭";
    row.append(box,dot,title,count);
    list.append(row);
  }
  if (!list.childElementCount) list.textContent = "　표시할 그룹이 없습니다.";
}

async function load(message="") {
  document.body.inert = true;
  selected.clear();
  groups = [];
  try {
    windowId = (await chrome.windows.getCurrent()).id;
    groups = await readGroups(chrome);
  } catch {
    message += " 그룹을 읽지 못했습니다. 새로고침하세요.";
  } finally {
    render();
    status.textContent = message;
    document.body.inert = false;
  }
}

function change(next=preset) {
  preset = next;
  selected.clear();
  document.querySelectorAll("[data-id]").forEach(btn=>btn.setAttribute("aria-pressed",String(btn.dataset.id===preset)));
  $("#hint").textContent = ({
    duplicates:"같은 이름의 그룹이 모두 표시됩니다. 남길 그룹은 선택하지 마세요.",
    ai:"이름이 AI이거나 ✅, ⏳, ⌛로 시작하는 그룹입니다."
  })[preset] || "여러 이름은 쉼표로 구분하세요. 제외 조건이 우선합니다.";
  render();
}
document.querySelectorAll("[data-id]").forEach(btn=>btn.onclick=()=>change(btn.dataset.id));
for(const el of document.querySelectorAll("div input, select")) el.oninput = ()=>change();
$("#reset").onclick = ()=>{
  for(const el of document.querySelectorAll("div input, select")) el.value="";
  change("");
};
$("#refresh").onclick = () => load();
$("#all").onclick = () => { visible().forEach(g=>selected.add(g)); render(); };
$("#clear").onclick = () => { selected.clear(); render(); };
apply.onclick = async () => {
  if (!armed) {
    armed = true;
    apply.textContent = "확인 · "+selected.size+"개 그룹 해제";
    status.textContent = "그룹 이름과 구성을 복원할 수 없습니다.";
    return;
  }
  document.body.inert = true;
  const done = await sweep(chrome,[...selected]);
  await load(done+"개 해제 · 변경 또는 오류로 "+(selected.size-done)+"개 건너뜀");
};
load();


import {readGroups, suggested, sweep} from "./core.js";
const $ = s => document.querySelector(s);
const list = $("main"), search = $("input"), apply = $("#apply"), status = $("strong");
const colors = {grey:"#89919b",cyan:"#009bad",yellow:"#e3ad00",pink:"#ee67ae"};
let groups = [], armed = false;
const selected = new Set();
const visible = () => groups.filter(g => g.title.toLowerCase().includes(search.value.trim().toLowerCase()));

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
  for (const g of visible()) {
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
    groups = await readGroups(chrome);
  } catch {
    message += " 그룹을 읽지 못했습니다. 새로고침하세요.";
  } finally {
    render();
    status.textContent = message;
    document.body.inert = false;
  }
}

search.oninput = () => { selected.clear(); render(); };
$("#refresh").onclick = () => load();
$("#all").onclick = () => { visible().forEach(g=>selected.add(g)); render(); };
$("#clear").onclick = () => { selected.clear(); render(); };
$("#ai").onclick = () => {
  selected.clear();
  visible().filter(g=>suggested(g.title)).forEach(g=>selected.add(g));
  render();
  status.textContent = "이름이 AI이거나 ✅ 또는 ⏳로 시작하는 그룹입니다. 개인 그룹은 체크를 해제하세요.";
};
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

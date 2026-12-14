export const suggested = title => /^(?:AI)$|[✅☑✔✓⏳⌛]/iu.test(title?.trim() ?? "");

export async function readGroups(api) {
  const [groups, tabs] = await Promise.all([api.tabGroups.query({}), api.tabs.query({})]);
  return groups.filter(g => !g.shared).map(g => ({
    id:g.id, title:g.title || "", color:g.color, windowId:g.windowId,
    ids:tabs.filter(t => t.groupId === g.id).map(t => t.id).sort((a,b)=>a-b)
  })).filter(g => g.ids.length);
}

export async function sweep(api, selected) {
  let done = 0;
  for (const group of selected) {
    try {
      const current = (await readGroups(api)).find(g => g.id === group.id);
      if (JSON.stringify(current) !== JSON.stringify(group)) continue;
      await api.tabs.ungroup(current.ids);
      done++;
    } catch {
      // A window may close while the popup is open. Continue independently.
    }
  }
  return done;
}
const normalize = s => s.trim().normalize("NFC").toLowerCase();
const words = s => s.split(/[,，、]/).map(normalize).filter(Boolean);
export function filterGroups(groups, {preset="", include="", exclude="", color="", windowId=null}={}) {
  const yes = words(include), no = words(exclude);
  const counts = new Map();
  const pool = groups.filter(g=>windowId===null || g.windowId===windowId);
  for(const g of pool) {
    const name = normalize(g.title);
    counts.set(name,(counts.get(name)||0)+1);
  }
  return pool.filter(g=>{
    const name = normalize(g.title);
    if(color && g.color!==color) return false;
    if(no.some(k=>name.includes(k)) || (yes.length && !yes.some(k=>name.includes(k)))) return false;
    switch(preset) {
      case "ai": return suggested(name);
      case "done": return /[✅☑✔✓]/u.test(name);
      case "waiting": return /[⏳⌛]/u.test(name);
      case "empty": return !name;
      case "single": return g.ids.length===1;
      case "duplicates": return !!name && counts.get(name)>1;
      default: return true;
    }
  });
}


export function keepSelection(next,selected){
  const checked=new Map([...selected].map(g=>[g.id,JSON.stringify(g)]));
  return next.filter(g=>checked.get(g.id)===JSON.stringify(g));
}

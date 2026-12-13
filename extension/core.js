export const suggested = title => /^(?:AI$|✅|⏳)/iu.test(title?.trim() ?? "");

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

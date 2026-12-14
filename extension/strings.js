export function locale(language){
  const tag=language.replaceAll("_","-").toLowerCase();
  if(tag.startsWith("zh")) return /hant|tw|hk|mo/.test(tag)?"zh_TW":"zh_CN";
  return ["ko","ja"].includes(tag.split("-")[0])?tag.split("-")[0]:"en";
}
const keys="title refresh search filters any duplicates single empty exclude windows here colors hint reset all done waiting select clear cancel action tabs none confirm warning report error".split(" ");
const rows={
ko:[
"탭 그룹 정리","새로고침","열린 그룹 검색","상세 필터","모든 유형","같은 이름","탭 1개","이름 없음","제외할 이름","모든 창","현재 창","모든 색상","여러 이름은 쉼표로 구분하세요.","초기화","전체","✅ 완료","⏳ 대기","전체 선택","선택 해제","취소",
"{n}개 그룹 해제 · 탭 {m}개 유지","탭 {n}개","일치하는 열린 그룹이 없습니다. 닫힌 그룹은 북마크 바에서 먼저 열어 주세요.","{n}개 그룹 해제 확인","탭은 남지만 그룹은 복원할 수 없습니다. 다른 기기에서도 그룹이 사라질 수 있습니다.","{n}개 해제 · 변경 또는 오류로 {m}개 건너뜀","그룹을 읽지 못했습니다. 새로고침하세요.",
"회색 파랑 빨강 노랑 초록 분홍 보라 청록 주황"],
en:[
"Tab Group Sweep","Refresh","Search open groups","Filters","All types","Duplicate names","1 tab","Unnamed","Exclude names","All windows","This window","All colors","Separate names with commas.","Reset","All","✅ Done","⏳ Waiting","Select all","Clear","Cancel",
"Ungroup ({n}) · Keep tabs ({m})","{n} tabs","No matching open groups. Open saved groups from the bookmarks bar first.","Confirm ungroup ({n})","Tabs stay open. Ungrouping cannot be undone and may remove groups on synced devices.","Ungrouped {n} · Skipped {m} due to changes or errors","Could not read groups. Try refreshing.",
"Gray Blue Red Yellow Green Pink Purple Cyan Orange"],
ja:[
"タブグループ整理","更新","開いているグループを検索","絞り込み","すべての種類","同じ名前","タブ1個","名前なし","除外する名前","全ウィンドウ","このウィンドウ","すべての色","名前はカンマで区切ってください。","リセット","すべて","✅ 完了","⏳ 待機","全選択","選択解除","キャンセル",
"{n}件を解除 · タブ{m}個を維持","タブ{n}個","該当するグループがありません。保存済みのグループはブックマークバーから開いてください。","{n}件の解除を確定","タブは残ります。解除は元に戻せず、同期端末でもグループが消える場合があります。","{n}件解除 · 変更またはエラーで{m}件スキップ","グループを取得できません。更新してください。",
"グレー 青 赤 黄 緑 ピンク 紫 シアン オレンジ"],
zh_CN:[
"整理标签页组","刷新","搜索已打开的组","筛选","所有类型","同名组","1 个标签页","未命名","排除名称","所有窗口","当前窗口","所有颜色","多个名称用逗号分隔。","重置","全部","✅ 完成","⏳ 等待","全选","取消全选","取消",
"取消 {n} 个分组 · 保留 {m} 个标签页","{n} 个标签页","没有匹配的已打开组。请先从书签栏打开已保存的组。","确认取消 {n} 个分组","标签页将保留。取消分组无法撤销，同步设备上的组也可能消失。","已取消 {n} 个分组，因变更或错误跳过 {m} 个","无法读取标签页组，请刷新。",
"灰色 蓝色 红色 黄色 绿色 粉色 紫色 青色 橙色"],
zh_TW:[
"整理分頁群組","重新整理","搜尋已開啟的群組","篩選","所有類型","同名群組","1 個分頁","未命名","排除名稱","所有視窗","目前視窗","所有顏色","多個名稱請用逗號分隔。","重設","全部","✅ 完成","⏳ 等待","全選","取消全選","取消",
"解除 {n} 個群組 · 保留 {m} 個分頁","{n} 個分頁","沒有符合的群組。請先從書籤列開啟已儲存的群組。","確認解除 {n} 個群組","分頁會保留。解除群組無法復原，同步裝置上的群組也可能消失。","已解除 {n} 個群組，因變更或錯誤略過 {m} 個","無法讀取群組，請重新整理。",
"灰色 藍色 紅色 黃色 綠色 粉紅色 紫色 青色 橘色"]
};
export const messages=Object.fromEntries(Object.entries(rows).map(([id,row])=>[
  id,{...Object.fromEntries(keys.map((key,i)=>[key,row[i]])),palette:row.at(-1).split(" ")}
]));

for(const [id,[rate,dark,light,scopeNote]] of Object.entries({
  ko:["평가하기","블랙 모드","화이트 모드","열린 그룹 {n}개만 검색합니다. 북마크 바에서 닫힌 그룹을 클릭한 뒤 이 팝업을 다시 여세요."],
  en:["Rate us","Dark mode","Light mode","Searching {n} open group(s) only. Click a closed group on the bookmarks bar, then reopen this popup."],
  ja:["レビューを書く","ダークモード","ライトモード","検索対象は開いているグループ{n}件です。ブックマークバーでグループを開き、この画面を開き直してください。"],
  zh_CN:["给我们评分","深色模式","浅色模式","仅搜索已打开的 {n} 个组。请先在书签栏点击关闭的组，再重新打开此窗口。"],
  zh_TW:["為我們評分","深色模式","淺色模式","只搜尋已開啟的 {n} 個群組。請先在書籤列點選已關閉的群組，再重新開啟此視窗。"]
})) Object.assign(messages[id],{rate,dark,light,scopeNote});

for(const [id,[repeat,instructions,autoPick,progress,waitingFor]] of Object.entries({
  ko:["반복 정리","북마크 바에서 정리할 그룹을 열고 이 탭으로 돌아오세요. 열린 그룹만 자동으로 갱신합니다. 해제해도 탭은 남습니다.","새로 열린 그룹도 필터에 맞으면 자동 선택","이번에 해제한 그룹 {n}개 · 현재 결과 {m}개","조건에 맞는 열린 그룹을 기다리는 중입니다."],
  en:["Batch mode","Open saved groups from the bookmarks bar, then return here. Only open groups appear. Ungrouping keeps tabs open.","Auto-select matching groups, including newly opened ones","Ungrouped {n} · Matching {m}","Waiting for matching open groups."],
  ja:["連続整理","ブックマークバーでグループを開いてから、このタブに戻ってください。開いているグループのみ更新し、解除後もタブは残ります。","新しく開いたグループも条件に合えば自動選択","解除済み {n}件 · 該当 {m}件","条件に合うグループが開くのを待っています。"],
  zh_CN:["连续整理","从书签栏打开已保存的组，然后返回此页。仅刷新已打开的组，取消分组后保留标签页。","自动选择匹配的组，包括新打开的组","已取消 {n} 个分组 · 匹配 {m} 个","正在等待符合条件的组。"],
  zh_TW:["連續整理","請從書籤列開啟群組，再回到這個分頁。只更新已開啟的群組，解除後仍保留分頁。","自動選取符合條件的群組，包含新開啟的群組","已解除 {n} 個群組 · 符合 {m} 個","正在等待符合條件的群組。"]
})) Object.assign(messages[id],{repeat,instructions,autoPick,progress,waitingFor});

for(const [id,[openGroups,noOpenTitle,closedUnsupported]] of Object.entries({
  ko:["열린 그룹","현재 열린 탭 그룹이 없습니다","주소창 아래 저장 그룹 바에 이름이 보여도 닫힌 그룹일 수 있습니다. Chrome은 이 항목을 확장에 제공하지 않아 조회·일괄 삭제할 수 없습니다."],
  en:["Open groups","No tab groups are open","A name on the saved groups bar can belong to a closed group. Chrome does not expose closed saved groups to extensions, so this extension cannot list or bulk-delete them."],
  ja:["開いているグループ","開いているタブグループはありません","保存済みグループのバーに表示されていても、閉じている場合があります。Chromeは閉じた保存済みグループを拡張機能に公開していないため、一覧表示や一括削除はできません。"],
  zh_CN:["已打开的组","目前没有已打开的标签页组","保存在地址栏下方的组可能处于关闭状态。Chrome 不向扩展提供这些组，因此本扩展无法列出或批量删除它们。"],
  zh_TW:["已開啟的群組","目前沒有已開啟的分頁群組","網址列下方儲存的群組可能處於關閉狀態。Chrome 不向擴充功能提供這些群組，因此本擴充功能無法列出或批次刪除它們。"]
})) Object.assign(messages[id],{openGroups,noOpenTitle,closedUnsupported});

const $=s=>document.querySelector(s);
const state={groups:[],backups:[],selected:new Set(),loaded:false,busy:false,filter:0,snapshot:''};
let locale=localStorage.getItem('language')||'ko',dark=localStorage.getItem('theme')==='dark';
const t=(key,n)=>{let text=STRINGS[locale]?.[key]??STRINGS.en[key]??key;return n===undefined?text:text.replace('{n}',String(n));};
const visible=()=>state.groups.filter(g=>{
 const name=g.name.normalize('NFC').toLowerCase(),q=$('#query').value.trim().normalize('NFC').toLowerCase();
 const no=$('#exclude').value.split(/[,，、]/).map(s=>s.trim().toLowerCase()).filter(Boolean);
 if(!name.includes(q)||no.some(s=>name.includes(s)))return false;
 return state.filter===1?/[✅☑✔✓]/u.test(name):state.filter===2?/[⌛⏳]/u.test(name):state.filter===3?name==='ai':true;
});
function send(action,extra={}){
 if(state.busy)return;
 const request={action,ids:[...state.selected],profile:$('#profile').value,snapshot:state.snapshot,restart:$('#restart').checked,...extra};
 if(window.chrome?.webview)window.chrome.webview.postMessage(request);
 else if(window.webkit?.messageHandlers?.sweep)window.webkit.messageHandlers.sweep.postMessage(request);
}
function busy(value){state.busy=value;document.body.classList.toggle('busy',value);document.querySelectorAll('button,input,select').forEach(el=>el.disabled=value);render();}
function counts(){
 const rows=visible(),eligible=rows.filter(g=>!g.protected),selected=state.groups.filter(g=>state.selected.has(g.id)).length;
 $('#summary').textContent=state.loaded?t('count',state.groups.length).replace('{m}',rows.length):t('start');
 $('#selection').textContent=selected?t('selected',selected):'';$('#remove span').textContent=t('remove',selected);
 $('#remove').disabled=$('#preview').disabled=state.busy||!selected;
 $('#select').disabled=state.busy||!eligible.length;
 $('#select').textContent=eligible.length&&eligible.every(g=>state.selected.has(g.id))?t('clear'):t('select');
 $('#scan').disabled=state.busy||!$('#profile').value;$('#restore').disabled=state.busy||!$('#backup-choice').value;
}
function render(){
 $('#groups').replaceChildren();
 for(const group of visible()){
  const label=document.createElement('label'),box=document.createElement('input'),name=document.createElement('span');
  box.type='checkbox';box.checked=state.selected.has(group.id);box.disabled=state.busy||group.protected;
  box.onchange=()=>{if(box.checked)state.selected.add(group.id);else state.selected.delete(group.id);counts();};
  name.className='group-name';name.textContent=name.title=group.name;
  if(group.protected){label.dataset.protected='true';const note=document.createElement('small');note.textContent=t('protected');name.append(note);}
  const count=document.createElement('span');count.className='count';count.textContent=t('tabs',group.tabs);
  label.append(box,name,count);$('#groups').append(label);
 }
 if(!$('#groups').childElementCount){
  const p=document.createElement('div');p.className='empty';const image=document.createElementNS('http://www.w3.org/2000/svg','svg');image.setAttribute('viewBox','0 0 32 32');
  const path=document.createElementNS(image.namespaceURI,'path');path.setAttribute('d','M6 10h20v17H6zM10 5h12v5M11 16h10m-10 5h6');image.append(path);
  const text=document.createElement('span');text.textContent=t(state.loaded?'empty':'intro');p.append(image,text);$('#groups').append(p);
 }
 document.querySelectorAll('[data-filter]').forEach(b=>b.setAttribute('aria-pressed',String(Number(b.dataset.filter)===state.filter)));counts();
}
function localize(){
 document.documentElement.lang=locale.replace('_','-');$('#language').value=locale;
 document.querySelectorAll('[data-t]').forEach(el=>el.textContent=t(el.dataset.t));
 document.querySelectorAll('[data-placeholder]').forEach(el=>{el.placeholder=t(el.dataset.placeholder);el.setAttribute('aria-label',el.placeholder);});
 $('#filters').title=t('filters');$('#theme').title=t(dark?'light':'dark');render();
}
window.receive=message=>{
 if(message.type==='busy'){busy(true);$('#status').textContent=t(message.phase||'busy');return;}
 if(message.type!=='state')return;
 busy(false);$('#status').classList.toggle('error',!message.ok);
 if(!message.ok){state.groups=[];state.loaded=false;state.snapshot='';state.selected.clear();render();$('#status').textContent=t('error_'+message.error)===('error_'+message.error)?t('error_generic'):t('error_'+message.error);return;}
 if(message.profiles){
  const previous=$('#profile').value;$('#profile').replaceChildren();for(const p of message.profiles){const option=document.createElement('option');option.value=p.id;option.textContent=p.name;$('#profile').append(option);}if(message.profiles.some(p=>p.id===previous))$('#profile').value=previous;counts();
 }
 if(message.groups){state.groups=message.groups;state.snapshot=message.snapshot;state.loaded=true;state.selected.clear();render();}
 if(message.action==='backups'){
  state.backups=message.backups;
  $('#backup-choice').replaceChildren();for(const b of message.backups){const option=document.createElement('option');option.value=b.id;option.textContent=new Date(b.created).toLocaleString(locale.replace('_','-'))+' · '+t('selected',b.count);$('#backup-choice').append(option);}
  if(!message.backups.length){const option=document.createElement('option');option.value='';option.textContent=t('noBackups');$('#backup-choice').append(option);}backupDetails();$('#backup-dialog').showModal();counts();
 }
 $('#status').textContent=message.reopenError?t('error_reopen'):message.operation?t(message.operation,message.count):message.action==='reopen'?t('reopened'):'';
};
window.chrome?.webview?.addEventListener('message',event=>receive(event.data));
$('#scan').onclick=()=>send('scan');$('#preview').onclick=()=>send('preview');$('#backups').onclick=()=>send('backups');$('#reopen').onclick=()=>send('reopen');
$('#profile').onchange=()=>{state.groups=[];state.selected.clear();state.loaded=false;state.snapshot='';render();};
$('#select').onclick=()=>{const rows=visible().filter(g=>!g.protected),all=rows.every(g=>state.selected.has(g.id));for(const g of rows){if(all)state.selected.delete(g.id);else state.selected.add(g.id);}render();};
for(const button of document.querySelectorAll('[data-filter]'))button.onclick=()=>{state.filter=Number(button.dataset.filter);state.selected.clear();render();};
for(const input of ['#query','#exclude'])$(input).oninput=()=>{state.selected.clear();render();};
$('#filters').onclick=()=>{const panel=$('#extra');panel.hidden=!panel.hidden;$('#filters').setAttribute('aria-expanded',String(!panel.hidden));};
$('#language').onchange=()=>{locale=$('#language').value;localStorage.setItem('language',locale);localize();};
$('#theme').onclick=()=>{dark=!dark;localStorage.setItem('theme',dark?'dark':'light');paint();};
function paint(){document.documentElement.dataset.theme=dark?'dark':'light';$('#theme').title=t(dark?'light':'dark');send('theme',{dark});}
$('#remove').onclick=()=>{const list=$('#confirmation ul');list.replaceChildren();for(const g of state.groups.filter(g=>state.selected.has(g.id))){const li=document.createElement('li');li.textContent=g.name+' · '+t('tabs',g.tabs);list.append(li);}$('#confirmation').showModal();$('#cancel').focus();};
$('#cancel').onclick=()=>$('#confirmation').close();$('#confirm').onclick=()=>{$('#confirmation').close();send('delete');};
function backupDetails(){const list=$('#backup-details');list.replaceChildren();for(const name of state.backups.find(b=>b.id===$('#backup-choice').value)?.names||[]){const li=document.createElement('li');li.textContent=name;list.append(li);}counts();}
$('#backup-close').onclick=()=>$('#backup-dialog').close();$('#backup-choice').onchange=backupDetails;$('#restore').onclick=()=>{const backup=$('#backup-choice').value;$('#backup-dialog').close();send('restore',{backup});};
paint();localize();send('profiles');

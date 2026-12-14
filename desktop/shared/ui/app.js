const $=s=>document.querySelector(s);
const state={groups:[],selected:new Set(),loaded:false,busy:false,filter:0};
let locale=localStorage.getItem('language')||'ko',dark=localStorage.getItem('theme')==='dark';
const t=(key,n)=>{let text=STRINGS[locale]?.[key]??key;return n===undefined?text:text.replace('{n}',String(n));};
const visible=()=>state.groups.filter(g=>{
 const name=g.name.normalize('NFC').toLowerCase();
 const q=$('#query').value.trim().normalize('NFC').toLowerCase();
 const no=$('#exclude').value.split(/[,，、]/).map(s=>s.trim().toLowerCase()).filter(Boolean);
 if(!name.includes(q)||no.some(s=>name.includes(s)))return false;
 return state.filter===1?/[✅☑✔✓]/u.test(name):state.filter===2?/[⌛⏳]/u.test(name):state.filter===3?name==='ai':true;
});
function send(action,extra={}){
 if(state.busy)return;
 const request={action,names:[...state.selected],...extra};
 if(window.chrome?.webview)window.chrome.webview.postMessage(request);
 else if(window.webkit?.messageHandlers?.sweep)window.webkit.messageHandlers.sweep.postMessage(request);
}
function busy(value){state.busy=value;document.body.classList.toggle('busy',value);document.querySelectorAll('button,input,select').forEach(el=>el.disabled=value);counts();}
function counts(){
 const total=state.groups.reduce((n,g)=>n+g.count,0),results=visible().reduce((n,g)=>n+g.count,0),selected=state.groups.filter(g=>state.selected.has(g.name)).reduce((n,g)=>n+g.count,0);
 $('#summary').textContent=state.loaded?t('count',total).replace('{m}',results):t('start');
 $('#selection').textContent=selected?t('selected',selected):'';
 $('#remove span').textContent=t('remove',selected);
 $('#remove').disabled=$('#preview').disabled=state.busy||!selected;
 $('#select').disabled=state.busy||!visible().length;
 $('#select').textContent=visible().length&&visible().every(g=>state.selected.has(g.name))?t('clear'):t('select');
}
function render(){
 $('#groups').replaceChildren();
 for(const group of visible()){
  const label=document.createElement('label'),box=document.createElement('input'),name=document.createElement('span');
  box.type='checkbox';box.checked=state.selected.has(group.name);box.disabled=state.busy;
  box.onchange=()=>{if(box.checked)state.selected.add(group.name);else state.selected.delete(group.name);counts();};
  name.className='group-name';name.textContent=name.title=group.name;
  label.append(box,name);
  if(group.count>1){const count=document.createElement('span');count.className='count';count.textContent='×'+group.count;label.append(count);}
  $('#groups').append(label);
 }
 if(!$('#groups').childElementCount){
  const p=document.createElement('div');p.className='empty';
  const image=document.createElementNS('http://www.w3.org/2000/svg','svg');image.setAttribute('viewBox','0 0 32 32');
  const path=document.createElementNS(image.namespaceURI,'path');path.setAttribute('d','M6 10h20v17H6zM10 5h12v5M11 16h10m-10 5h6');image.append(path);
  const text=document.createElement('span');text.textContent=t(state.loaded?'empty':'intro');p.append(image,text);$('#groups').append(p);
 }
 document.querySelectorAll('[data-filter]').forEach(b=>b.setAttribute('aria-pressed',String(Number(b.dataset.filter)===state.filter)));
 counts();
}
function localize(){
 document.documentElement.lang=locale.replace('_','-');$('#language').value=locale;
 document.querySelectorAll('[data-t]').forEach(el=>el.textContent=t(el.dataset.t));
 document.querySelectorAll('[data-placeholder]').forEach(el=>{el.placeholder=t(el.dataset.placeholder);el.setAttribute('aria-label',el.placeholder);});
 $('#filters').title=t('filters');$('#theme').title=t(dark?'light':'dark');render();
}
window.receive=message=>{
 if(message.type==='busy'){busy(true);$('#status').textContent=t('busy');return;}
 if(message.type==='state'){
  state.groups=message.groups;state.loaded=true;state.selected.clear();busy(false);render();
  $('#status').classList.toggle('error',!!message.error);
  $('#status').textContent=message.error||(message.operation?t(message.operation,message.count):'');
  $('#permission').hidden=!message.permission;
 }
};
window.chrome?.webview?.addEventListener('message',event=>receive(event.data));
$('#scan').onclick=()=>send('scan');$('#permission').onclick=()=>send('permission');$('#preview').onclick=()=>send('preview');
$('#select').onclick=()=>{const rows=visible(),all=rows.every(g=>state.selected.has(g.name));for(const g of rows){if(all)state.selected.delete(g.name);else state.selected.add(g.name);}render();};
for(const button of document.querySelectorAll('[data-filter]'))button.onclick=()=>{state.filter=Number(button.dataset.filter);state.selected.clear();render();};
for(const input of ['#query','#exclude'])$(input).oninput=()=>{state.selected.clear();render();};
$('#filters').onclick=()=>{const panel=$('#extra');panel.hidden=!panel.hidden;$('#filters').setAttribute('aria-expanded',String(!panel.hidden));};
$('#language').onchange=()=>{locale=$('#language').value;localStorage.setItem('language',locale);localize();};
$('#theme').onclick=()=>{dark=!dark;localStorage.setItem('theme',dark?'dark':'light');paint();};
function paint(){document.documentElement.dataset.theme=dark?'dark':'light';$('#theme').title=t(dark?'light':'dark');send('theme',{dark});}
$('#remove').onclick=()=>{const list=$('#confirmation ul');list.replaceChildren();for(const group of state.groups.filter(g=>state.selected.has(g.name))){const li=document.createElement('li');li.textContent=group.name+(group.count>1?' ×'+group.count:'');list.append(li);}$('#confirmation').showModal();$('#cancel').focus();};
$('#cancel').onclick=()=>$('#confirmation').close();$('#confirm').onclick=()=>{$('#confirmation').close();send('delete');};
paint();localize();

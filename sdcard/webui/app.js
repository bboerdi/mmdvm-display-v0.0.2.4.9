(function(){
'use strict';
const MOBILE_QUERY='(max-width: 1080px)';
function isMobileNav(){return window.matchMedia(MOBILE_QUERY).matches;}
function setSidebar(open){
  if(!isMobileNav()){document.body.classList.remove('sidebar-open');return;}
  document.body.classList.toggle('sidebar-open',Boolean(open));
  const toggle=document.querySelector('.sidebar-toggle');
  if(toggle)toggle.setAttribute('aria-expanded',open?'true':'false');
}
window.toggleSidebar=setSidebar;

function initSidebar(){
  const sidebar=document.querySelector('.sidebar');
  if(!sidebar)return;
  const toggle=document.querySelector('.sidebar-toggle');
  if(toggle){
    toggle.setAttribute('aria-expanded','false');
    toggle.setAttribute('aria-controls','site-sidebar');
  }
  if(!sidebar.id)sidebar.id='site-sidebar';
  window.addEventListener('resize',function(){if(!isMobileNav())setSidebar(false);});
  window.addEventListener('keydown',function(event){if(event.key==='Escape')setSidebar(false);});
  document.addEventListener('click',function(event){
    const target=event.target;
    if(!target||!target.closest)return;
    const link=target.closest('.sidebar .side-link');
    if(link&&isMobileNav())setSidebar(false);
  });
}

function initActiveNavigation(){
  const links=Array.from(document.querySelectorAll('.sidebar .side-link'));
  if(!links.length)return;

  const currentPath=window.location.pathname.replace(/\/$/,'')||'/';
  let currentPageLink=null;
  links.forEach(function(link){
    try{
      const url=new URL(link.getAttribute('href')||'',window.location.href);
      const linkPath=url.pathname.replace(/\/$/,'')||'/';
      if(!url.hash&&linkPath===currentPath)currentPageLink=link;
    }catch(_error){}
  });
  const pageName=document.body.dataset.webuiPage||'';
  if(!currentPageLink&&pageName&&pageName!=='index'&&pageName!=='message'){
    currentPageLink=links.find(function(link){
      try{return new URL(link.getAttribute('href')||'',window.location.href).pathname==='/app/'+pageName;}catch(_error){return false;}
    })||null;
  }
  if(currentPageLink){
    links.forEach(function(link){link.classList.toggle('active',link===currentPageLink);link.removeAttribute('aria-current');});
    currentPageLink.setAttribute('aria-current','page');
  }else{
    const existingActive=links.find(function(link){return link.classList.contains('active');});
    if(existingActive)existingActive.setAttribute('aria-current','page');
  }

  const sectionLinks=links.map(function(link){
    let hash='';
    try{hash=new URL(link.getAttribute('href')||'',window.location.href).hash;}catch(_error){}
    if(!hash)return null;
    const section=document.getElementById(decodeURIComponent(hash.slice(1)));
    return section?{link:link,section:section}:null;
  }).filter(Boolean);
  if(!sectionLinks.length)return;

  let ticking=false;
  function updateSection(){
    ticking=false;
    const topbar=document.querySelector('.topbar');
    const offset=(topbar?topbar.getBoundingClientRect().height:0)+36;
    let selected=sectionLinks[0];
    for(const item of sectionLinks){
      if(item.section.getBoundingClientRect().top<=offset)selected=item;
      else break;
    }
    const nearBottom=window.innerHeight+window.scrollY>=document.documentElement.scrollHeight-4;
    if(nearBottom)selected=sectionLinks[sectionLinks.length-1];
    links.forEach(function(link){
      const active=link===selected.link;
      link.classList.toggle('active',active);
      if(active)link.setAttribute('aria-current','location');
      else link.removeAttribute('aria-current');
    });
  }
  function requestUpdate(){if(!ticking){ticking=true;window.requestAnimationFrame(updateSection);}}
  window.addEventListener('scroll',requestUpdate,{passive:true});
  window.addEventListener('resize',requestUpdate);
  window.addEventListener('hashchange',requestUpdate);
  sectionLinks.forEach(function(item){item.link.addEventListener('click',function(){
    links.forEach(function(link){link.classList.toggle('active',link===item.link);link.removeAttribute('aria-current');});
    item.link.setAttribute('aria-current','location');
  });});
  updateSection();
}

function initScrollToTop(){
  const button=document.createElement('button');
  button.type='button';
  button.className='scroll-to-top';
  button.setAttribute('aria-label','Scroll to top');
  button.title='Scroll to top';
  button.textContent='↑';
  document.body.appendChild(button);
  let ticking=false;
  function update(){ticking=false;button.classList.toggle('visible',window.scrollY>420);}
  window.addEventListener('scroll',function(){if(!ticking){ticking=true;window.requestAnimationFrame(update);}},{passive:true});
  button.addEventListener('click',function(){window.scrollTo({top:0,behavior:window.matchMedia('(prefers-reduced-motion: reduce)').matches?'auto':'smooth'});});
  update();
}

initSidebar();
initActiveNavigation();
initScrollToTop();
})();

(function(){
  const form = document.getElementById('config-form');
  if (!form) return;
  function toHex(value){
    let bytes;
    if (window.TextEncoder) {
      bytes = new TextEncoder().encode(value);
    } else {
      bytes = [];
      for (let i = 0; i < value.length; i++) bytes.push(value.charCodeAt(i) & 255);
    }
    let out = '';
    for (const b of bytes) out += b.toString(16).padStart(2, '0');
    return out;
  }
  function setHiddenRaw(id,name,value){
    let field = document.getElementById(id);
    if (!field) {
      field = document.createElement('input');
      field.type = 'hidden';
      field.id = id;
      field.name = name;
      form.appendChild(field);
    }
    field.value = value;
  }
  function setHex(name,value){setHiddenRaw(name+'_hex',name+'_hex',toHex(value));}
  function sectionKey(id){return String(id||'').replace(/-/g,'_');}
  function fieldChanged(element){
    if(!element||element.dataset.webuiInitial===undefined)return false;
    const type=(element.type||'').toLowerCase();
    const current=(type==='checkbox'||type==='radio')?(element.checked?'1':'0'):String(element.value==null?'':element.value);
    return current!==element.dataset.webuiInitial;
  }
  function sectionChanged(section){
    if(section.dataset.webuiDirty==='1')return true;
    return Array.from(section.querySelectorAll('input[name],select[name],textarea[name]')).some(fieldChanged);
  }
  form.addEventListener('submit', function(){
    setHiddenRaw('_config_protocol_field','_config_protocol','2');
    const allSections=Array.from(form.querySelectorAll('section.section[id]'));
    const dirtySections=allSections.filter(sectionChanged);
    dirtySections.forEach(section=>setHiddenRaw('_save_section_'+sectionKey(section.id),'_save_section_'+sectionKey(section.id),'1'));

    const dirtySet=new Set(dirtySections);
    allSections.forEach(section=>{
      if(dirtySet.has(section))return;
      section.querySelectorAll('input[name],select[name],textarea[name]').forEach(element=>{element.disabled=true;});
    });

    const wifiDirty=dirtySections.some(section=>section.id==='wifi');
    if(wifiDirty){
      for (let i = 1; i <= 5; i++) {
        const ssid = document.getElementById('wifi_ssid_' + i);
        const pass = document.getElementById('wifi_pass_' + i);
        if (ssid) setHex('wifi_ssid_' + i, ssid.value);
        if (pass) setHex('wifi_pass_' + i, pass.value);
      }
    }

    setHiddenRaw('_config_form_complete_field','_config_form_complete','1');
    form.appendChild(document.getElementById('_config_form_complete_field'));
  });
})();

(function(){
const form=document.getElementById('ota-form');
if(!form)return;
function otaBytesText(n){n=Number(n||0);if(n>=1048576)return(n/1048576).toFixed(2)+' MB';if(n>=1024)return(n/1024).toFixed(1)+' KB';return n+' B'}
form.addEventListener('submit',function(){const f=document.getElementById('firmware'),x=f&&f.files&&f.files[0],b=document.getElementById('ota-submit'),n=document.getElementById('ota-note');if(x&&x.size)this.action='/app/ota?size='+encodeURIComponent(x.size);if(b){b.disabled=true;b.textContent='Uploading...';}if(n)n.textContent=x?'Uploading '+otaBytesText(x.size)+'. Do not close this tab.':'Uploading. Do not close this tab.';});
})();

(function(){
if(!document.getElementById('fm-table-wrap'))return;
const qs=s=>document.querySelector(s);let cwd='/',parent='/',items=[],selected=null,editPath='';
function enc(v){return encodeURIComponent(v||'');}
function escapeHtml(s){return String(s||'').replace(/[&<>\"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','\"':'&quot;'}[c]));}
function status(msg,cls){const el=qs('#fm-status');el.textContent=msg||'';el.className='fm-status '+(cls||'');}
function api(path,opts){return fetch(path,Object.assign({cache:'no-store'},opts||{})).then(async r=>{let t=await r.text();let j;try{j=JSON.parse(t)}catch(e){j={ok:r.ok,error:t}}if(!r.ok||j.ok===false)throw new Error(j.error||('HTTP '+r.status));return j;});}
function icon(it){return it&&it.dir?'&#128193;':'&#128196;';}
function bytesText(n){n=Number(n||0);if(n>=1048576)return (n/1048576).toFixed(2)+' MB';if(n>=1024)return (n/1024).toFixed(1)+' KB';return n+' B';}
function modal(title,html,wide){qs('#fm-modal-title').innerHTML=title;qs('#fm-modal-body').innerHTML=html;qs('#fm-modal').classList.toggle('wide',!!wide);qs('#fm-backdrop').style.display='flex';}
function closeModal(){qs('#fm-backdrop').style.display='none';}
function selectedFile(quiet){if(!selected){if(!quiet)status('Select a file or folder first.','bad');return null;}return selected;}
function select(it){selected=it;document.querySelectorAll('.fm-row').forEach(r=>r.classList.toggle('selected',r.dataset.path===it.path));}
function render(){qs('#fm-path').textContent=cwd;const tb=qs('#fm-list');tb.innerHTML='';if(!items.length){tb.innerHTML='<tr><td colspan="3" class="fm-muted">Folder is empty. Right-click here to upload or create content.</td></tr>';return;}items.sort((a,b)=>(b.dir-a.dir)||a.name.localeCompare(b.name));for(const it of items){const tr=document.createElement('tr');tr.className='fm-row';tr.dataset.path=it.path;tr.innerHTML='<td class="fm-name">'+icon(it)+' '+escapeHtml(it.name)+'</td><td>'+(it.dir?'Folder':'File')+'</td><td class="fm-muted">'+escapeHtml(it.sizeText||'')+'</td>';tr.onclick=()=>select(it);tr.ondblclick=()=>{select(it);if(it.dir)load(it.path);else openEditor();};tr.oncontextmenu=e=>{e.preventDefault();select(it);showMenu(e.clientX,e.clientY,it);};tb.appendChild(tr);}}
function load(p){status('Loading...');api('/api/files/list?p='+enc(p||cwd)).then(j=>{cwd=j.path;parent=j.parent||'/';items=j.items||[];selected=null;render();status('');}).catch(e=>status(e.message,'bad'));}
function openDetails(){let it=selectedFile();if(!it)return;modal('Selected item','<div class="fm-spec-grid"><div class="fm-spec-key">Name</div><div class="fm-spec-val"><b>'+icon(it)+' '+escapeHtml(it.name)+'</b></div><div class="fm-spec-key">Path</div><div class="fm-spec-val mono">'+escapeHtml(it.path)+'</div><div class="fm-spec-key">Type</div><div class="fm-spec-val">'+(it.dir?'Folder':'File')+'</div><div class="fm-spec-key">Size</div><div class="fm-spec-val">'+escapeHtml(it.sizeText||'')+'</div></div><div class="fm-actions"><button class="btn btn-secondary btn-compact" id="fm-detail-open">Open</button><button class="btn btn-secondary btn-compact" id="fm-detail-download">Download</button><button class="btn btn-secondary btn-compact" id="fm-detail-edit">Edit text</button><button class="btn btn-secondary btn-compact" id="fm-detail-rename">Rename</button><button class="btn btn-secondary btn-compact" id="fm-detail-delete">Delete</button></div>',false);qs('#fm-detail-open').style.display=it.dir?'inline-flex':'none';qs('#fm-detail-download').style.display=it.dir?'none':'inline-flex';qs('#fm-detail-edit').style.display=it.dir?'none':'inline-flex';qs('#fm-detail-open').onclick=()=>{closeModal();load(it.path);};qs('#fm-detail-download').onclick=download;qs('#fm-detail-edit').onclick=openEditor;qs('#fm-detail-rename').onclick=rename;qs('#fm-detail-delete').onclick=del;}
function openUpload(){modal('Upload to this folder','<div class="fm-upload-box"><form id="fm-upload-form" method="POST" enctype="multipart/form-data"><div>Destination: <span class="mono">'+escapeHtml(cwd)+'</span></div><input type="file" id="fm-upload-file" name="file" accept=".zip,*/*" required><label class="fm-check"><input type="checkbox" id="fm-extract-zip"><span>Extract .zip package into this SD folder after upload. The uploaded .zip itself is removed after extraction.</span></label><div class="fm-actions"><button class="btn btn-secondary btn-compact" type="submit">Upload</button></div></form><div class="fm-note">Normal uploads overwrite a file with the same name. ZIP extraction supports regular stored/deflated ZIP files, creates folders, blocks unsafe paths like <span class="mono">../</span>, and overwrites matching files.</div><div class="fm-status" id="fm-upload-status"></div></div>',false);const input=qs('#fm-upload-file'),extract=qs('#fm-extract-zip'),st=qs('#fm-upload-status');input.onchange=()=>{if(input.files.length&&/\.zip$/i.test(input.files[0].name))extract.checked=true;};qs('#fm-upload-form').onsubmit=e=>{e.preventDefault();if(!input.files.length){st.textContent='Choose a file first.';st.className='fm-status bad';return;}let fd=new FormData();fd.append('file',input.files[0]);let doExtract=extract.checked||/\.zip$/i.test(input.files[0].name);st.textContent=doExtract?'Uploading ZIP package...':'Uploading...';st.className='fm-status';fetch('/api/files/upload?dir='+enc(cwd)+'&extract='+(doExtract?'1':'0'),{method:'POST',body:fd}).then(async r=>{let t=await r.text();let j=JSON.parse(t);if(!r.ok||j.ok===false)throw new Error(j.error||t);if(j.extracted){st.textContent='Extracted '+j.files+' file(s), '+j.dirs+' folder(s), '+bytesText(j.bytes)+' into '+cwd+'.';}else{st.textContent='Uploaded '+j.path+'.';}st.className='fm-status good';input.value='';load(cwd);}).catch(e=>{st.textContent=e.message;st.className='fm-status bad';});};}
function openEditor(){let it=selectedFile();if(!it||it.dir)return status('Select a file to edit.','bad');modal('Text editor','<div class="fm-note">Editing <span class="mono">'+escapeHtml(it.path)+'</span>. Max browser edit size: 64 KB.</div><textarea class="fm-editor" id="fm-editor" spellcheck="false" placeholder="Loading..."></textarea><div class="fm-actions"><button class="btn btn-secondary btn-compact" id="fm-editor-save" type="button">Save file</button></div><div class="fm-status" id="fm-editor-status">Loading...</div>',true);editPath=it.path;fetch('/api/files/read?p='+enc(it.path),{cache:'no-store'}).then(async r=>{let t=await r.text();if(!r.ok)throw new Error(t);qs('#fm-editor').value=t;qs('#fm-editor-status').textContent='Editing '+it.path;qs('#fm-editor-status').className='fm-status good';}).catch(e=>{qs('#fm-editor-status').textContent=e.message;qs('#fm-editor-status').className='fm-status bad';});qs('#fm-editor-save').onclick=save;}
function save(){if(!editPath)return;const body=new URLSearchParams();body.set('content',qs('#fm-editor').value);const st=qs('#fm-editor-status');st.textContent='Saving...';st.className='fm-status';fetch('/api/files/save?p='+enc(editPath),{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded;charset=UTF-8'},body}).then(async r=>{let t=await r.text();let j=JSON.parse(t);if(!r.ok||j.ok===false)throw new Error(j.error||t);st.textContent='Saved '+editPath;st.className='fm-status good';load(cwd);}).catch(e=>{st.textContent=e.message;st.className='fm-status bad';});}
function download(){let it=selectedFile();if(!it||it.dir)return status('Select a file to download.','bad');window.location='/api/files/download?p='+enc(it.path);}
function del(){let it=selectedFile();if(!it)return;if(!confirm('Delete '+it.path+' ?'))return;api('/api/files/delete?p='+enc(it.path),{method:'POST'}).then(()=>{status('Deleted '+it.path,'good');if(editPath===it.path)editPath='';closeModal();load(cwd);}).catch(e=>status(e.message,'bad'));}
function mkdir(){let name=prompt('New folder name');if(!name)return;const body=new URLSearchParams();body.set('dir',cwd);body.set('name',name);api('/api/files/mkdir',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded;charset=UTF-8'},body}).then(()=>load(cwd)).catch(e=>status(e.message,'bad'));}
function rename(){let it=selectedFile();if(!it)return;let name=prompt('New name',it.name);if(!name||name===it.name)return;const body=new URLSearchParams();body.set('p',it.path);body.set('name',name);api('/api/files/rename',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded;charset=UTF-8'},body}).then(()=>{closeModal();load(cwd);}).catch(e=>status(e.message,'bad'));}
function showMenu(x,y,it){const m=qs('#fm-context');m.style.display='block';m.style.left=Math.max(8,Math.min(x,window.innerWidth-245))+'px';m.style.top=Math.max(8,Math.min(y,window.innerHeight-310))+'px';let has=!!it;m.querySelector('[data-act=details]').style.display=has?'block':'none';m.querySelector('[data-act=editor]').style.display=has&&!it.dir?'block':'none';m.querySelector('[data-act=open]').style.display=has&&it.dir?'block':'none';m.querySelector('[data-act=download]').style.display=has&&!it.dir?'block':'none';m.querySelector('[data-act=rename]').style.display=has?'block':'none';m.querySelector('[data-act=delete]').style.display=has?'block':'none';}
document.addEventListener('click',()=>qs('#fm-context').style.display='none');qs('#fm-context').onclick=e=>{let b=e.target.closest('button');if(!b)return;let a=b.dataset.act;if(a==='details')openDetails();if(a==='upload')openUpload();if(a==='editor')openEditor();if(a==='open'&&selected&&selected.dir)load(selected.path);if(a==='download')download();if(a==='rename')rename();if(a==='delete')del();};qs('#fm-table-wrap').oncontextmenu=e=>{if(e.target.closest('.fm-row'))return;e.preventDefault();showMenu(e.clientX,e.clientY,null);};qs('#fm-modal-close').onclick=closeModal;qs('#fm-backdrop').onclick=e=>{if(e.target.id==='fm-backdrop')closeModal();};document.addEventListener('keydown',e=>{if(e.key==='Escape'){closeModal();qs('#fm-context').style.display='none';}});
qs('#fm-up').onclick=()=>load(parent);qs('#fm-refresh').onclick=()=>load(cwd);qs('#fm-new-folder').onclick=mkdir;qs('#fm-upload-open').onclick=openUpload;qs('#fm-details-open').onclick=openDetails;qs('#fm-editor-open').onclick=openEditor;load('/');
})();

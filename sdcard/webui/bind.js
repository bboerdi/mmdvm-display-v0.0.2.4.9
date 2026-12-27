(function(){
'use strict';

const themeKeys=new Set(['bg','panel','panel2','border','text','subtext','accent','good','warn','bad','live','rx','tx','tabIdle','tabActive']);
const htmlEscape=value=>String(value==null?'':value).replace(/[&<>"']/g,ch=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[ch]));
const boolValue=value=>value===true||value===1||value==='1'||String(value).toLowerCase()==='true'||String(value).toLowerCase()==='yes'||String(value).toLowerCase()==='on';
const own=(object,key)=>Object.prototype.hasOwnProperty.call(object||{},key);
let state={config:{},runtime:{}};
let cfg={};
let stateLoading=true;

function isConfigSaveForm(form){
  if(!form)return false;
  const action=form.getAttribute('action')||'';
  if(action==='/import'||action==='/app/ota'||action.startsWith('/api/files/'))return false;
  return String(form.getAttribute('method')||'GET').toUpperCase()==='POST';
}

function setConfigFormsLoading(loading){
  stateLoading=Boolean(loading);
  document.querySelectorAll('form').forEach(form=>{
    if(!isConfigSaveForm(form))return;
    form.querySelectorAll('button[type="submit"],input[type="submit"]').forEach(button=>{button.disabled=stateLoading;});
  });
}

function markEditedSection(element){
  if(!element)return;
  if(element.name)element.dataset.webuiDirty='1';
  const section=element.closest&&element.closest('section.section[id]');
  if(section)section.dataset.webuiDirty='1';
}
document.addEventListener('input',event=>markEditedSection(event.target),true);
document.addEventListener('change',event=>markEditedSection(event.target),true);
document.addEventListener('submit',event=>{
  if(stateLoading&&isConfigSaveForm(event.target))event.preventDefault();
},true);

function normalizeConfig(raw){
  const out=Object.assign({mmdvm_enabled:true,svxlink_dashboard:'legacy'},raw||{});
  if(!('svxlink_dl3el_host' in out)){
    out.svxlink_dl3el_host=out.svxlink_dc9vq_host||'';
    out.svxlink_dc9vq_host='';
    if(out.svxlink_dashboard==='dc9vq') out.svxlink_dashboard='dl3el';
  }
  if(['2.5','Dashboard 2.5 (DC9VQ)'].includes(out.svxlink_dashboard)) out.svxlink_dashboard='dl3el';
  out.theme=Object.assign({},(raw&&raw.theme)||{});
  let wifi=Array.isArray(out.wifi_profiles)?out.wifi_profiles:(Array.isArray(out.wifi)?out.wifi:[]);
  if(!wifi.length&&(out.wifi_ssid||out.wifi_pass))wifi=[{ssid:out.wifi_ssid||'',pass:out.wifi_pass||''}];
  out.__wifi=[];
  for(let i=0;i<5;i++){
    const item=wifi[i]||{};
    out.__wifi.push({
      ssid:item.ssid==null?'':String(item.ssid),
      pass:item.password!=null?String(item.password):(item.pass==null?'':String(item.pass))
    });
  }
  out.quick_actions=Array.isArray(out.quick_actions)?out.quick_actions:[];
  out.svxlink_actions=Array.isArray(out.svxlink_actions)?out.svxlink_actions:[];
  out.dvswitch_actions=Array.isArray(out.dvswitch_actions)?out.dvswitch_actions:[];
  return out;
}

function resolveField(name){
  if(own(cfg,name))return cfg[name];
  if(themeKeys.has(name)&&own(cfg.theme,name))return cfg.theme[name];

  let match=name.match(/^wifi_(ssid|pass)_(\d+)$/);
  if(match){
    const item=cfg.__wifi[Number(match[2])-1]||{};
    return item[match[1]]==null?'':item[match[1]];
  }

  match=name.match(/^quick_action_(\d+)_(enabled|use_sudo|label|command)$/);
  if(match){
    const item=cfg.quick_actions[Number(match[1])-1]||{};
    return item[match[2]];
  }

  match=name.match(/^(svxlink|dvswitch)_action_(\d+)_(enabled|sudo|label|command)$/);
  if(match){
    const list=match[1]==='svxlink'?cfg.svxlink_actions:cfg.dvswitch_actions;
    const item=list[Number(match[2])-1]||{};
    const key=match[3]==='sudo'?'use_sudo':match[3];
    return item[key];
  }
  return undefined;
}

function configureStartPageOptions(){
  const select=document.querySelector('select[name="start_page_after_boot"]');
  if(!select)return;
  const allowed=new Set(boolValue(cfg.mmdvm_enabled)?['mmdvm_live','mmdvm_last']:[]);
  if(boolValue(cfg.dvswitch_enabled)){allowed.add('dvswitch_live');allowed.add('dvswitch_last');}
  if(boolValue(cfg.svxlink_enabled)){allowed.add('svxlink_live');allowed.add('svxlink_last');}
  if(boolValue(cfg.aprs_enabled))allowed.add('aprs_live');
  if(boolValue(cfg.weather_enabled))allowed.add('weather_live');
  if(boolValue(cfg.hamqsl_enabled))allowed.add('hamqsl_live');
  if(boolValue(cfg.adsb_enabled))allowed.add('adsb_live');
  if(boolValue(cfg.screen_mirror_enabled))allowed.add('screen_mirror');
  Array.from(select.options).forEach(option=>{if(!allowed.has(option.value))option.remove();});
}

function populateFields(){
  configureStartPageOptions();
  document.querySelectorAll('input[name],select[name],textarea[name]').forEach(element=>{
    const name=element.name||'';
    if(!name||name==='config_file'||name==='firmware'||name.startsWith('mode_'))return;
    if(element.dataset.webuiDirty==='1')return;
    const value=resolveField(name);
    if(value===undefined)return;
    const type=(element.type||'').toLowerCase();
    if(type==='checkbox'||type==='radio'){
      element.checked=boolValue(value);
    }else if(element.tagName==='SELECT'){
      const candidate=String(value==null?'':value);
      if(Array.from(element.options).some(option=>option.value===candidate))element.value=candidate;
    }else{
      element.value=value==null?'':String(value);
    }
  });

  themeKeys.forEach(name=>{
    const text=document.getElementById(name);
    const picker=document.getElementById(name+'_picker');
    const value=resolveField(name);
    if(value===undefined)return;
    if(text)text.value=String(value);
    if(picker&&/^#[0-9a-f]{6}$/i.test(String(value)))picker.value=String(value);
  });

  const themeColor=document.getElementById('theme_color');
  if(themeColor&&cfg.theme_color!=null)themeColor.value=String(cfg.theme_color);

  document.querySelectorAll('#config-form input[name],#config-form select[name],#config-form textarea[name]').forEach(element=>{
    const type=(element.type||'').toLowerCase();
    element.dataset.webuiInitial=(type==='checkbox'||type==='radio')?(element.checked?'1':'0'):String(element.value==null?'':element.value);
  });
}

function setStatusValue(label,value){
  document.querySelectorAll('.status-row').forEach(row=>{
    const key=row.querySelector('.status-key');
    const val=row.querySelector('.status-val');
    if(key&&val&&key.textContent.trim()===label)val.textContent=value==null?'':String(value);
  });
}

function updateCommonStatus(){
  const runtime=state.runtime||{};
  const callsign=runtime.callsign||cfg.device_callsign||'MMDVM';
  const values={
    'Device IP':runtime.ip||'not connected',
    'Device':runtime.device||'Unknown',
    'Backend':runtime.backend||cfg.backend||'Pi-Star',
    'MMDVM Host':cfg.pistar_host||'',
    'Hotspot':cfg.pistar_host||'',
    'DVSwitch Host':cfg.dvswitch_host||'',
    'SVXLink Host':cfg.svxlink_dashboard==='dc9vq' ? (cfg.svxlink_dc9vq_host||'') : ((cfg.svxlink_dashboard==='dl3el' && cfg.svxlink_dl3el_host)||cfg.svxlink_host||''),
    'APRS':boolValue(cfg.aprs_enabled)?'Enabled':'Disabled',
    'HAMQSL':boolValue(cfg.hamqsl_enabled)?'Enabled':'Disabled',
    'Callsign':callsign,
    'Build':runtime.build||'Unknown'
  };
  Object.keys(values).forEach(key=>setStatusValue(key,values[key]));

  const brandSub=document.querySelector('.brand-sub');
  if(brandSub&&runtime.version)brandSub.textContent='Version '+runtime.version+' by 13MAD86 / Martin';
  document.querySelectorAll('.hero-pill').forEach(pill=>pill.textContent='Active callsign: '+callsign);
  const accent=cfg.theme_color||(cfg.theme&&cfg.theme.accent)||'#35C2FF';
  document.documentElement.style.setProperty('--accent',accent);
}

function updateSetupWarning(){
  if(document.body.dataset.webuiPage!=='index'||!state.runtime||!state.runtime.setup_required)return;
  const hero=document.querySelector('.hero-card');
  if(!hero||document.getElementById('runtime-setup-warning'))return;
  const box=document.createElement('div');
  box.id='runtime-setup-warning';
  box.className='alert-card';
  const reason=state.runtime.config_ok?'Wi-Fi could not connect with the saved settings.':'No valid config was found yet.';
  box.innerHTML='<strong>Setup required.</strong><p>'+htmlEscape(reason)+'</p><p>Please complete the setup on this page and save it before normal operation starts.</p>';
  hero.insertAdjacentElement('afterend',box);
}

function updateTrafficAvailability(){
  const supported=boolValue((state.runtime||{}).traffic_supported);
  const section=document.getElementById('traffic');
  if(section)section.hidden=!supported;
  document.querySelectorAll('a[href="#traffic"]').forEach(link=>{link.hidden=!supported;});
}

function updateTrafficStatus(){
  const note=document.getElementById('traffic-runtime-note');
  if(!note)return;
  const runtime=state.runtime||{};
  if(!boolValue(runtime.traffic_supported))return;
  if(!boolValue(cfg.traffic_enabled)){
    note.textContent='Traffic footer is disabled.';
    return;
  }
  const source=runtime.traffic_location_source||'Waiting';
  const text=runtime.traffic_text||'Waiting for the first Autobahn traffic update.';
  note.innerHTML='<strong>Active coordinate source:</strong> '+htmlEscape(source)+'<br><strong>Current footer:</strong> '+htmlEscape(text);
}

function updateQuickActionCards(){
  document.querySelectorAll('.quick-card').forEach(card=>{
    const labelInput=card.querySelector('input[name$="_label"]');
    const commandInput=card.querySelector('input[name$="_command"]');
    const run=card.querySelector('.quick-run');
    if(!labelInput||!commandInput||!run)return;
    const prefix=labelInput.name.replace(/label$/,'');
    if(!prefix.startsWith('quick_action_'))return;
    const match=prefix.match(/^quick_action_(\d+)_$/);
    const slot=match?Number(match[1]):0;
    const ready=labelInput.value.trim()&&commandInput.value.trim();
    run.innerHTML='';
    const note=document.createElement('span');
    note.className='mini-note';
    note.style.margin='0';
    note.textContent=ready?'Ready: '+labelInput.value.trim():'Fill in a label and command, then save the config to enable this preset.';
    run.appendChild(note);
    if(ready&&slot){
      const link=document.createElement('a');
      link.className='btn btn-secondary btn-compact';
      link.href='/quick-action?slot='+slot;
      link.innerHTML='&#9654; Run now';
      run.appendChild(link);
    }
  });
}

function updateScreenMirrorUrl(){
  if(document.body.dataset.webuiPage!=='screen-mirror')return;
  const runtime=state.runtime||{};
  const host=runtime.ip&&runtime.ip!=='not connected'?runtime.ip:'&lt;display-ip&gt;';
  const port=cfg.screen_mirror_port||81;
  document.querySelectorAll('.mini-note').forEach(note=>{
    if(note.textContent.includes('Current receiver URL:'))note.innerHTML='Current receiver URL: <span class="mono">ws://'+host+':'+htmlEscape(port)+'</span>';
  });
}

function updateTargetOverview(){
  if(document.body.dataset.webuiPage!=='target-lists')return;
  document.querySelectorAll('#target-list-overview .quick-card').forEach(card=>{
    const title=card.querySelector('h3');
    const note=card.querySelector('.mini-note');
    if(!title||!note)return;
    if(title.textContent.trim()==='Lookup status')note.innerHTML='<strong>'+(boolValue(cfg.target_list_lookup_enabled)?'Enabled':'Disabled')+'</strong><br>When enabled, the display checks SD files before falling back to built-in names or raw numbers.';
    if(title.textContent.trim()==='Network status')note.innerHTML='<strong>'+((state.runtime||{}).wifi_connected?'Connected':'Not connected')+'</strong><br>Network is only needed when you press the manual update button.';
  });
}

function targetSourceUrl(mode){
  const key={dmr:'target_list_dmr_url',dstar:'target_list_dstar_url',ysf:'target_list_ysf_url',p25:'target_list_p25_url',nxdn:'target_list_nxdn_url'}[mode];
  if(key&&cfg[key])return cfg[key];
  const base=String(cfg.target_list_base_url||'https://w0chp.radio/digital-radio-lists/').replace(/\/?$/,'/');
  const suffix={dmr:'brandmeister-talkgroups/',dstar:'xlx-reflectors/',ysf:'ysf-reflectors/',p25:'p25-reflectors/',nxdn:'nxdn-reflectors/'}[mode]||'';
  return base+suffix;
}

async function updateTargetListTable(){
  if(document.body.dataset.webuiPage!=='target-lists')return;
  const rows=Array.from(document.querySelectorAll('#target-list-files tbody tr'));
  let items=[];
  try{
    const response=await fetch('/api/files/list?p=%2Flookup',{cache:'no-store'});
    const data=await response.json();
    if(response.ok&&data&&data.ok!==false)items=Array.isArray(data.items)?data.items:[];
  }catch(_error){}
  rows.forEach(row=>{
    const cells=row.querySelectorAll('td');
    if(cells.length<4)return;
    const mode=(cells[0].textContent||'').trim().toLowerCase().replace('dstar','dstar');
    const filename=(cells[1].textContent||'').trim().split('/').pop().toLowerCase();
    const found=items.find(item=>!item.dir&&String(item.name||'').toLowerCase()===filename);
    cells[2].textContent=found?'Available'+(found.sizeText?' · '+found.sizeText:''):'Missing';
    cells[3].textContent=targetSourceUrl(mode);
  });
}

function rebuildStatusBox(box,rows){
  if(!box)return;
  box.innerHTML='';
  rows.forEach(pair=>{
    const row=document.createElement('div');
    row.className='status-row';
    row.innerHTML='<span class="status-key">'+htmlEscape(pair[0])+'</span><span class="status-val">'+htmlEscape(pair[1])+'</span>';
    box.appendChild(row);
  });
}

function updateOtaStatus(){
  if(document.body.dataset.webuiPage!=='ota')return;
  const firstSection=document.querySelector('main.content section.section');
  const box=firstSection&&firstSection.querySelector('.status-box');
  const ota=(state.runtime||{}).ota||{};
  if(ota.desktop){
    rebuildStatusBox(box,[['OTA status','Desktop simulator']]);
  }else{
    const rows=[['Flash chip',ota.flash_chip||'Unknown'],['Sketch size',ota.sketch_size||'Unknown'],['OTA free space',ota.free_space||'Unknown']];
    rows.push(['OTA partition',ota.partition||'Unknown']);
    rebuildStatusBox(box,rows);
  }
}

function attachColorPairs(){
  document.querySelectorAll('input[type="color"][id$="_picker"]').forEach(picker=>{
    const text=document.getElementById(picker.id.replace(/_picker$/,''));
    if(!text)return;
    picker.addEventListener('input',()=>{text.value=picker.value;});
    text.addEventListener('input',()=>{if(/^#[0-9a-f]{6}$/i.test(text.value))picker.value=text.value;});
  });
}

function renderMessageFromQuery(){
  const query=new URLSearchParams(location.search);
  if(query.get('message')!=='1'&&document.body.dataset.webuiPage!=='message')return false;
  const main=document.querySelector('main.content');
  if(!main)return true;
  const error=query.get('error')==='1';
  const title=query.get('title')||'Result';
  const lead=query.get('lead')||'';
  const detail=query.get('detail')||'';
  main.innerHTML='<div class="page-head"><div><h1>'+(error?'&#9888; ':'&#10003; ')+htmlEscape(title)+'</h1><div class="page-sub">'+htmlEscape(lead)+'</div></div></div>'+
    '<section class="section"><div class="section-body">'+(error?'<div class="alert-card"><strong>Action failed.</strong></div>':'')+
    (detail?'<div class="mini-note" style="font-size:14px">'+htmlEscape(detail)+'</div>':'')+
    '<div class="footer-actions" style="justify-content:flex-start;margin-top:18px"><a class="btn btn-secondary" href="/">Back to configuration</a></div></div></section>';
  return true;
}

function showStateError(error){
  const main=document.querySelector('main.content');
  if(!main)return;
  const box=document.createElement('div');
  box.className='alert-card';
  box.innerHTML='<strong>Could not load the live configuration.</strong><p>'+htmlEscape(error&&error.message?error.message:error)+'</p><p>The page itself is loaded from the SD card. Check <span class="mono">/api/webui/state</span> and <span class="mono">/config.json</span>.</p>';
  main.insertBefore(box,main.firstChild);
}

async function boot(){
  const messagePage=renderMessageFromQuery();
  setConfigFormsLoading(true);
  try{
    const response=await fetch('/api/webui/state',{cache:'no-store'});
    const text=await response.text();
    if(!response.ok)throw new Error(text||('HTTP '+response.status));
    state=JSON.parse(text);
    cfg=normalizeConfig(state.config||{});
    updateTrafficAvailability();
    updateCommonStatus();
    if(!messagePage){
      populateFields();
      const svxDashboard=document.getElementById('svxlink_dashboard');
      if(svxDashboard){
        const alpine=document.getElementById('svxlink_dc9vq_host');
        const updateAlpineLinks=()=>{
          const home=document.getElementById('alpine-home'), feed=document.getElementById('alpine-feed');
          if(!home || !feed || !alpine) return;
          home.removeAttribute('href');
          feed.removeAttribute('href');
          const raw=alpine.value.trim();
          if(!raw) return;
          try {
            const url=new URL(/^https?:\/\//i.test(raw)?raw:'http://'+raw);
            if(url.username || url.password) return;
            let path=url.pathname.replace(/\/+$/,'').replace(/\/(index|api)\.php$/,'');
            if(!path || path.endsWith('/display-json.php')) path='/dashboard';
            home.href=url.origin+path+'/';
            feed.href=home.href+'api.php';
          } catch(_) { /* Incomplete address */ }
        };
        if(alpine) alpine.addEventListener('input',updateAlpineLinks);
        const showDashboardFields=()=>{
          updateAlpineLinks();
          // Retain all profiles in the form so the inactive one survives a save.
          document.querySelectorAll('[data-svx-dashboard]').forEach(row=>{
            row.style.display=row.dataset.svxDashboard.split(' ').includes(svxDashboard.value)?'':'none';
          });
        };
        svxDashboard.addEventListener('change',showDashboardFields);
        showDashboardFields();
      }
      const backend = document.querySelector('select[name="backend"]');
      if (backend) {
        const host = document.getElementById('pistar_host');
        const updateLinks = () => {
          const raw = host.value.trim();
          const control = document.getElementById('os-control-status');
          if (control) {
            const saved = raw === String(cfg.pistar_host||'').trim();
            control.textContent = !saved ? 'Save the host to check mode control.' :
              state.runtime?.mcp_control_configured ? 'Direct mode profile loaded.' :
              'Monitoring with Admin shortcut.';
          }
          for (const path of ['admin','links']) {
            const link = document.getElementById('os-'+path);
            if (!link) continue;
            link.removeAttribute('href');
            if (!raw) continue;
            try {
              const url = new URL(/^https?:\/\//i.test(raw) ? raw : 'https://'+raw);
              if (!url.username && !url.password && url.pathname==='/' && !url.search && !url.hash)
                link.href=url.origin+'/'+path+(path==='admin'?'#modes':'');
            } catch (_) { /* Wait for a complete host. */ }
          }
        };
        host.addEventListener('input',updateLinks);
        updateLinks();
        const updateBackend = () => {
          const os = backend.value === 'Pi-Star OS';
          document.getElementById('pistar-os-help').hidden = !os;
          // Keep the existing SSH values intact when switching backends.
          document.querySelectorAll('#mmdvm [name^="pistar_ssh_"],#touch_mode_ssh_enabled').forEach(field => {
            field.closest('.form-row').style.display = os ? 'none' : '';
          });
          document.querySelectorAll('#quick-actions, a[href="#quick-actions"]').forEach(item => {
            item.style.display = os ? 'none' : '';
          });
        };
        backend.addEventListener('change', updateBackend);
        updateBackend();
      }
      updateSetupWarning();
      updateTrafficStatus();
      updateQuickActionCards();
      updateScreenMirrorUrl();
      updateTargetOverview();
      updateOtaStatus();
      attachColorPairs();
      updateTargetListTable();
    }
    setConfigFormsLoading(false);
  }catch(error){
    setConfigFormsLoading(false);
    showStateError(error);
  }
}

if(document.readyState==='loading')document.addEventListener('DOMContentLoaded',boot);
else boot();
})();

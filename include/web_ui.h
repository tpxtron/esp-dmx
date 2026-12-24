#pragma once

// Single-file web page (HTML+CSS+JS) served directly from flash, no
// filesystem upload and no internet connection required (no external
// resources). Realtime channel control goes over a WebSocket for minimum
// latency; fixture/Wi-Fi/OTA management uses plain REST calls.
static const char INDEX_HTML[] PROGMEM = R"HTMLDOC(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1">
<title>ESP32 DMX Controller</title>
<style>
  :root{
    --bg:#14161a; --panel:#1e2127; --panel2:#262a32; --border:#33383f;
    --text:#e8e9ec; --muted:#9aa1ab; --accent:#ff9d1f; --accent2:#3fa9f5;
    --danger:#e05a5a; --ok:#4caf6a;
  }
  *{box-sizing:border-box;}
  body{
    margin:0; background:var(--bg); color:var(--text);
    font-family:-apple-system,Segoe UI,Roboto,Helvetica,Arial,sans-serif;
    padding-bottom:60px;
  }
  header{
    background:var(--panel); border-bottom:1px solid var(--border);
    padding:14px 16px; position:sticky; top:0; z-index:10;
    display:flex; align-items:center; justify-content:space-between; flex-wrap:wrap; gap:8px;
  }
  header h1{font-size:18px; margin:0; letter-spacing:.5px;}
  header h1 span{color:var(--accent);}
  #status{font-size:12px; color:var(--muted); text-align:right; line-height:1.5;}
  #status b{color:var(--text);}
  .dot{display:inline-block; width:8px; height:8px; border-radius:50%; margin-right:5px;}
  .dot.on{background:var(--ok);} .dot.off{background:var(--danger);}

  nav{display:flex; gap:4px; padding:10px 16px 0; flex-wrap:wrap;}
  nav button{
    background:var(--panel); color:var(--muted); border:1px solid var(--border);
    padding:9px 16px; border-radius:8px 8px 0 0; cursor:pointer; font-size:14px;
    border-bottom:none;
  }
  nav button.active{background:var(--panel2); color:var(--text); font-weight:600;}

  main{padding:16px; max-width:960px; margin:0 auto;}
  section{display:none;}
  section.active{display:block;}

  .card{
    background:var(--panel2); border:1px solid var(--border); border-radius:10px;
    padding:16px; margin-bottom:16px;
  }
  .card h2{margin:0 0 12px; font-size:15px; color:var(--muted); text-transform:uppercase; letter-spacing:.5px;}

  .row{display:flex; gap:10px; flex-wrap:wrap; align-items:flex-end;}
  .field{display:flex; flex-direction:column; gap:4px;}
  .field label{font-size:12px; color:var(--muted);}
  input[type=text], input[type=number], input[type=password], input[type=file], select{
    background:var(--bg); border:1px solid var(--border); color:var(--text);
    padding:9px 10px; border-radius:6px; font-size:14px; width:100%;
  }
  input[type=number]{width:100px;}

  .channel-row{display:flex; gap:8px; align-items:center; margin-bottom:6px;}
  .channel-row input[type=text]{flex:1;}
  .channel-row .chnum{font-size:12px; color:var(--muted); font-family:monospace; width:26px; flex-shrink:0;}
  .channel-row button{
    background:transparent; border:1px solid var(--border); color:var(--muted);
    border-radius:6px; padding:6px 10px; cursor:pointer; font-size:12px; flex-shrink:0;
  }

  button.btn{
    background:var(--accent2); color:#0a0a0a; border:none; border-radius:6px;
    padding:10px 16px; font-size:14px; font-weight:600; cursor:pointer;
  }
  button.btn.secondary{background:var(--border); color:var(--text);}
  button.btn.danger{background:var(--danger); color:#fff;}
  button.btn.warn{background:var(--accent); color:#0a0a0a;}
  button.btn:active{filter:brightness(0.9);}
  button.btn:disabled{opacity:.5; cursor:default;}

  .global-actions{display:flex; gap:10px; margin-bottom:16px; flex-wrap:wrap; align-items:center;}

  .fixture{border:1px solid var(--border); border-radius:8px; padding:12px; margin-bottom:12px; background:var(--bg);}
  .fixture-head{display:flex; justify-content:space-between; align-items:center; flex-wrap:wrap; gap:8px; margin-bottom:10px;}
  .fixture-head .name{font-weight:600;}
  .fixture-head .addr{font-size:12px; color:var(--muted); font-family:monospace;}
  .fixture-actions{display:flex; gap:6px;}
  .fixture-actions button{
    background:transparent; border:1px solid var(--border); color:var(--muted);
    border-radius:6px; padding:5px 9px; cursor:pointer; font-size:12px;
  }
  .channels{display:grid; grid-template-columns:repeat(auto-fill,minmax(110px,1fr)); gap:10px;}
  .channel{background:var(--panel2); border-radius:6px; padding:8px; text-align:center;}
  .channel .lbl{font-size:11px; color:var(--muted); margin-bottom:4px;}
  .channel .val{font-size:13px; font-weight:600; margin-top:4px; color:var(--accent2);}
  input[type=range]{width:100%; accent-color: var(--accent2);}

  .empty{color:var(--muted); font-size:13px; text-align:center; padding:20px 0;}
  .msg{font-size:13px; margin-top:8px;}
  .msg.error{color:var(--danger);}
  .msg.ok{color:var(--ok);}

  table.raw{width:100%; border-collapse:collapse; font-size:13px;}
  table.raw th, table.raw td{text-align:left; padding:4px; border-bottom:1px solid var(--border);}

  progress{width:100%; height:18px; accent-color:var(--accent2);}
</style>
</head>
<body>

<header>
  <h1>ESP32 <span>DMX</span> Controller</h1>
  <div id="status">loading status...</div>
</header>

<nav>
  <button class="tab active" data-tab="profiles">Profiles</button>
  <button class="tab" data-tab="fixtures">Fixtures</button>
  <button class="tab" data-tab="raw">Raw channel</button>
  <button class="tab" data-tab="presets">Presets</button>
  <button class="tab" data-tab="effects">Effects</button>
  <button class="tab" data-tab="chases">Chases</button>
  <button class="tab" data-tab="wifi">Wi-Fi</button>
  <button class="tab" data-tab="artnet">Art-Net</button>
  <button class="tab" data-tab="ota">Firmware</button>
</nav>

<main>

  <div class="global-actions">
    <span class="dot off" id="ws-dot"></span><span id="ws-label" style="font-size:12px;color:var(--muted);">connecting...</span>
    <button class="btn danger" onclick="sendWs({a:'bo'})">Blackout</button>
    <button class="btn warn" onclick="sendWs({a:'fo'})">Full ON</button>
  </div>

  <section id="tab-profiles" class="active">
    <div class="card">
      <h2 id="profile-form-title">New fixture profile</h2>
      <p style="color:var(--muted); font-size:13px;">
        A profile is a reusable template — like an entry in a real console's
        fixture library. Give each channel a name (Red, Green, Dimmer,
        Pan...); you'll pick this profile when patching a fixture below.
      </p>
      <div class="row">
        <div class="field" style="flex:1; min-width:200px;">
          <label>Profile name</label><input type="text" id="profile-name" placeholder="e.g. Generic RGBW">
        </div>
      </div>
      <div class="field" style="margin-top:10px;">
        <label>Channels (in order)</label>
        <div id="profile-channels"></div>
        <button class="btn secondary" style="margin-top:8px; align-self:flex-start;" onclick="addChannelRow()">+ Add channel</button>
      </div>
      <div class="row" style="margin-top:12px;">
        <button class="btn" id="profile-save-btn" onclick="saveProfile()">Save profile</button>
        <button class="btn secondary" id="profile-cancel-btn" onclick="cancelProfileEdit()" style="display:none;">Cancel edit</button>
      </div>
      <div id="profile-msg" class="msg"></div>
    </div>

    <div class="card">
      <h2>Fixture library</h2>
      <p style="color:var(--muted); font-size:13px;">
        Search the <a href="https://open-fixture-library.org" target="_blank" rel="noopener" style="color:var(--accent2);">Open Fixture Library</a>.
        The search loads data from the internet (cdn.jsdelivr.net), so your
        phone or computer needs a connection. Without one, load a fixture JSON
        file you downloaded earlier.
      </p>
      <div class="row">
        <div class="field" style="flex:1; min-width:200px;"><label for="lib-search">Manufacturer or model</label>
          <input type="text" id="lib-search" placeholder="e.g. stairville par" oninput="searchLibrary()"></div>
        <div class="field"><label for="lib-file">Or load a JSON file</label>
          <input type="file" id="lib-file" accept=".json" onchange="loadLibraryFile(this)"></div>
      </div>
      <div id="lib-results" style="display:flex; flex-wrap:wrap; gap:6px; margin-top:8px;"></div>
      <div id="lib-device" style="display:none; margin-top:12px;">
        <div class="row">
          <div class="field" style="flex:1; min-width:200px;"><label for="lib-mode" id="lib-name"></label>
            <select id="lib-mode" onchange="previewLibraryMode()"></select></div>
          <button class="btn" id="lib-install" onclick="installLibraryMode()">Install</button>
        </div>
        <div id="lib-preview" style="font-size:12px; color:var(--muted); margin-top:8px;"></div>
      </div>
      <div id="lib-msg" class="msg" role="status"></div>
    </div>

    <div id="profiles-list"></div>
  </section>

  <section id="tab-fixtures">
    <div class="card">
      <h2>New fixture</h2>
      <div class="row">
        <div class="field"><label>Name</label><input type="text" id="fx-name" placeholder="e.g. Stage left RGB PAR"></div>
        <div class="field"><label>Address (1-512)</label><input type="number" id="fx-address" min="1" max="512" value="1"></div>
        <div class="field" style="flex:1; min-width:200px;">
          <label>Profile</label>
          <select id="fx-profile"></select>
        </div>
        <button class="btn" onclick="addFixture()">Add</button>
      </div>
      <div id="fx-msg" class="msg"></div>
    </div>

    <div id="fixtures-list"></div>
  </section>

  <section id="tab-raw">
    <div class="card">
      <h2>Direct channel control</h2>
      <div class="row">
        <div class="field"><label>Channel (1-512)</label><input type="number" id="raw-channel" min="1" max="512" value="1"></div>
        <div class="field" style="flex:1; min-width:200px;">
          <label>Value: <span id="raw-value-lbl">0</span></label>
          <input type="range" id="raw-value" min="0" max="255" value="0"
            oninput="document.getElementById('raw-value-lbl').textContent=this.value; liveSetRaw();">
        </div>
      </div>
    </div>

    <div class="card">
      <h2>Active channels (value &gt; 0)</h2>
      <table class="raw" id="raw-table">
        <thead><tr><th>Channel</th><th>Value</th></tr></thead>
        <tbody></tbody>
      </table>
      <div class="empty" id="raw-empty">No active channels</div>
    </div>
  </section>

  <section id="tab-presets">
    <div class="card">
      <h2>Save current state as preset</h2>
      <p style="color:var(--muted); font-size:13px;">
        Captures all 512 channels as they are right now (like a scene/cue on
        a real console). Recall it later to instantly restore this look.
      </p>
      <div class="row">
        <div class="field" style="flex:1; min-width:200px;">
          <label>Name</label><input type="text" id="preset-name" placeholder="e.g. Warm wash">
        </div>
        <button class="btn" onclick="savePreset()">Save current as new preset</button>
      </div>
      <div id="preset-msg" class="msg"></div>
    </div>

    <div id="presets-list"></div>
  </section>

  <section id="tab-effects">
    <div class="card">
      <h2>Effects</h2>
      <p style="color:var(--muted); font-size:13px;">
        Calculated on the controller itself; keeps running without a browser
        and resumes after a reboot. Stop keeps the last look, Blackout stops
        and goes dark.
      </p>
      <div class="row">
        <div class="field"><label for="fx2-effect">Effect</label>
          <select id="fx2-effect" onchange="selectEffect(this.value)">
            <option value="static">Static color</option>
            <option value="cycle">Color cycle</option>
            <option value="fade">Fade</option>
            <option value="chase">Chase</option>
            <option value="running">Running light</option>
            <option value="rainbow">Rainbow</option>
            <option value="custom">Custom chase</option>
          </select>
        </div>
        <div class="field"><label for="fx2-chase">Chase</label>
          <select id="fx2-chase" onchange="sendEffect({effect: 'custom', chase: Number(this.value)})"></select>
        </div>
        <button class="btn" onclick="sendEffect({running: true})">Start</button>
        <button class="btn secondary" onclick="sendEffect({running: false})">Stop</button>
        <span id="fx2-state" role="status" style="font-size:13px; color:var(--muted);"></span>
      </div>
      <div class="row" style="margin-top:12px;">
        <div class="field"><label for="fx2-speed">Step / transition time (ms)</label>
          <input type="number" id="fx2-speed" min="100" max="60000" step="100" onchange="sendEffect({speedMs: Number(this.value)})"></div>
        <div class="field"><label for="fx2-repeat">Repeat (0 = endless)</label>
          <input type="number" id="fx2-repeat" min="0" max="1000" onchange="sendEffect({repeat: Number(this.value)})"></div>
        <div class="field"><label for="fx2-reverse">Direction</label>
          <select id="fx2-reverse" onchange="sendEffect({reverse: this.value === '1'})">
            <option value="0">Forward</option>
            <option value="1">Backward</option>
          </select>
        </div>
        <div class="field" style="flex:1; min-width:200px;"><label for="fx2-brightness">Brightness</label>
          <input type="range" id="fx2-brightness" min="0" max="255" onchange="sendEffect({brightness: Number(this.value)})"></div>
      </div>
      <div id="effect-msg" class="msg" role="alert"></div>
    </div>

    <div class="card">
      <h2>Colors</h2>
      <p style="color:var(--muted); font-size:13px;">
        Static color uses the first one. Rainbow ignores the palette.
      </p>
      <div id="fx2-colors"></div>
      <button class="btn secondary" id="fx2-add-color" onclick="addEffectColor()">+ Add color</button>
    </div>

    <div class="card">
      <h2>Fixtures used by effects</h2>
      <p style="color:var(--muted); font-size:13px;">
        Recognized by channel name: Red/R, Green/G, Blue/B, White/W, Dimmer.
      </p>
      <div id="fx2-fixtures"></div>
    </div>
  </section>

  <section id="tab-chases">
    <div class="card">
      <h2>Chase editor</h2>
      <p style="color:var(--muted); font-size:13px;">
        Steps play in a loop. Fade is the blend into a step and is part of the
        step time; 0 switches hard. Nothing changes on the controller until you save.
      </p>
      <div class="row">
        <div class="field" style="min-width:180px;"><label for="ch-select">Saved chases</label>
          <select id="ch-select" onchange="openChase(Number(this.value))"></select></div>
        <button class="btn secondary" onclick="newChase()">New</button>
        <button class="btn danger" id="ch-delete" onclick="deleteChase()">Delete</button>
      </div>
      <div id="ch-editor" style="display:none; margin-top:12px;">
        <div class="row">
          <div class="field" style="flex:1; min-width:180px;"><label for="ch-name">Name</label>
            <input type="text" id="ch-name" maxlength="32" oninput="chaseDraft.name = this.value; chaseDirty = true"></div>
          <div class="field"><label for="ch-speed">Step time (ms)</label>
            <input type="number" id="ch-speed" min="100" max="60000" step="100" oninput="chaseDraft.speedMs = Number(this.value); chaseDirty = true"></div>
        </div>
        <div style="overflow-x:auto; margin-top:12px;"><table class="raw" id="ch-table"></table></div>
        <div class="row" style="margin-top:12px;">
          <button class="btn secondary" id="ch-add" onclick="addChaseStep()">+ Step</button>
          <button class="btn" onclick="saveChase(false)">Save</button>
          <button class="btn warn" onclick="saveChase(true)">Save &amp; start</button>
        </div>
      </div>
      <div id="ch-msg" class="msg" role="status"></div>
    </div>
  </section>

  <section id="tab-wifi">
    <div class="card">
      <h2>Wi-Fi network (station mode)</h2>
      <p style="color:var(--muted); font-size:13px;">
        The access point <b id="wifi-ap-name">-</b> is always on for local control.
        Configure an existing network here to also reach the controller from
        your home/venue network.
      </p>
      <div class="row">
        <div class="field"><label>SSID</label><input type="text" id="wifi-ssid"></div>
        <div class="field"><label>Password</label><input type="password" id="wifi-pass"></div>
        <button class="btn" onclick="saveWifi()">Save &amp; reboot</button>
      </div>
      <div id="wifi-msg" class="msg"></div>
    </div>
  </section>

  <section id="tab-artnet">
    <div class="card">
      <h2>Art-Net input</h2>
      <p style="color:var(--muted); font-size:13px;">
        When enabled, incoming Art-Net packets for the selected universe
        drive all 512 channels directly, overriding manual/web control while
        packets keep arriving. Disable it to go back to local control only.
        Setting is remembered across reboots.
      </p>
      <div class="row">
        <div class="field">
          <label><input type="checkbox" id="artnet-enabled" style="width:auto; margin-right:6px;">Enable Art-Net input</label>
        </div>
        <div class="field"><label>Universe (0-based)</label><input type="number" id="artnet-universe" min="0" max="32767" value="0"></div>
        <button class="btn" onclick="saveArtnet()">Save</button>
      </div>
      <div id="artnet-msg" class="msg"></div>
      <p id="artnet-status" style="color:var(--muted); font-size:13px; margin-top:10px;"></p>
    </div>
  </section>

  <section id="tab-ota">
    <div class="card">
      <h2>Firmware update (OTA)</h2>
      <p style="color:var(--muted); font-size:13px;">
        Upload a <code>firmware.bin</code> built with <code>pio run</code>
        (found in <code>.pio/build/&lt;env&gt;/firmware.bin</code>). The
        device reboots automatically when the upload completes.
        Alternatively, use PlatformIO's network upload
        (<code>pio run -e esp32-c3-supermini-ota -t upload</code>) which uses
        the same OTA password.
      </p>
      <div class="row">
        <div class="field"><label>OTA password</label><input type="password" id="ota-pass"></div>
      </div>
      <div class="row" style="margin-top:10px;">
        <input type="file" id="ota-file" accept=".bin">
        <button class="btn" onclick="uploadFirmware()">Upload &amp; flash</button>
      </div>
      <progress id="ota-progress" value="0" max="100" style="display:none; margin-top:10px;"></progress>
      <div id="ota-msg" class="msg"></div>
    </div>
  </section>

</main>

<script>
let fixturesCache = [];
let profilesCache = [];
let profileEditId = null;
let dmxValues = new Array(512).fill(0);
let uiUpdateScheduled = false;
let ws = null;

function $(id){ return document.getElementById(id); }
function esc(text){ return String(text).replace(/[&<>"']/g, c => `&#${c.charCodeAt(0)};`); }

// OFL-CONVERT-BEGIN
// Open Fixture Library definition -> [{name, channels}] with channel names the
// effects recognize. Lists longer than 32 are cut off at 33 ("too large").
function oflModes(fixture){
  const invalid = () => new Error('Not an Open Fixture Library fixture file');
  const modes = fixture && fixture.modes;
  const isEntry = e => e === null || typeof e === 'string' ||
    (e && e.insert === 'matrixChannels' && Array.isArray(e.templateChannels));
  if(!Array.isArray(modes) || !modes.length ||
     !modes.every(m => m && Array.isArray(m.channels) && m.channels.every(isEntry))){
    throw invalid();
  }
  const available = fixture.availableChannels || {};
  const templates = fixture.templateChannels || {};
  const matrix = fixture.matrix || {};

  const channelName = (def, key) => {
    const caps = def && (def.capabilities || [def.capability]);
    if(caps && caps.length === 1 && caps[0]){
      const {type, color} = caps[0];
      if(type === 'ColorIntensity'){
        if(['Red', 'Green', 'Blue', 'White'].includes(color)) return color;
        if(color === 'Warm White' || color === 'Cold White') return 'White';
      }
      if(type === 'Intensity' && /^(master )?(dimmer|intensity)$/i.test(def.name || key)) return 'Dimmer';
    }
    return key.replace('$pixelKey', '').trim();
  };

  // the names that may stand for "$pixelKey" (numbers follow OFL's defaults)
  const pixelKeys = new Set([...(matrix.pixelKeys || []).flat(2), ...Object.keys(matrix.pixelGroups || {})]);
  if(matrix.pixelCount){
    const [x, y, z] = matrix.pixelCount;
    const axes = matrix.pixelCount.map((n, i) => n > 1 ? i : -1).filter(i => i >= 0);
    for(let a = 1; a <= x; a++) for(let b = 1; b <= y; b++) for(let c = 1; c <= z; c++){
      const at = [a, b, c];
      pixelKeys.add(axes.length < 2 ? String(at[axes[0] || 0]) : `(${axes.map(i => at[i]).join(', ')})`);
    }
  }

  // a key is either defined directly or is a filled-in template ("Red 1")
  const resolve = key => {
    if(key === null) return 'Unused';
    if(available[key]) return channelName(available[key], key);
    for(const template in templates){
      const [head, tail] = template.split('$pixelKey');
      if(tail === undefined || key.length <= head.length + tail.length) continue;
      if(!key.startsWith(head) || !key.endsWith(tail)) continue;
      if(!pixelKeys.has(key.slice(head.length, key.length - tail.length))) continue;
      // strip the pixel only from a plain colour or dimmer ("Red Laser" may also strobe)
      const def = templates[template];
      const name = channelName(def, template);
      const plain = !def.capabilities || def.capabilities.length === 1;
      return plain && ['Red', 'Green', 'Blue', 'White', 'Dimmer'].includes(name) ? name : key;
    }
    return String(key);
  };

  const pixelCount = repeatFor => {
    if(Array.isArray(repeatFor)) return repeatFor.length;
    if(repeatFor === 'eachPixelGroup') return Object.keys(matrix.pixelGroups || {}).length;
    if(matrix.pixelCount) return matrix.pixelCount.reduce((a, b) => a * b, 1);
    return new Set((matrix.pixelKeys || []).flat(2).filter(k => k !== null)).size;
  };

  return modes.map(mode => {
    const channels = [];
    const add = name => { if(channels.length <= 32) channels.push(name); };
    for(const entry of mode.channels){
      if(!entry || entry.insert !== 'matrixChannels'){ add(resolve(entry)); continue; }
      const count = Math.min(pixelCount(entry.repeatFor), 33);
      if(!count) throw invalid();
      const names = entry.templateChannels.map(k => k === null ? 'Unused' : channelName(templates[k], k));
      if(entry.channelOrder === 'perChannel'){
        names.forEach(n => { for(let i = 0; i < count; i++) add(n); });
      } else {
        for(let i = 0; i < count; i++) names.forEach(add);
      }
    }
    return {name: String(mode.name || mode.shortName || 'Mode'), channels};
  });
}
// OFL-CONVERT-END

document.querySelectorAll('nav .tab').forEach(btn=>{
  btn.addEventListener('click', ()=>{
    document.querySelectorAll('nav .tab').forEach(b=>b.classList.remove('active'));
    document.querySelectorAll('main section').forEach(s=>s.classList.remove('active'));
    btn.classList.add('active');
    $('tab-'+btn.dataset.tab).classList.add('active');
    history.replaceState(null, '', '#' + btn.dataset.tab);
  });
});
// Deep-link support: e.g. http://<device>/#fixtures opens straight to that tab.
(() => {
  const initial = location.hash.slice(1);
  const btn = initial && document.querySelector(`nav [data-tab="${initial}"]`);
  if(btn) btn.click();
})();

// Prevents the periodic status poll from wiping out the Wi-Fi form while
// the user is filling it in (it only reflects the currently *saved*/active
// network, which is blank until the form is actually submitted).
let wifiFormDirty = false;
$('wifi-ssid').addEventListener('input', () => wifiFormDirty = true);
$('wifi-pass').addEventListener('input', () => wifiFormDirty = true);

// ---------------------------------------------------------------------------
// WebSocket — realtime DMX channel control (low latency path)
// ---------------------------------------------------------------------------
function connectWs(){
  const proto = location.protocol === 'https:' ? 'wss://' : 'ws://';
  ws = new WebSocket(proto + location.host + '/ws');

  ws.onopen = () => {
    $('ws-dot').className = 'dot on';
    $('ws-label').textContent = 'live';
  };
  ws.onclose = () => {
    $('ws-dot').className = 'dot off';
    $('ws-label').textContent = 'reconnecting...';
    setTimeout(connectWs, 1000);
  };
  ws.onerror = () => ws.close();
  ws.onmessage = (evt) => {
    let msg;
    try { msg = JSON.parse(evt.data); } catch(e){ return; }

    if(msg.d){
      dmxValues = msg.d;
    } else if(msg.c !== undefined){
      dmxValues[msg.c - 1] = msg.v;
    } else if(msg.a === 'bo'){
      dmxValues.fill(0);
    } else if(msg.a === 'fo'){
      dmxValues.fill(255);
    }
    scheduleUiUpdate();
  };
}

function sendWs(obj){
  if(ws && ws.readyState === WebSocket.OPEN){
    ws.send(JSON.stringify(obj));
  }
}

function scheduleUiUpdate(){
  if(uiUpdateScheduled) return;
  uiUpdateScheduled = true;
  requestAnimationFrame(()=>{ uiUpdateScheduled = false; renderDmxState(); });
}

function renderDmxState(){
  document.querySelectorAll('.fixture').forEach(card=>{
    const addr = parseInt(card.dataset.address, 10);
    const ch = parseInt(card.dataset.channels, 10);
    for(let i=0;i<ch;i++){
      const slider = card.querySelector(`input[data-ch="${i}"]`);
      const label = card.querySelector(`span[data-ch="${i}"]`);
      const v = dmxValues[addr - 1 + i];
      if(slider && document.activeElement !== slider) slider.value = v;
      if(label) label.textContent = v;
    }
  });

  if($('tab-raw').classList.contains('active')){
    const tbody = document.querySelector('#raw-table tbody');
    tbody.innerHTML = '';
    let count = 0;
    dmxValues.forEach((v, idx)=>{
      if(v > 0){
        count++;
        const tr = document.createElement('tr');
        tr.innerHTML = `<td>${idx+1}</td><td>${v}</td>`;
        tbody.appendChild(tr);
      }
    });
    $('raw-empty').style.display = count ? 'none' : 'block';
  }
}

function liveSetRaw(){
  const channel = parseInt($('raw-channel').value, 10);
  const value = parseInt($('raw-value').value, 10);
  dmxValues[channel - 1] = value;
  sendWs({c: channel, v: value});
}

// ---------------------------------------------------------------------------
// REST — status, fixtures (CRUD), Wi-Fi config, OTA (low-frequency actions)
// ---------------------------------------------------------------------------
async function api(path, opts){
  const res = await fetch(path, opts);
  let data = null;
  try { data = await res.json(); } catch(e){}
  if(!res.ok || (data && data.ok === false)){
    throw new Error((data && data.error) || ('HTTP error ' + res.status));
  }
  return data;
}

async function refreshStatus(){
  try{
    const s = await api('/api/status');
    $('wifi-ap-name').textContent = s.apSsid;
    let html = `AP: <b>${esc(s.apSsid)}</b> (${s.apIp})<br>`;
    if(s.staConnected){
      html += `<span class="dot on"></span>WiFi: <b>${esc(s.staSsid)}</b> — ${s.staIp}`;
    } else if(s.staSsid){
      html += `<span class="dot off"></span>WiFi: connecting to <b>${esc(s.staSsid)}</b>...`;
    } else {
      html += `<span class="dot off"></span>WiFi not configured`;
    }
    $('status').innerHTML = html;
    if(!wifiFormDirty) $('wifi-ssid').value = s.staSsid || '';
  } catch(e){ /* ignore */ }
}

// ---------------------------------------------------------------------------
// Fixture library (runs in the browser; the controller only gets the profile)
// ---------------------------------------------------------------------------
const OFL_FILES = 'https://cdn.jsdelivr.net/gh/OpenLightingProject/open-fixture-library@master/fixtures/';
const OFL_INDEX = 'https://data.jsdelivr.com/v1/packages/gh/OpenLightingProject/open-fixture-library@master?structure=flat';
let libIndex = null;  // promise of [{path, label, words}]
let libDevice = null; // {title, modes}
let libSeq = 0;       // only the latest search/selection may update the page

function libMessage(text, kind){
  $('lib-msg').className = 'msg ' + (kind || '');
  $('lib-msg').textContent = text;
}

async function libJson(url){
  const res = await fetch(url);
  if(!res.ok) throw new Error('HTTP error ' + res.status);
  return res.json();
}

function loadLibraryIndex(){
  if(!libIndex){
    libIndex = Promise.all([libJson(OFL_INDEX), libJson(OFL_FILES + 'manufacturers.json')]).then(([index, makers]) =>
      index.files.map(f => f.name.match(/^\/fixtures\/([^/]+)\/([^/]+)\.json$/)).filter(Boolean).map(m => {
        const maker = (makers[m[1]] && makers[m[1]].name) || m[1];
        return {path: m[1] + '/' + m[2], maker, label: maker + ' – ' + m[2],
                words: (maker + ' ' + m[1] + ' ' + m[2]).toLowerCase().replace(/-/g, ' ')};
      }));
    libIndex.catch(() => { libIndex = null; }); // retry on the next keystroke
  }
  return libIndex;
}

async function searchLibrary(){
  const seq = ++libSeq;
  const words = $('lib-search').value.toLowerCase().replace(/-/g, ' ').split(' ').filter(Boolean);
  const results = $('lib-results');
  if(words.join('').length < 2){ results.innerHTML = ''; libMessage(''); return; }
  libMessage('Loading...');
  let index;
  try{ index = await loadLibraryIndex(); }
  catch(e){
    if(seq === libSeq) libMessage('Library not reachable (no internet?). You can load a JSON file instead.', 'error');
    return;
  }
  if(seq !== libSeq) return;
  const hits = index.filter(f => words.every(w => f.words.includes(w)));
  results.innerHTML = '';
  hits.slice(0, 30).forEach(hit => {
    const button = document.createElement('button');
    button.type = 'button';
    button.className = 'btn secondary';
    button.textContent = hit.label;
    button.onclick = () => pickLibraryFixture(hit);
    results.appendChild(button);
  });
  libMessage(!hits.length ? 'No matching fixture.' : hits.length > 30 ? `${hits.length} matches, showing 30.` : '');
}

async function pickLibraryFixture(hit){
  const seq = ++libSeq;
  $('lib-device').style.display = 'none';
  libMessage('Loading...');
  try{
    let maker = hit.maker;
    let fixture = await libJson(OFL_FILES + hit.path + '.json');
    if(fixture.redirectTo) fixture = await libJson(OFL_FILES + fixture.redirectTo + '.json');
    if(seq === libSeq) showLibraryFixture(fixture, maker);
  }catch(e){
    if(seq === libSeq) libMessage('Could not load this fixture: ' + e.message, 'error');
  }
}

async function loadLibraryFile(input){
  const file = input.files[0];
  if(!file) return;
  const seq = ++libSeq;
  $('lib-device').style.display = 'none';
  try{
    const fixture = JSON.parse(await file.text());
    if(seq === libSeq) showLibraryFixture(fixture, '');
  }catch(e){
    if(seq === libSeq) libMessage('Could not read the file: ' + e.message, 'error');
  }
  input.value = ''; // the same file can be chosen again
}

function showLibraryFixture(fixture, maker){
  const modes = oflModes(fixture);
  libDevice = {title: [maker, fixture.name || 'Fixture'].filter(Boolean).join(' '), modes};
  $('lib-name').textContent = libDevice.title + ' – mode';
  const select = $('lib-mode');
  select.innerHTML = '';
  modes.forEach((mode, i) => {
    const tooLarge = mode.channels.length > 32;
    const option = new Option(`${mode.name} (${tooLarge ? 'more than 32 ch, too large' : mode.channels.length + ' ch'})`, i);
    option.disabled = tooLarge || !mode.channels.length;
    select.add(option);
  });
  select.selectedIndex = [...select.options].findIndex(o => !o.disabled);
  $('lib-device').style.display = 'block';
  libMessage('');
  previewLibraryMode();
}

function previewLibraryMode(){
  const mode = libDevice.modes[$('lib-mode').value];
  $('lib-install').disabled = !mode;
  $('lib-preview').textContent = mode
    ? mode.channels.map((name, i) => `${i + 1}: ${name}`).join(', ')
    : 'No mode of this fixture fits into a profile (32 channels).';
}

async function installLibraryMode(){
  const mode = libDevice.modes[$('lib-mode').value];
  const name = `${libDevice.title} (${mode.name})`;
  $('lib-install').disabled = true; // stays off until another mode is picked
  try{
    await api('/api/profiles', {
      method:'POST', headers:{'Content-Type':'application/json'},
      body: JSON.stringify({name, channels: mode.channels})
    });
  }catch(e){
    libMessage(e.message, 'error');
    $('lib-install').disabled = false;
    return;
  }
  libMessage(`Installed "${name}". Add it on the Fixtures tab.`, 'ok');
  refreshProfiles().catch(() => libMessage(`Installed "${name}". Reload the page to see it.`, 'ok'));
}

function channelRowsCount(){
  return document.querySelectorAll('#profile-channels .channel-row').length;
}

function renumberChannelRows(){
  document.querySelectorAll('#profile-channels .channel-row').forEach((row, i) => {
    row.querySelector('.chnum').textContent = 'Ch ' + (i + 1);
  });
}

function addChannelRow(value){
  const wrap = $('profile-channels');
  const row = document.createElement('div');
  row.className = 'channel-row';
  row.innerHTML = `
    <span class="chnum"></span>
    <input type="text" placeholder="e.g. Red" value="${value ? esc(value) : ''}">
    <button type="button" onclick="removeChannelRow(this)">&times;</button>
  `;
  wrap.appendChild(row);
  renumberChannelRows();
}

function removeChannelRow(btn){
  if(channelRowsCount() <= 1) return; // a profile needs at least one channel
  btn.closest('.channel-row').remove();
  renumberChannelRows();
}

function resetProfileForm(){
  profileEditId = null;
  $('profile-name').value = '';
  $('profile-channels').innerHTML = '';
  addChannelRow();
  $('profile-form-title').textContent = 'New fixture profile';
  $('profile-save-btn').textContent = 'Save profile';
  $('profile-cancel-btn').style.display = 'none';
}

function cancelProfileEdit(){
  resetProfileForm();
}

function editProfile(id){
  const p = profilesCache.find(x => x.id === id);
  if(!p) return;
  profileEditId = id;
  $('profile-name').value = p.name;
  $('profile-channels').innerHTML = '';
  p.channels.forEach(ch => addChannelRow(ch));
  $('profile-form-title').textContent = 'Edit "' + p.name + '"';
  $('profile-save-btn').textContent = 'Update profile';
  $('profile-cancel-btn').style.display = 'inline-block';
  document.querySelector('nav [data-tab="profiles"]').click();
}

async function saveProfile(){
  const name = $('profile-name').value.trim();
  const channels = Array.from(document.querySelectorAll('#profile-channels input[type=text]')).map(i => i.value.trim());
  const msg = $('profile-msg');
  msg.textContent = '';
  try{
    if(profileEditId){
      await api('/api/profiles/update', {
        method:'POST', headers:{'Content-Type':'application/json'},
        body: JSON.stringify({id: profileEditId, name, channels})
      });
      msg.className = 'msg ok'; msg.textContent = 'Profile updated.';
    } else {
      await api('/api/profiles', {
        method:'POST', headers:{'Content-Type':'application/json'},
        body: JSON.stringify({name, channels})
      });
      msg.className = 'msg ok'; msg.textContent = 'Profile saved.';
    }
    resetProfileForm();
    await refreshProfiles();
  }catch(e){
    msg.className = 'msg error'; msg.textContent = e.message;
  }
}

async function deleteProfile(id){
  if(!confirm('Delete this profile?')) return;
  try{
    await api('/api/profiles/delete', {
      method:'POST', headers:{'Content-Type':'application/json'},
      body: JSON.stringify({id})
    });
    refreshProfiles();
  }catch(e){ alert(e.message); }
}

function profileRow(p){
  const div = document.createElement('div');
  div.className = 'fixture';
  div.innerHTML = `
    <div class="fixture-head">
      <div>
        <div class="name">${esc(p.name)}</div>
        <div class="addr">${p.channels.length} ch: ${esc(p.channels.join(', '))}</div>
      </div>
      <div class="fixture-actions">
        <button onclick="editProfile(${p.id})">Edit</button>
        <button onclick="deleteProfile(${p.id})">Delete</button>
      </div>
    </div>
  `;
  return div;
}

async function refreshProfiles(){
  const data = await api('/api/profiles');
  profilesCache = data.profiles;

  const list = $('profiles-list');
  list.innerHTML = '';
  if(profilesCache.length === 0){
    list.innerHTML = '<div class="empty">No profiles yet. Create one above.</div>';
  } else {
    profilesCache.forEach(p => list.appendChild(profileRow(p)));
  }

  const select = $('fx-profile');
  const prevValue = select.value;
  select.innerHTML = profilesCache.map(p =>
    `<option value="${p.id}">${esc(p.name)} (${p.channels.length}ch)</option>`
  ).join('');
  if(prevValue && profilesCache.some(p => String(p.id) === prevValue)) select.value = prevValue;
}

function fixtureCard(fx){
  const div = document.createElement('div');
  div.className = 'fixture';
  div.dataset.address = fx.address;
  div.dataset.channels = fx.channels.length;

  let channelsHtml = '';
  fx.channels.forEach((chName, i) => {
    const v = dmxValues[fx.address - 1 + i] || 0;
    channelsHtml += `
      <div class="channel">
        <div class="lbl">${esc(chName)} (addr ${fx.address + i})</div>
        <input type="range" min="0" max="255" value="${v}" data-ch="${i}"
          oninput="liveSetFixtureChannel(${fx.id}, ${i}, this.value)">
        <span class="val" data-ch="${i}">${v}</span>
      </div>`;
  });

  div.innerHTML = `
    <div class="fixture-head">
      <div>
        <div class="name">${esc(fx.name)}</div>
        <div class="addr">${esc(fx.profileName)} — address ${fx.address} - ${fx.address + fx.channels.length - 1} (${fx.channels.length} ch)</div>
      </div>
      <div class="fixture-actions">
        <button onclick="deleteFixture(${fx.id})">Delete</button>
      </div>
    </div>
    <div class="channels">${channelsHtml}</div>
  `;
  return div;
}

async function refreshFixtures(){
  const data = await api('/api/fixtures');
  fixturesCache = data.fixtures;
  const list = $('fixtures-list');
  list.innerHTML = '';
  if(fixturesCache.length === 0){
    list.innerHTML = '<div class="empty">No fixtures configured yet. Add one above.</div>';
    return;
  }
  fixturesCache.sort((a,b)=>a.address-b.address).forEach(fx=>{
    list.appendChild(fixtureCard(fx));
  });
}

async function addFixture(){
  const name = $('fx-name').value.trim();
  const address = parseInt($('fx-address').value, 10);
  const profileId = parseInt($('fx-profile').value, 10);
  const msg = $('fx-msg');
  msg.textContent = '';
  try{
    await api('/api/fixtures', {
      method:'POST', headers:{'Content-Type':'application/json'},
      body: JSON.stringify({name, address, profileId})
    });
    $('fx-name').value = '';
    msg.className = 'msg ok'; msg.textContent = 'Fixture added.';
    refreshFixtures();
  }catch(e){
    msg.className = 'msg error'; msg.textContent = e.message;
  }
}

async function deleteFixture(id){
  if(!confirm('Delete this fixture?')) return;
  await api('/api/fixtures/delete', {
    method:'POST', headers:{'Content-Type':'application/json'},
    body: JSON.stringify({id})
  });
  refreshFixtures();
}

function liveSetFixtureChannel(fixtureId, chIndex, value){
  const fx = fixturesCache.find(f=>f.id===fixtureId);
  if(!fx) return;
  const channel = fx.address + chIndex;
  value = parseInt(value, 10);
  dmxValues[channel - 1] = value;
  const card = document.querySelector(`.fixture[data-address="${fx.address}"]`);
  if(card){
    const label = card.querySelector(`span[data-ch="${chIndex}"]`);
    if(label) label.textContent = value;
  }
  sendWs({c: channel, v: value});
}

async function saveWifi(){
  const ssid = $('wifi-ssid').value.trim();
  const password = $('wifi-pass').value;
  const msg = $('wifi-msg');
  try{
    await api('/api/wifi', {
      method:'POST', headers:{'Content-Type':'application/json'},
      body: JSON.stringify({ssid, password})
    });
    wifiFormDirty = false;
    msg.className = 'msg ok';
    msg.textContent = 'Saved. The device is rebooting...';
  }catch(e){
    msg.className = 'msg error'; msg.textContent = e.message;
  }
}

async function refreshArtnet(){
  try{
    const a = await api('/api/artnet');
    if(document.activeElement !== $('artnet-enabled')) $('artnet-enabled').checked = a.enabled;
    if(document.activeElement !== $('artnet-universe')) $('artnet-universe').value = a.universe;

    let status;
    if(a.msSinceLastPacket < 0){
      status = 'No Art-Net packets received yet.';
    } else {
      status = `Last packet ${(a.msSinceLastPacket/1000).toFixed(1)}s ago from ${a.senderIp}.`;
    }
    $('artnet-status').textContent = status;
  }catch(e){ /* ignore */ }
}

async function saveArtnet(){
  const enabled = $('artnet-enabled').checked;
  const universe = parseInt($('artnet-universe').value, 10) || 0;
  const msg = $('artnet-msg');
  try{
    await api('/api/artnet', {
      method:'POST', headers:{'Content-Type':'application/json'},
      body: JSON.stringify({enabled, universe})
    });
    msg.className = 'msg ok'; msg.textContent = 'Saved.';
  }catch(e){
    msg.className = 'msg error'; msg.textContent = e.message;
  }
}

function uploadFirmware(){
  const fileInput = $('ota-file');
  const msg = $('ota-msg');
  const progress = $('ota-progress');
  msg.textContent = '';
  if(!fileInput.files.length){
    msg.className = 'msg error'; msg.textContent = 'Choose a firmware.bin file first.';
    return;
  }

  const form = new FormData();
  form.append('password', $('ota-pass').value);
  form.append('firmware', fileInput.files[0]);

  const xhr = new XMLHttpRequest();
  xhr.open('POST', '/update');
  progress.style.display = 'block';
  xhr.upload.onprogress = (e) => {
    if(e.lengthComputable) progress.value = (e.loaded / e.total) * 100;
  };
  xhr.onload = () => {
    if(xhr.status === 200){
      msg.className = 'msg ok';
      msg.textContent = 'Update successful, the device is rebooting...';
    } else {
      msg.className = 'msg error';
      msg.textContent = 'Update failed: ' + xhr.responseText;
    }
  };
  xhr.onerror = () => {
    msg.className = 'msg error';
    msg.textContent = 'Upload error.';
  };
  xhr.send(form);
}

function presetRow(p){
  const div = document.createElement('div');
  div.className = 'fixture';
  div.innerHTML = `
    <div class="fixture-head">
      <div class="field" style="flex:1; min-width:160px;">
        <input type="text" value="${esc(p.name)}" data-preset-name="${p.id}">
      </div>
      <div class="fixture-actions">
        <button onclick="recallPreset(${p.id})">Recall</button>
        <button onclick="updatePreset(${p.id})">Update</button>
        <button onclick="deletePreset(${p.id})">Delete</button>
      </div>
    </div>
  `;
  return div;
}

async function refreshPresets(){
  const data = await api('/api/presets');
  const list = $('presets-list');
  list.innerHTML = '';
  if(data.presets.length === 0){
    list.innerHTML = '<div class="empty">No presets saved yet.</div>';
    return;
  }
  data.presets.forEach(p => list.appendChild(presetRow(p)));
}

async function savePreset(){
  const name = $('preset-name').value.trim();
  const msg = $('preset-msg');
  try{
    await api('/api/presets', {
      method:'POST', headers:{'Content-Type':'application/json'},
      body: JSON.stringify({name})
    });
    $('preset-name').value = '';
    msg.className = 'msg ok'; msg.textContent = 'Preset saved.';
    refreshPresets();
  }catch(e){
    msg.className = 'msg error'; msg.textContent = e.message;
  }
}

async function recallPreset(id){
  try{
    await api('/api/presets/recall', {
      method:'POST', headers:{'Content-Type':'application/json'},
      body: JSON.stringify({id})
    });
  }catch(e){ alert(e.message); }
}

async function updatePreset(id){
  const input = document.querySelector(`input[data-preset-name="${id}"]`);
  const name = input ? input.value.trim() : '';
  try{
    await api('/api/presets/update', {
      method:'POST', headers:{'Content-Type':'application/json'},
      body: JSON.stringify({id, name})
    });
  }catch(e){ alert(e.message); }
}

async function deletePreset(id){
  if(!confirm('Delete this preset?')) return;
  await api('/api/presets/delete', {
    method:'POST', headers:{'Content-Type':'application/json'},
    body: JSON.stringify({id})
  });
  refreshPresets();
}

// ---------------------------------------------------------------------------
// Effects
// ---------------------------------------------------------------------------
let effectColors = [];
let renderedColors = '';

async function sendEffect(change){
  const msg = $('effect-msg');
  msg.textContent = '';
  try{
    await api('/api/effect', {
      method:'POST', headers:{'Content-Type':'application/json'},
      body: JSON.stringify(change)
    });
  }catch(e){
    msg.className = 'msg error'; msg.textContent = e.message;
    document.activeElement.blur(); // lets the refresh restore the valid value
  }
  refreshEffect();
}

function addEffectColor(){
  sendEffect({colors: [...effectColors, '#FFFFFF00']});
}

function renderEffectColors(){
  const key = effectColors.join();
  if(key === renderedColors) return; // don't rebuild under an open color picker
  renderedColors = key;
  const wrap = $('fx2-colors');
  wrap.innerHTML = '';
  effectColors.forEach((color, i) => {
    const row = document.createElement('div');
    row.className = 'channel-row';
    row.innerHTML = `
      <span class="chnum">${i + 1}</span>
      <input type="color" aria-label="Color ${i + 1}" value="${color.slice(0, 7).toLowerCase()}">
      <label for="fx2-white-${i}" class="chnum" style="width:auto;">White</label>
      <input type="number" id="fx2-white-${i}" min="0" max="255" value="${parseInt(color.slice(7) || '0', 16)}">
      <button type="button" aria-label="Remove color ${i + 1}">&times;</button>
    `;
    const rgb = row.querySelector('input[type=color]');
    const white = row.querySelector('input[type=number]');
    const change = () => {
      const w = Math.min(255, Math.max(0, parseInt(white.value, 10) || 0));
      const next = [...effectColors];
      next[i] = rgb.value + w.toString(16).padStart(2, '0');
      sendEffect({colors: next});
    };
    rgb.onchange = change;
    white.onchange = change;
    const remove = row.querySelector('button');
    remove.disabled = effectColors.length <= 1;
    remove.onclick = () => sendEffect({colors: effectColors.filter((_, j) => j !== i)});
    wrap.appendChild(row);
  });
  $('fx2-add-color').disabled = effectColors.length >= 8;
}

function renderEffectFixtures(fixtures){
  const list = $('fx2-fixtures');
  list.innerHTML = '';
  if(!fixtures.length){
    list.innerHTML = '<div class="empty">No fixtures patched yet.</div>';
  }
  fixtures.forEach(f => {
    const line = document.createElement('div');
    line.style.fontSize = '13px';
    line.textContent = f.name + ': ' + (f.roles.length ? f.roles.join(', ') : 'not recognized');
    list.appendChild(line);
  });
}

async function refreshEffect(){
  try{
    const e = await api('/api/effect');
    const set = (id, v) => { if(document.activeElement !== $(id)) $(id).value = v; };
    set('fx2-effect', e.effect);
    if(e.chase) set('fx2-chase', e.chase);
    set('fx2-speed', e.speedMs);
    set('fx2-repeat', e.repeat);
    set('fx2-reverse', e.reverse ? '1' : '0');
    set('fx2-brightness', e.brightness);
    $('fx2-state').textContent = e.running ? 'Running' : 'Stopped';
    effectColors = e.colors;
    renderEffectColors();
    renderEffectFixtures(e.fixtures);
  }catch(e){ /* ignore */ }
}

// ---------------------------------------------------------------------------
// Chase editor (works on a copy; the controller only changes on save)
// ---------------------------------------------------------------------------
let chaseList = [];
let chaseColumns = [];  // fixtures the effects can drive
let chaseDraft = null;  // {id, name, speedMs, steps:[{fadeMs, colors:{fixtureId: '#RRGGBBWW'}}]}
let chaseDirty = false;
let chaseSeq = 0;
const BLACK = '#00000000';

window.addEventListener('beforeunload', e => { if(chaseDirty) e.preventDefault(); });
document.querySelector('nav [data-tab="chases"]').addEventListener('click', () => showChaseTab());
if(location.hash === '#chases') showChaseTab();

function chaseMessage(text, kind){
  $('ch-msg').className = 'msg ' + (kind || '');
  $('ch-msg').textContent = text;
}

function postJson(path, body){
  return api(path, {method:'POST', headers:{'Content-Type':'application/json'}, body: JSON.stringify(body)});
}

function mayDiscardChase(){
  return !chaseDirty || confirm('Discard unsaved changes to this chase?');
}

async function refreshChaseList(){
  chaseList = (await api('/api/chases')).chases;
  for(const id of ['ch-select', 'fx2-chase']){
    const select = $(id);
    const previous = select.value;
    select.innerHTML = '';
    chaseList.forEach(c => select.add(new Option(c.name, c.id)));
    select.value = previous;
  }
  $('ch-select').value = chaseDraft ? chaseDraft.id : '';
}

async function showChaseTab(){
  try{
    const effect = await api('/api/effect');
    chaseColumns = effect.fixtures.filter(f => f.roles.length)
      .map(f => ({id: f.id, name: f.name, white: f.roles.includes('White')}));
    await refreshChaseList();
    if(!chaseDraft && chaseList.length) await openChase(chaseList[0].id);
    else renderChase();
  }catch(e){ chaseMessage('Could not load the chases: ' + e.message, 'error'); }
}

async function openChase(id){
  if(!mayDiscardChase()){ $('ch-select').value = chaseDraft.id; return; }
  const seq = ++chaseSeq;
  try{
    const c = await api('/api/chases/get?id=' + id);
    if(seq !== chaseSeq) return;
    chaseDraft = {id: c.id, name: c.name, speedMs: c.speedMs, steps: c.steps.map(step => ({
      fadeMs: step.fadeMs,
      colors: Object.fromEntries(c.fixtures.map((fixture, i) => [fixture, step.colors[i]]))
    }))};
    chaseDirty = false;
    $('ch-select').value = id;
    chaseMessage('');
    renderChase();
  }catch(e){
    $('ch-select').value = chaseDraft ? chaseDraft.id : '';
    chaseMessage(e.message, 'error');
  }
}

function newChase(){
  if(!mayDiscardChase()) return;
  chaseSeq++;
  chaseDraft = {id: 0, name: '', speedMs: 500, steps: [{fadeMs: 0, colors: {}}]};
  chaseDirty = false;
  $('ch-select').value = '';
  chaseMessage('');
  renderChase();
}

function editSteps(change){
  change(chaseDraft.steps);
  chaseDirty = true;
  renderChase();
}

function addChaseStep(){
  editSteps(steps => {
    const last = steps[steps.length - 1];
    steps.push({fadeMs: last.fadeMs, colors: {...last.colors}});
  });
}

function chaseColorInputs(step, stepNo, column){
  const cell = document.createElement('td');
  const value = step.colors[column.id] || BLACK;
  const rgb = document.createElement('input');
  rgb.type = 'color';
  rgb.value = value.slice(0, 7).toLowerCase();
  rgb.setAttribute('aria-label', `Step ${stepNo}, ${column.name}`);
  const white = document.createElement('input');
  white.type = 'number';
  white.min = 0; white.max = 255;
  white.value = parseInt(value.slice(7) || '0', 16);
  white.style.width = '64px';
  white.title = 'White';
  white.setAttribute('aria-label', `Step ${stepNo}, ${column.name}, white`);
  const change = () => {
    const w = column.white ? Math.min(255, Math.max(0, parseInt(white.value, 10) || 0)) : 0;
    step.colors[column.id] = rgb.value + w.toString(16).padStart(2, '0');
    chaseDirty = true;
  };
  rgb.oninput = change;
  white.oninput = change;
  cell.append(rgb);
  if(column.white) cell.append(' W ', white);
  return cell;
}

function renderChase(){
  $('ch-delete').disabled = !chaseDraft;
  $('ch-editor').style.display = chaseDraft ? 'block' : 'none';
  if(!chaseDraft) return;
  $('ch-name').value = chaseDraft.name;
  $('ch-speed').value = chaseDraft.speedMs;
  const table = $('ch-table');
  table.innerHTML = '';
  const head = table.insertRow();
  ['Step', 'Fade ms', ...chaseColumns.map(c => c.name), ''].forEach(text => {
    const th = document.createElement('th');
    th.textContent = text;
    head.appendChild(th);
  });
  const count = chaseDraft.steps.length;
  chaseDraft.steps.forEach((step, i) => {
    const row = table.insertRow();
    row.insertCell().textContent = i + 1;
    const fade = document.createElement('input');
    fade.type = 'number';
    fade.min = 0; fade.step = 100;
    fade.value = step.fadeMs;
    fade.setAttribute('aria-label', `Step ${i + 1} fade in milliseconds`);
    fade.oninput = () => { step.fadeMs = Number(fade.value); chaseDirty = true; };
    row.insertCell().appendChild(fade);
    chaseColumns.forEach(column => row.appendChild(chaseColorInputs(step, i + 1, column)));
    const actions = document.createElement('div');  // flex on the cell itself would misalign it
    actions.className = 'fixture-actions';
    row.insertCell().appendChild(actions);
    const button = (label, title, disabled, onclick) => {
      const b = document.createElement('button');
      b.type = 'button';
      b.textContent = label;
      b.setAttribute('aria-label', `${title} step ${i + 1}`);
      b.disabled = disabled;
      b.onclick = onclick;
      actions.appendChild(b);
    };
    button('Duplicate', 'Duplicate', count >= 32,
      () => editSteps(s => s.splice(i + 1, 0, {fadeMs: step.fadeMs, colors: {...step.colors}})));
    button('Up', 'Move up', i === 0, () => editSteps(s => s.splice(i - 1, 0, ...s.splice(i, 1))));
    button('Down', 'Move down', i === count - 1, () => editSteps(s => s.splice(i + 1, 0, ...s.splice(i, 1))));
    button('\u00d7', 'Remove', count <= 1, () => editSteps(s => s.splice(i, 1)));
  });
  $('ch-add').disabled = count >= 32;
  if(!chaseColumns.length) chaseMessage('No fixtures with color or dimmer channels patched yet.', 'error');
}

async function saveChase(start){
  const draft = chaseDraft, card = $('tab-chases');
  if(card.inert) return; // a save is already running
  // without the columns every color would be saved away
  if(!chaseColumns.length){ chaseMessage('No fixtures loaded. Open the Chases tab again.', 'error'); return; }
  chaseMessage('');
  card.inert = true; // no second save and no edits that would be taken as saved
  try{
    const saved = await postJson('/api/chases', {
      id: draft.id || undefined,
      name: draft.name.trim(),
      speedMs: draft.speedMs,
      fixtures: chaseColumns.map(c => c.id),
      steps: draft.steps.map(step => ({fadeMs: step.fadeMs, colors: chaseColumns.map(c => step.colors[c.id] || BLACK)}))
    });
    draft.id = saved.id;
    chaseDirty = false;
    await refreshChaseList();
    if(start) await postJson('/api/effect', {effect: 'custom', chase: draft.id, running: true});
    chaseMessage(start ? 'Saved and started.' : 'Saved.', 'ok');
    refreshEffect();
  }catch(e){ chaseMessage(e.message, 'error'); }
  finally{ card.inert = false; }
}

async function deleteChase(){
  if(!chaseDraft || !confirm(`Delete the chase "${chaseDraft.name}"?`)) return;
  try{
    if(chaseDraft.id) await postJson('/api/chases/delete', {id: chaseDraft.id});
    chaseDraft = null;
    chaseDirty = false;
    chaseMessage('Deleted.', 'ok');
    renderChase();
    await refreshChaseList();
    if(chaseList.length) await openChase(chaseList[0].id);
  }catch(e){ chaseMessage(e.message, 'error'); }
}

function selectEffect(effect){
  const chase = Number($('fx2-chase').value);
  sendEffect(effect === 'custom' && chase ? {effect, chase} : {effect});
}

async function refreshAll(){
  await refreshStatus();
  await refreshProfiles();
  await refreshFixtures();
  await refreshPresets();
  await refreshArtnet();
  await refreshChaseList().catch(() => {});
  await refreshEffect();
  renderDmxState();
}

resetProfileForm();
connectWs();
refreshAll();
setInterval(refreshStatus, 5000);
setInterval(refreshArtnet, 3000);
setInterval(refreshEffect, 3000);
</script>
</body>
</html>
)HTMLDOC";

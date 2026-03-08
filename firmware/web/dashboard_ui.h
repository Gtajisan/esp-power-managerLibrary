/*
 * ESP-PowerManager-Pro — dashboard_ui.h
 * Developer: Farhan | ffjisan804@gmail.com
 * Full single-file embedded HTML/CSS/JS dashboard
 */
#pragma once

static const char DASHBOARD_HTML[] PROGMEM = R"rawhtml(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>ESP-PowerManager-Pro</title>
<style>
  @import url('https://fonts.googleapis.com/css2?family=JetBrains+Mono:wght@300;400;600;700&display=swap');

  :root {
    --bg:      #07090f;
    --bg2:     #0d1117;
    --bg3:     #111827;
    --border:  #1a2332;
    --green:   #00ff88;
    --cyan:    #00d4ff;
    --amber:   #ffaa00;
    --red:     #ff3355;
    --purple:  #9d5cff;
    --text:    #c9d1d9;
    --dim:     #4a5568;
    --glow:    0 0 20px rgba(0,255,136,0.15);
  }

  * { box-sizing:border-box; margin:0; padding:0; }

  body {
    background: var(--bg);
    color: var(--text);
    font-family: 'JetBrains Mono', monospace;
    font-size: 13px;
    min-height: 100vh;
    overflow-x: hidden;
  }

  /* Scanline overlay */
  body::before {
    content:'';
    position:fixed; inset:0;
    background: repeating-linear-gradient(
      0deg, transparent, transparent 2px,
      rgba(0,255,136,0.015) 2px, rgba(0,255,136,0.015) 4px
    );
    pointer-events:none; z-index:9999;
  }

  /* ── Top Bar ── */
  .topbar {
    background: var(--bg2);
    border-bottom: 1px solid var(--border);
    padding: 12px 20px;
    display: flex;
    align-items: center;
    justify-content: space-between;
    position: sticky; top:0; z-index:100;
  }
  .topbar-brand {
    display:flex; align-items:center; gap:10px;
  }
  .topbar-brand .logo {
    width:32px; height:32px;
    background: linear-gradient(135deg, var(--green), var(--cyan));
    border-radius:6px;
    display:flex; align-items:center; justify-content:center;
    font-weight:700; font-size:14px; color:#000;
  }
  .topbar-brand h1 {
    font-size:15px; font-weight:700;
    background: linear-gradient(90deg, var(--green), var(--cyan));
    -webkit-background-clip:text; -webkit-text-fill-color:transparent;
  }
  .topbar-right { display:flex; align-items:center; gap:16px; }
  .status-dot {
    width:8px; height:8px; border-radius:50%;
    background:var(--green);
    box-shadow:0 0 8px var(--green);
    animation: pulse 2s infinite;
  }
  @keyframes pulse { 0%,100%{opacity:1} 50%{opacity:.4} }

  /* ── Nav Tabs ── */
  .nav { display:flex; background:var(--bg2); border-bottom:1px solid var(--border); overflow-x:auto; }
  .nav-tab {
    padding:10px 18px; cursor:pointer; border-bottom:2px solid transparent;
    color:var(--dim); transition:all .2s; white-space:nowrap; font-size:12px;
  }
  .nav-tab:hover { color:var(--text); background:rgba(255,255,255,.03); }
  .nav-tab.active { color:var(--green); border-bottom-color:var(--green); }

  /* ── Layout ── */
  .main { padding:16px; max-width:1400px; margin:0 auto; }
  .grid-4 { display:grid; grid-template-columns:repeat(4,1fr); gap:12px; margin-bottom:16px; }
  .grid-2 { display:grid; grid-template-columns:1fr 1fr; gap:12px; margin-bottom:16px; }
  .grid-3 { display:grid; grid-template-columns:repeat(3,1fr); gap:12px; margin-bottom:16px; }
  @media(max-width:900px){ .grid-4{grid-template-columns:repeat(2,1fr)} .grid-2{grid-template-columns:1fr} .grid-3{grid-template-columns:1fr} }
  @media(max-width:500px){ .grid-4{grid-template-columns:1fr} }

  /* ── Cards ── */
  .card {
    background:var(--bg2);
    border:1px solid var(--border);
    border-radius:10px;
    padding:16px;
    transition:border-color .2s;
  }
  .card:hover { border-color:rgba(0,255,136,.25); box-shadow:var(--glow); }
  .card-header {
    display:flex; align-items:center; justify-content:space-between;
    margin-bottom:12px; padding-bottom:10px;
    border-bottom:1px solid var(--border);
  }
  .card-title { font-size:11px; font-weight:600; color:var(--dim); text-transform:uppercase; letter-spacing:.08em; }
  .card-icon { font-size:16px; }

  /* ── Stat Cards ── */
  .stat-val { font-size:26px; font-weight:700; color:var(--green); line-height:1; }
  .stat-unit { font-size:11px; color:var(--dim); margin-left:4px; }
  .stat-label { font-size:11px; color:var(--dim); margin-top:4px; }
  .stat-sub { font-size:12px; color:var(--text); margin-top:6px; }

  /* ── Progress Bars ── */
  .prog-wrap { margin-top:8px; }
  .prog-label { display:flex; justify-content:space-between; margin-bottom:4px; font-size:11px; color:var(--dim); }
  .prog-bar { height:6px; background:var(--bg3); border-radius:3px; overflow:hidden; }
  .prog-fill { height:100%; border-radius:3px; transition:width .6s ease; }
  .prog-green  { background:linear-gradient(90deg,#00cc66,var(--green)); }
  .prog-cyan   { background:linear-gradient(90deg,#0099cc,var(--cyan)); }
  .prog-amber  { background:linear-gradient(90deg,#cc8800,var(--amber)); }
  .prog-red    { background:linear-gradient(90deg,#cc1133,var(--red)); }

  /* ── Tables ── */
  .tbl-wrap { overflow-x:auto; }
  table { width:100%; border-collapse:collapse; font-size:12px; }
  th {
    padding:8px 10px; text-align:left; font-size:10px; font-weight:600;
    color:var(--dim); text-transform:uppercase; letter-spacing:.06em;
    border-bottom:1px solid var(--border); white-space:nowrap;
  }
  td { padding:8px 10px; border-bottom:1px solid rgba(26,35,50,.5); }
  tr:hover td { background:rgba(0,255,136,.03); }
  tr:last-child td { border-bottom:none; }

  /* ── Badges ── */
  .badge {
    display:inline-flex; align-items:center; padding:2px 7px;
    border-radius:4px; font-size:10px; font-weight:600; letter-spacing:.04em;
  }
  .badge-green  { background:rgba(0,255,136,.12); color:var(--green); border:1px solid rgba(0,255,136,.2); }
  .badge-cyan   { background:rgba(0,212,255,.12); color:var(--cyan);  border:1px solid rgba(0,212,255,.2); }
  .badge-amber  { background:rgba(255,170,0,.12);  color:var(--amber); border:1px solid rgba(255,170,0,.2); }
  .badge-red    { background:rgba(255,51,85,.12);   color:var(--red);   border:1px solid rgba(255,51,85,.2); }
  .badge-purple { background:rgba(157,92,255,.12);  color:var(--purple);border:1px solid rgba(157,92,255,.2);}
  .badge-gray   { background:rgba(74,85,104,.2);    color:var(--dim);   border:1px solid rgba(74,85,104,.3); }

  /* ── Buttons ── */
  .btn {
    padding:7px 14px; border-radius:6px; border:none; cursor:pointer;
    font-family:inherit; font-size:12px; font-weight:600;
    transition:all .2s; display:inline-flex; align-items:center; gap:6px;
  }
  .btn-green  { background:rgba(0,255,136,.15); color:var(--green); border:1px solid rgba(0,255,136,.3); }
  .btn-green:hover  { background:rgba(0,255,136,.25); box-shadow:0 0 12px rgba(0,255,136,.2); }
  .btn-red    { background:rgba(255,51,85,.15);  color:var(--red);   border:1px solid rgba(255,51,85,.3); }
  .btn-red:hover    { background:rgba(255,51,85,.25); }
  .btn-cyan   { background:rgba(0,212,255,.15);  color:var(--cyan);  border:1px solid rgba(0,212,255,.3); }
  .btn-cyan:hover   { background:rgba(0,212,255,.25); }
  .btn-amber  { background:rgba(255,170,0,.15);  color:var(--amber); border:1px solid rgba(255,170,0,.3); }
  .btn-amber:hover  { background:rgba(255,170,0,.25); }
  .btn:disabled { opacity:.4; cursor:not-allowed; }

  /* ── Signal Bars ── */
  .sig { display:inline-flex; align-items:flex-end; gap:2px; height:14px; }
  .sig span { width:3px; border-radius:1px; background:var(--border); }
  .sig span.on { background:var(--green); }
  .sig span:nth-child(1){height:25%}
  .sig span:nth-child(2){height:50%}
  .sig span:nth-child(3){height:75%}
  .sig span:nth-child(4){height:100%}

  /* ── Log Stream ── */
  .log-box {
    background:var(--bg); border:1px solid var(--border); border-radius:6px;
    height:220px; overflow-y:auto; padding:10px; font-size:11px;
    font-family:'JetBrains Mono',monospace;
  }
  .log-box::-webkit-scrollbar { width:4px; }
  .log-box::-webkit-scrollbar-track { background:var(--bg); }
  .log-box::-webkit-scrollbar-thumb { background:var(--border); border-radius:2px; }
  .log-entry { padding:2px 0; border-bottom:1px solid rgba(26,35,50,.4); }
  .log-INF { color:var(--cyan); } .log-WRN { color:var(--amber); }
  .log-ERR { color:var(--red);  } .log-ATK { color:var(--purple); }
  .log-DBG { color:var(--dim);  }

  /* ── Packet Counter ── */
  .pkt-counter { font-size:36px; font-weight:700; color:var(--cyan); text-align:center; }
  .pkt-grid { display:grid; grid-template-columns:repeat(3,1fr); gap:8px; margin-top:12px; }
  .pkt-item { text-align:center; }
  .pkt-item .val { font-size:18px; font-weight:700; }
  .pkt-item .lbl { font-size:10px; color:var(--dim); margin-top:2px; }

  /* ── Mode Selector ── */
  .mode-grid { display:grid; grid-template-columns:repeat(3,1fr); gap:8px; }
  .mode-btn {
    padding:10px 8px; border-radius:8px; border:1px solid var(--border);
    background:var(--bg3); cursor:pointer; text-align:center;
    transition:all .2s; font-family:inherit;
  }
  .mode-btn:hover { border-color:var(--green); background:rgba(0,255,136,.05); }
  .mode-btn.active { border-color:var(--green); background:rgba(0,255,136,.1); color:var(--green); }
  .mode-btn .mode-icon { font-size:20px; display:block; margin-bottom:4px; }
  .mode-btn .mode-name { font-size:11px; font-weight:600; color:var(--text); }
  .mode-btn .mode-ma   { font-size:10px; color:var(--dim); margin-top:2px; }

  /* ── Attack Console ── */
  .attack-warning {
    background:rgba(255,51,85,.08); border:1px solid rgba(255,51,85,.25);
    border-radius:8px; padding:12px; margin-bottom:14px; font-size:12px; color:var(--red);
  }
  .target-input {
    background:var(--bg3); border:1px solid var(--border); border-radius:6px;
    padding:8px 12px; color:var(--text); font-family:inherit; font-size:12px;
    width:100%; outline:none;
  }
  .target-input:focus { border-color:var(--green); }

  /* ── Scan Animation ── */
  @keyframes radar { 0%{transform:rotate(0deg)} 100%{transform:rotate(360deg)} }
  .scan-radar {
    width:60px; height:60px; border:2px solid var(--border);
    border-radius:50%; margin:0 auto; position:relative;
  }
  .scan-radar::after {
    content:''; position:absolute; inset:0; border-radius:50%;
    background:conic-gradient(transparent 270deg, rgba(0,255,136,.4) 360deg);
    animation: radar 1.5s linear infinite;
  }
  .scan-radar::before {
    content:''; position:absolute; top:50%; left:50%;
    width:2px; height:50%; transform-origin:bottom;
    background:var(--green); transform:translateX(-50%);
    animation: radar 1.5s linear infinite;
  }

  /* ── Page Sections ── */
  .page { display:none; }
  .page.active { display:block; }

  /* ── Footer ── */
  .footer {
    text-align:center; padding:16px; color:var(--dim); font-size:11px;
    border-top:1px solid var(--border); margin-top:20px;
  }
  .footer a { color:var(--green); text-decoration:none; }

  /* ── Toast ── */
  #toast {
    position:fixed; bottom:20px; right:20px; padding:10px 16px;
    background:var(--bg2); border:1px solid var(--green);
    border-radius:8px; color:var(--green); font-size:12px;
    display:none; z-index:9998; box-shadow:var(--glow);
  }
</style>
</head>
<body>

<!-- Top Bar -->
<div class="topbar">
  <div class="topbar-brand">
    <div class="logo">EP</div>
    <h1>ESP-PowerManager-Pro</h1>
  </div>
  <div class="topbar-right">
    <span style="color:var(--dim);font-size:11px" id="uptime-bar">UP: 0s</span>
    <div class="status-dot"></div>
    <span style="color:var(--green);font-size:11px">ONLINE</span>
  </div>
</div>

<!-- Nav -->
<div class="nav">
  <div class="nav-tab active" onclick="showPage('dashboard')">⬡ Dashboard</div>
  <div class="nav-tab" onclick="showPage('scanner')">◎ WiFi Scanner</div>
  <div class="nav-tab" onclick="showPage('power')">⚡ Power</div>
  <div class="nav-tab" onclick="showPage('packets')">◈ Packets</div>
  <div class="nav-tab" onclick="showPage('attack')">⚔ PenTest</div>
  <div class="nav-tab" onclick="showPage('logs')">◻ Logs</div>
  <div class="nav-tab" onclick="showPage('system')">◑ System</div>
</div>

<div class="main">

<!-- ═══════════════ DASHBOARD PAGE ═══════════════ -->
<div id="page-dashboard" class="page active">
  <div class="grid-4">
    <div class="card">
      <div class="card-header"><span class="card-title">Networks</span><span class="card-icon">◎</span></div>
      <div class="stat-val" id="d-nets">0</div>
      <div class="stat-label">networks detected</div>
      <div class="prog-wrap">
        <div class="prog-bar"><div class="prog-fill prog-green" id="d-nets-bar" style="width:0%"></div></div>
      </div>
    </div>
    <div class="card">
      <div class="card-header"><span class="card-title">Battery</span><span class="card-icon">⚡</span></div>
      <div><span class="stat-val" id="d-bat">--</span><span class="stat-unit">%</span></div>
      <div class="stat-sub" id="d-bat-v">-- V</div>
      <div class="prog-wrap">
        <div class="prog-bar"><div class="prog-fill prog-green" id="d-bat-bar" style="width:0%"></div></div>
      </div>
    </div>
    <div class="card">
      <div class="card-header"><span class="card-title">Free RAM</span><span class="card-icon">◑</span></div>
      <div><span class="stat-val" id="d-ram">--</span><span class="stat-unit">KB</span></div>
      <div class="stat-label">of <span id="d-ram-total">--</span> KB total</div>
      <div class="prog-wrap">
        <div class="prog-bar"><div class="prog-fill prog-cyan" id="d-ram-bar" style="width:0%"></div></div>
      </div>
    </div>
    <div class="card">
      <div class="card-header"><span class="card-title">Packets</span><span class="card-icon">◈</span></div>
      <div class="stat-val" id="d-pkts">0</div>
      <div class="stat-label">sniffed total</div>
      <div class="stat-sub" id="d-pkt-mode">Sniffer: IDLE</div>
    </div>
  </div>

  <div class="grid-2">
    <div class="card">
      <div class="card-header"><span class="card-title">Power Mode</span></div>
      <div style="display:flex;align-items:center;gap:12px;margin-bottom:10px">
        <div style="font-size:32px" id="d-mode-icon">⚡</div>
        <div>
          <div style="font-size:18px;font-weight:700;color:var(--green)" id="d-pmode">NORMAL</div>
          <div style="font-size:11px;color:var(--dim)" id="d-pmode-ma">~80 mA</div>
        </div>
      </div>
      <div class="prog-wrap">
        <div class="prog-label"><span>CPU Frequency</span><span id="d-cpu-freq">--</span></div>
        <div class="prog-bar"><div class="prog-fill prog-amber" id="d-cpu-bar" style="width:0%"></div></div>
      </div>
    </div>
    <div class="card">
      <div class="card-header">
        <span class="card-title">Quick Actions</span>
      </div>
      <div style="display:grid;grid-template-columns:1fr 1fr;gap:8px">
        <button class="btn btn-green" onclick="triggerScan()">◎ Scan WiFi</button>
        <button class="btn btn-cyan" onclick="showPage('packets')">◈ Sniff Pkts</button>
        <button class="btn btn-amber" onclick="showPage('power')">⚡ Power Mgr</button>
        <button class="btn btn-red" onclick="showPage('attack')">⚔ PenTest</button>
      </div>
      <div style="margin-top:12px;padding-top:10px;border-top:1px solid var(--border)">
        <div style="font-size:11px;color:var(--dim);margin-bottom:6px">Connected Clients</div>
        <div style="font-size:22px;font-weight:700;color:var(--cyan)" id="d-clients">0</div>
      </div>
    </div>
  </div>

  <div class="card">
    <div class="card-header"><span class="card-title">Network Environment Overview</span></div>
    <div class="tbl-wrap">
      <table id="d-net-table">
        <thead><tr><th>#</th><th>SSID</th><th>BSSID</th><th>Signal</th><th>CH</th><th>Security</th><th>Risk</th></tr></thead>
        <tbody id="d-net-body"><tr><td colspan="7" style="text-align:center;color:var(--dim);padding:20px">No scan data — click Scan WiFi</td></tr></tbody>
      </table>
    </div>
  </div>
</div>

<!-- ═══════════════ SCANNER PAGE ═══════════════ -->
<div id="page-scanner" class="page">
  <div style="display:flex;align-items:center;justify-content:space-between;margin-bottom:16px">
    <div>
      <div style="font-size:16px;font-weight:700;color:var(--green)">WiFi Scanner</div>
      <div style="font-size:11px;color:var(--dim)">Discover and analyze nearby networks</div>
    </div>
    <div style="display:flex;gap:8px">
      <button class="btn btn-green" id="scan-btn" onclick="triggerScan()">◎ Start Scan</button>
      <button class="btn btn-cyan" onclick="downloadScan()">⬇ Export JSON</button>
    </div>
  </div>

  <div id="scan-anim" style="display:none;text-align:center;padding:30px">
    <div class="scan-radar"></div>
    <div style="margin-top:12px;color:var(--green);font-size:13px">Scanning networks...</div>
  </div>

  <div class="grid-3" id="scan-summary" style="display:none">
    <div class="card"><div class="card-header"><span class="card-title">Total Found</span></div><div class="stat-val" id="s-total">0</div></div>
    <div class="card"><div class="card-header"><span class="card-title">Open Networks</span></div><div class="stat-val" style="color:var(--red)" id="s-open">0</div></div>
    <div class="card"><div class="card-header"><span class="card-title">WPS Enabled</span></div><div class="stat-val" style="color:var(--amber)" id="s-wps">0</div></div>
  </div>

  <div class="card">
    <div class="card-header">
      <span class="card-title">Scan Results</span>
      <input type="text" id="scan-filter" class="target-input" placeholder="Filter SSID..." style="width:180px;padding:4px 8px" oninput="filterTable()">
    </div>
    <div class="tbl-wrap">
      <table>
        <thead><tr><th>#</th><th>SSID</th><th>BSSID</th><th>Signal</th><th>CH</th><th>Encryption</th><th>WPS</th><th>Vendor</th><th>Risk</th></tr></thead>
        <tbody id="scan-body"><tr><td colspan="9" style="text-align:center;color:var(--dim);padding:20px">Run a scan to see results</td></tr></tbody>
      </table>
    </div>
  </div>
</div>

<!-- ═══════════════ POWER PAGE ═══════════════ -->
<div id="page-power" class="page">
  <div style="margin-bottom:16px">
    <div style="font-size:16px;font-weight:700;color:var(--green)">Power Management</div>
    <div style="font-size:11px;color:var(--dim)">Control CPU frequency and power states</div>
  </div>

  <div class="grid-2">
    <div class="card">
      <div class="card-header"><span class="card-title">Battery Status</span></div>
      <div style="text-align:center;padding:10px">
        <div style="font-size:48px;font-weight:700;color:var(--green)" id="p-bat-pct">--%</div>
        <div style="font-size:14px;color:var(--dim)" id="p-bat-v">-- V</div>
      </div>
      <div class="prog-wrap">
        <div class="prog-label"><span>Charge Level</span><span id="p-bat-label">--%</span></div>
        <div class="prog-bar" style="height:10px"><div class="prog-fill prog-green" id="p-bat-bar" style="width:0%"></div></div>
      </div>
      <div style="margin-top:12px;font-size:11px;color:var(--dim)" id="p-bat-status">--</div>
    </div>

    <div class="card">
      <div class="card-header"><span class="card-title">CPU Statistics</span></div>
      <div class="prog-wrap" style="margin-bottom:10px">
        <div class="prog-label"><span>CPU Frequency</span><span id="p-cpu-freq">-- MHz</span></div>
        <div class="prog-bar"><div class="prog-fill prog-cyan" id="p-cpu-bar" style="width:0%"></div></div>
      </div>
      <div class="prog-wrap" style="margin-bottom:10px">
        <div class="prog-label"><span>Free Heap</span><span id="p-heap">-- KB</span></div>
        <div class="prog-bar"><div class="prog-fill prog-amber" id="p-heap-bar" style="width:0%"></div></div>
      </div>
      <div style="font-size:11px;color:var(--dim)">Est. Current: <span style="color:var(--green)" id="p-current">-- mA</span></div>
      <div style="font-size:11px;color:var(--dim);margin-top:4px">Uptime: <span style="color:var(--text)" id="p-uptime">--</span></div>
    </div>
  </div>

  <div class="card">
    <div class="card-header"><span class="card-title">Power Mode Selector</span></div>
    <div class="mode-grid">
      <button class="mode-btn" onclick="setPowerMode('ECO')" data-mode="ECO">
        <span class="mode-icon">🌿</span>
        <div class="mode-name">ECO</div>
        <div class="mode-ma">~20 mA · 80MHz</div>
      </button>
      <button class="mode-btn active" onclick="setPowerMode('NORMAL')" data-mode="NORMAL">
        <span class="mode-icon">⚡</span>
        <div class="mode-name">NORMAL</div>
        <div class="mode-ma">~80 mA · 160MHz</div>
      </button>
      <button class="mode-btn" onclick="setPowerMode('TURBO')" data-mode="TURBO">
        <span class="mode-icon">🚀</span>
        <div class="mode-name">TURBO</div>
        <div class="mode-ma">~160 mA · 240MHz</div>
      </button>
      <button class="mode-btn" onclick="setPowerMode('MODEM_SLEEP')" data-mode="MODEM_SLEEP">
        <span class="mode-icon">📡</span>
        <div class="mode-name">MODEM SLEEP</div>
        <div class="mode-ma">~15 mA</div>
      </button>
      <button class="mode-btn" onclick="setPowerMode('LIGHT_SLEEP')" data-mode="LIGHT_SLEEP">
        <span class="mode-icon">💤</span>
        <div class="mode-name">LIGHT SLEEP</div>
        <div class="mode-ma">~1 mA</div>
      </button>
      <button class="mode-btn" onclick="if(confirm('Deep sleep will restart in 30s. Continue?')) setPowerMode('DEEP_SLEEP')" data-mode="DEEP_SLEEP">
        <span class="mode-icon">🔴</span>
        <div class="mode-name">DEEP SLEEP</div>
        <div class="mode-ma">~0.01 mA · 30s</div>
      </button>
    </div>
  </div>
</div>

<!-- ═══════════════ PACKETS PAGE ═══════════════ -->
<div id="page-packets" class="page">
  <div style="display:flex;align-items:center;justify-content:space-between;margin-bottom:16px">
    <div>
      <div style="font-size:16px;font-weight:700;color:var(--cyan)">Packet Monitor</div>
      <div style="font-size:11px;color:var(--dim)">Promiscuous mode packet capture and analysis</div>
    </div>
    <div style="display:flex;gap:8px">
      <button class="btn btn-cyan" id="sniff-btn" onclick="toggleSniffer()">▶ Start Sniffing</button>
    </div>
  </div>

  <div class="card" style="margin-bottom:16px">
    <div class="pkt-counter" id="pkt-total">0</div>
    <div style="text-align:center;color:var(--dim);font-size:11px;margin:4px 0 12px">Total Packets Captured</div>
    <div class="pkt-grid">
      <div class="pkt-item"><div class="val" style="color:var(--green)" id="pkt-mgmt">0</div><div class="lbl">Management</div></div>
      <div class="pkt-item"><div class="val" style="color:var(--cyan)" id="pkt-data">0</div><div class="lbl">Data</div></div>
      <div class="pkt-item"><div class="val" style="color:var(--amber)" id="pkt-ctrl">0</div><div class="lbl">Control</div></div>
      <div class="pkt-item"><div class="val" style="color:var(--red)" id="pkt-deauth">0</div><div class="lbl">Deauth</div></div>
      <div class="pkt-item"><div class="val" style="color:var(--purple)" id="pkt-beacon">0</div><div class="lbl">Beacon</div></div>
      <div class="pkt-item"><div class="val" style="color:var(--text)" id="pkt-probe">0</div><div class="lbl">Probe</div></div>
    </div>
  </div>

  <div class="card">
    <div class="card-header"><span class="card-title">Channel</span></div>
    <div style="display:flex;align-items:center;gap:10px">
      <span style="color:var(--dim);font-size:12px">Current channel:</span>
      <span style="color:var(--cyan);font-size:18px;font-weight:700" id="pkt-channel">1</span>
      <div style="margin-left:auto;display:flex;gap:6px">
        <button class="btn btn-cyan" onclick="setChannel('hop')">↺ Auto Hop</button>
      </div>
    </div>
  </div>
</div>

<!-- ═══════════════ ATTACK PAGE ═══════════════ -->
<div id="page-attack" class="page">
  <div class="attack-warning">
    ⚠ ETHICAL USE ONLY — These tools are for authorized penetration testing on networks you own or have explicit permission to test. Unauthorized use is illegal.
  </div>

  <div class="grid-2">
    <div class="card">
      <div class="card-header"><span class="card-title">Deauth Tool</span><span class="badge badge-red">ATTACK</span></div>
      <div style="display:grid;gap:8px;margin-bottom:12px">
        <div>
          <div style="font-size:11px;color:var(--dim);margin-bottom:4px">Target BSSID (AP MAC)</div>
          <input class="target-input" id="att-bssid" placeholder="AA:BB:CC:DD:EE:FF">
        </div>
        <div>
          <div style="font-size:11px;color:var(--dim);margin-bottom:4px">Channel</div>
          <input class="target-input" id="att-ch" placeholder="1-13" type="number" min="1" max="13">
        </div>
        <div>
          <div style="font-size:11px;color:var(--dim);margin-bottom:4px">Frame Count</div>
          <input class="target-input" id="att-count" placeholder="100" type="number" value="100">
        </div>
      </div>
      <div style="display:flex;gap:8px">
        <button class="btn btn-red" onclick="sendDeauth()">⚔ Send Deauth</button>
        <button class="btn btn-amber" onclick="stopAttack()">■ Stop</button>
      </div>
      <div style="margin-top:10px;font-size:11px;color:var(--dim)" id="att-status">Status: IDLE</div>
    </div>

    <div class="card">
      <div class="card-header"><span class="card-title">Beacon Flood</span><span class="badge badge-amber">TEST</span></div>
      <div style="display:grid;gap:8px;margin-bottom:12px">
        <div>
          <div style="font-size:11px;color:var(--dim);margin-bottom:4px">Fake SSID Name</div>
          <input class="target-input" id="bfl-ssid" placeholder="TestNetwork">
        </div>
        <div>
          <div style="font-size:11px;color:var(--dim);margin-bottom:4px">Channel</div>
          <input class="target-input" id="bfl-ch" placeholder="6" type="number" min="1" max="13">
        </div>
        <div>
          <div style="font-size:11px;color:var(--dim);margin-bottom:4px">Beacon Count</div>
          <input class="target-input" id="bfl-count" placeholder="50" type="number" value="50">
        </div>
      </div>
      <button class="btn btn-amber" onclick="beaconFlood()">◉ Send Beacons</button>
      <div style="margin-top:10px;font-size:11px;color:var(--dim)" id="bfl-status">Status: IDLE</div>
    </div>
  </div>

  <div class="card">
    <div class="card-header"><span class="card-title">Target from Scan</span></div>
    <div style="font-size:11px;color:var(--dim);margin-bottom:8px">Select a target from last scan results</div>
    <div class="tbl-wrap">
      <table>
        <thead><tr><th>SSID</th><th>BSSID</th><th>CH</th><th>Risk</th><th>Action</th></tr></thead>
        <tbody id="attack-net-body"><tr><td colspan="5" style="text-align:center;color:var(--dim);padding:12px">Run WiFi scan first</td></tr></tbody>
      </table>
    </div>
  </div>
</div>

<!-- ═══════════════ LOGS PAGE ═══════════════ -->
<div id="page-logs" class="page">
  <div style="display:flex;align-items:center;justify-content:space-between;margin-bottom:16px">
    <div>
      <div style="font-size:16px;font-weight:700">System Logs</div>
      <div style="font-size:11px;color:var(--dim)">Real-time log stream from ESP32</div>
    </div>
    <div style="display:flex;gap:8px">
      <button class="btn btn-green" onclick="fetchLogs()">↻ Refresh</button>
      <button class="btn btn-red" onclick="clearLogs()">✕ Clear</button>
    </div>
  </div>
  <div class="card">
    <div class="log-box" id="log-stream">
      <div class="log-entry log-INF">[SYS] Dashboard loaded</div>
    </div>
  </div>
</div>

<!-- ═══════════════ SYSTEM PAGE ═══════════════ -->
<div id="page-system" class="page">
  <div style="margin-bottom:16px">
    <div style="font-size:16px;font-weight:700">System Information</div>
    <div style="font-size:11px;color:var(--dim)">Hardware diagnostics and device details</div>
  </div>
  <div class="grid-2">
    <div class="card">
      <div class="card-header"><span class="card-title">Device Info</span></div>
      <table style="font-size:12px">
        <tr><td style="color:var(--dim);padding:5px 0">Platform</td><td id="si-platform" style="color:var(--green)">--</td></tr>
        <tr><td style="color:var(--dim);padding:5px 0">Chip Model</td><td id="si-chip">--</td></tr>
        <tr><td style="color:var(--dim);padding:5px 0">CPU Cores</td><td id="si-cores">--</td></tr>
        <tr><td style="color:var(--dim);padding:5px 0">CPU Freq</td><td id="si-freq">--</td></tr>
        <tr><td style="color:var(--dim);padding:5px 0">MAC Address</td><td id="si-mac" style="color:var(--cyan)">--</td></tr>
        <tr><td style="color:var(--dim);padding:5px 0">Flash Size</td><td id="si-flash">--</td></tr>
        <tr><td style="color:var(--dim);padding:5px 0">SDK Version</td><td id="si-sdk">--</td></tr>
        <tr><td style="color:var(--dim);padding:5px 0">Temperature</td><td id="si-temp" style="color:var(--amber)">--</td></tr>
      </table>
    </div>
    <div class="card">
      <div class="card-header"><span class="card-title">Developer Info</span></div>
      <div style="padding:8px 0">
        <div style="font-size:24px;font-weight:700;color:var(--green);margin-bottom:4px">Farhan</div>
        <div style="font-size:12px;color:var(--dim);margin-bottom:8px">ESP32 Security & Power Toolkit</div>
        <div style="font-size:12px;margin-bottom:4px">📧 <a href="mailto:ffjisan804@gmail.com" style="color:var(--cyan)">ffjisan804@gmail.com</a></div>
        <div style="font-size:12px;margin-bottom:12px">⚡ <a href="https://github.com/Gtajisan" target="_blank" style="color:var(--green)">github.com/Gtajisan</a></div>
        <div class="badge badge-green">v1.0.0</div>&nbsp;
        <div class="badge badge-cyan" style="display:inline-flex">ESP32/8266</div>&nbsp;
        <div class="badge badge-purple" style="display:inline-flex">MIT License</div>
      </div>
    </div>
  </div>
</div>

</div><!-- end .main -->

<div class="footer">
  ESP-PowerManager-Pro v1.0.0 &nbsp;|&nbsp;
  Developer: <a href="mailto:ffjisan804@gmail.com">Farhan</a> &nbsp;|&nbsp;
  <a href="https://github.com/Gtajisan" target="_blank">GitHub</a> &nbsp;|&nbsp;
  For educational and authorized use only
</div>

<div id="toast"></div>

<script>
const API = '';
let scanData = [];
let sniffing = false;
let refreshTimer;

// ── Navigation ──────────────────────────────────────────────────
function showPage(name) {
  document.querySelectorAll('.page').forEach(p => p.classList.remove('active'));
  document.querySelectorAll('.nav-tab').forEach(t => t.classList.remove('active'));
  document.getElementById('page-' + name).classList.add('active');
  event.target.classList.add('active');
  if (name === 'logs') fetchLogs();
  if (name === 'system') fetchSystem();
}

// ── Toast ───────────────────────────────────────────────────────
function toast(msg, color='var(--green)') {
  const t = document.getElementById('toast');
  t.textContent = msg; t.style.borderColor = color;
  t.style.color = color; t.style.display = 'block';
  setTimeout(() => t.style.display = 'none', 2500);
}

// ── API Call ────────────────────────────────────────────────────
async function api(path, method='GET', body=null) {
  try {
    const opts = { method, headers:{'Content-Type':'application/json','X-Token':'ESP32PRO-TOKEN-2024'} };
    if (body) opts.body = JSON.stringify(body);
    const r = await fetch(API + path, opts);
    if (!r.ok) throw new Error('HTTP ' + r.status);
    return await r.json();
  } catch(e) {
    console.warn('API error:', path, e.message);
    return null;
  }
}

// ── Dashboard Refresh ───────────────────────────────────────────
async function refreshDashboard() {
  const [pwr, pkt, info] = await Promise.all([
    api('/api/power'), api('/api/wifi/packets'), api('/api/info')
  ]);

  if (pwr) {
    document.getElementById('d-bat').textContent = pwr.battery_pct ?? '--';
    document.getElementById('d-bat-v').textContent = (pwr.battery_v ?? '--') + ' V';
    document.getElementById('d-bat-bar').style.width = (pwr.battery_pct ?? 0) + '%';
    document.getElementById('d-pmode').textContent = pwr.mode ?? '--';
    document.getElementById('d-pmode-ma').textContent = '~' + (pwr.current_ma ?? '--') + ' mA';
    const cpuPct = Math.round(((pwr.cpu_mhz||80)/240)*100);
    document.getElementById('d-cpu-freq').textContent = (pwr.cpu_mhz??'--') + ' MHz';
    document.getElementById('d-cpu-bar').style.width = cpuPct + '%';
    document.getElementById('uptime-bar').textContent = 'UP: ' + formatUptime(pwr.uptime ?? 0);

    // power page
    document.getElementById('p-bat-pct').textContent = (pwr.battery_pct??'--') + '%';
    document.getElementById('p-bat-v').textContent = (pwr.battery_v??'--') + ' V';
    document.getElementById('p-bat-label').textContent = (pwr.battery_pct??0) + '%';
    document.getElementById('p-bat-bar').style.width = (pwr.battery_pct??0) + '%';
    document.getElementById('p-bat-status').textContent = pwr.low_battery ? '⚠ LOW BATTERY' : 'Battery OK';
    document.getElementById('p-cpu-freq').textContent = (pwr.cpu_mhz??'--') + ' MHz';
    document.getElementById('p-cpu-bar').style.width = cpuPct + '%';
    document.getElementById('p-heap').textContent = Math.round((pwr.free_heap??0)/1024) + ' KB';
    document.getElementById('p-heap-bar').style.width = Math.round(((pwr.free_heap??0)/(pwr.total_heap||80000))*100) + '%';
    document.getElementById('p-current').textContent = (pwr.current_ma??'--') + ' mA';
    document.getElementById('p-uptime').textContent = formatUptime(pwr.uptime??0);

    // update mode buttons
    document.querySelectorAll('.mode-btn').forEach(b => {
      b.classList.toggle('active', b.dataset.mode === pwr.mode);
    });
  }

  if (pkt) {
    document.getElementById('d-pkts').textContent = pkt.total ?? 0;
    document.getElementById('d-pkt-mode').textContent = 'Sniffer: ' + (pkt.sniffing ? 'ACTIVE ch'+pkt.channel : 'IDLE');
    document.getElementById('pkt-total').textContent = (pkt.total??0).toLocaleString();
    document.getElementById('pkt-mgmt').textContent  = pkt.mgmt   ?? 0;
    document.getElementById('pkt-data').textContent  = pkt.data   ?? 0;
    document.getElementById('pkt-ctrl').textContent  = pkt.ctrl   ?? 0;
    document.getElementById('pkt-deauth').textContent= pkt.deauth ?? 0;
    document.getElementById('pkt-beacon').textContent= pkt.beacon ?? 0;
    document.getElementById('pkt-probe').textContent = pkt.probe  ?? 0;
    document.getElementById('pkt-channel').textContent = pkt.channel ?? 1;
  }

  if (info) {
    document.getElementById('d-clients').textContent = info.clients ?? 0;
    document.getElementById('d-nets').textContent    = info.networks ?? 0;
    const nPct = Math.min(100, Math.round(((info.networks??0)/20)*100));
    document.getElementById('d-nets-bar').style.width = nPct + '%';
    const ramFree  = Math.round((info.free_heap??0)/1024);
    const ramTotal = Math.round((info.total_heap||80000)/1024);
    document.getElementById('d-ram').textContent  = ramFree;
    document.getElementById('d-ram-total').textContent = ramTotal;
    document.getElementById('d-ram-bar').style.width = Math.round((ramFree/ramTotal)*100) + '%';
  }
}

// ── WiFi Scan ───────────────────────────────────────────────────
async function triggerScan() {
  document.getElementById('scan-anim').style.display = 'block';
  document.getElementById('scan-summary').style.display = 'none';
  document.getElementById('scan-btn').disabled = true;
  toast('Scanning networks...');

  const data = await api('/api/wifi/scan');
  document.getElementById('scan-anim').style.display = 'none';
  document.getElementById('scan-btn').disabled = false;

  if (data && Array.isArray(data)) {
    scanData = data;
    renderScanTable(data);
    renderDashboardTable(data);
    renderAttackTable(data);
    document.getElementById('scan-summary').style.display = 'grid';
    const open = data.filter(n => n.enc==='OPEN').length;
    const wps  = data.filter(n => n.wps).length;
    document.getElementById('s-total').textContent = data.length;
    document.getElementById('s-open').textContent  = open;
    document.getElementById('s-wps').textContent   = wps;
    document.getElementById('d-nets').textContent  = data.length;
    toast(`Found ${data.length} networks`);
  } else {
    toast('Scan failed or no data', 'var(--red)');
  }
}

function renderScanTable(data) {
  const tbody = document.getElementById('scan-body');
  if (!data.length) { tbody.innerHTML='<tr><td colspan="9" style="text-align:center;color:var(--dim);padding:20px">No networks found</td></tr>'; return; }
  tbody.innerHTML = data.map((n,i) => `
    <tr>
      <td style="color:var(--dim)">${i+1}</td>
      <td style="max-width:150px;overflow:hidden;text-overflow:ellipsis">${n.ssid}</td>
      <td style="color:var(--dim);font-size:11px">${n.bssid}</td>
      <td>${signalBars(n.bars)} <span style="color:var(--dim);font-size:10px">${n.rssi}dBm</span></td>
      <td style="color:var(--cyan)">${n.channel}</td>
      <td>${encBadge(n.enc)}</td>
      <td>${n.wps ? '<span class="badge badge-amber">WPS</span>' : '<span style="color:var(--dim)">—</span>'}</td>
      <td style="color:var(--dim);font-size:11px">${n.vendor}</td>
      <td>${riskBadge(n.risk)}</td>
    </tr>`).join('');
}

function renderDashboardTable(data) {
  const tbody = document.getElementById('d-net-body');
  tbody.innerHTML = data.slice(0,10).map((n,i) => `
    <tr>
      <td style="color:var(--dim)">${i+1}</td>
      <td>${n.ssid}</td>
      <td style="color:var(--dim);font-size:11px">${n.bssid}</td>
      <td>${signalBars(n.bars)}</td>
      <td style="color:var(--cyan)">${n.channel}</td>
      <td>${encBadge(n.enc)}</td>
      <td>${riskBadge(n.risk)}</td>
    </tr>`).join('');
}

function renderAttackTable(data) {
  const tbody = document.getElementById('attack-net-body');
  tbody.innerHTML = data.map(n => `
    <tr>
      <td>${n.ssid}</td>
      <td style="font-size:11px;color:var(--dim)">${n.bssid}</td>
      <td style="color:var(--cyan)">${n.channel}</td>
      <td>${riskBadge(n.risk)}</td>
      <td><button class="btn btn-red" style="padding:3px 8px;font-size:11px"
        onclick="selectTarget('${n.bssid}',${n.channel})">Select</button></td>
    </tr>`).join('');
}

function selectTarget(bssid, ch) {
  document.getElementById('att-bssid').value = bssid;
  document.getElementById('att-ch').value    = ch;
  showPage('attack');
  toast('Target selected: ' + bssid);
}

function filterTable() {
  const q = document.getElementById('scan-filter').value.toLowerCase();
  renderScanTable(scanData.filter(n => n.ssid.toLowerCase().includes(q)));
}

// ── Signal & Badge Helpers ──────────────────────────────────────
function signalBars(b='----') {
  const bars = b.split('');
  return `<div class="sig">${bars.map((c,i)=>`<span class="${c==='#'?'on':''}"></span>`).join('')}</div>`;
}

function encBadge(enc) {
  const map = { OPEN:['badge-red','OPEN'], WEP:['badge-red','WEP'],
    WPA:['badge-amber','WPA'], 'WPA/WPA2':['badge-amber','WPA/2'],
    WPA2:['badge-cyan','WPA2'], WPA3:['badge-green','WPA3'] };
  const [cls, label] = map[enc] || ['badge-gray', enc||'?'];
  return `<span class="badge ${cls}">${label}</span>`;
}

function riskBadge(risk) {
  const map = { CRITICAL:'badge-red', HIGH:'badge-red', MEDIUM:'badge-amber', LOW:'badge-cyan', SAFE:'badge-green' };
  return `<span class="badge ${map[risk]||'badge-gray'}">${risk||'?'}</span>`;
}

// ── Power Mode ──────────────────────────────────────────────────
async function setPowerMode(mode) {
  const r = await api('/api/power/mode', 'POST', { mode });
  if (r) {
    toast('Power mode: ' + mode);
    document.querySelectorAll('.mode-btn').forEach(b => b.classList.toggle('active', b.dataset.mode===mode));
  }
}

// ── Packet Sniffer ──────────────────────────────────────────────
async function toggleSniffer() {
  sniffing = !sniffing;
  const btn = document.getElementById('sniff-btn');
  if (sniffing) {
    await api('/api/sniffer/start', 'POST', { channel:1 });
    btn.textContent = '■ Stop Sniffing'; btn.className = 'btn btn-red';
    toast('Sniffer started');
  } else {
    await api('/api/sniffer/stop', 'POST');
    btn.textContent = '▶ Start Sniffing'; btn.className = 'btn btn-cyan';
    toast('Sniffer stopped');
  }
}

// ── Attack Tools ────────────────────────────────────────────────
async function sendDeauth() {
  const bssid = document.getElementById('att-bssid').value.trim();
  const ch    = parseInt(document.getElementById('att-ch').value)||6;
  const cnt   = parseInt(document.getElementById('att-count').value)||100;
  if (!bssid.match(/^([0-9A-Fa-f]{2}:){5}[0-9A-Fa-f]{2}$/)) {
    toast('Invalid BSSID format', 'var(--red)'); return;
  }
  if (!confirm(`Send ${cnt} deauth frames to ${bssid}?\nEthical use only.`)) return;
  document.getElementById('att-status').textContent = 'Status: SENDING...';
  const r = await api('/api/attack/deauth', 'POST', { bssid, channel:ch, count:cnt });
  document.getElementById('att-status').textContent = r ? 'Status: SENT ✓' : 'Status: FAILED ✗';
  toast(r ? 'Deauth sent' : 'Attack failed', r ? undefined : 'var(--red)');
}

async function beaconFlood() {
  const ssid = document.getElementById('bfl-ssid').value.trim() || 'TestNet';
  const ch   = parseInt(document.getElementById('bfl-ch').value)||6;
  const cnt  = parseInt(document.getElementById('bfl-count').value)||50;
  if (!confirm(`Send ${cnt} fake beacons for "${ssid}"?\nEthical use only.`)) return;
  document.getElementById('bfl-status').textContent = 'Status: SENDING...';
  const r = await api('/api/attack/beacon', 'POST', { ssid, channel:ch, count:cnt });
  document.getElementById('bfl-status').textContent = r ? 'Status: SENT ✓' : 'Status: FAILED ✗';
}

async function stopAttack() {
  await api('/api/attack/stop', 'POST');
  document.getElementById('att-status').textContent = 'Status: STOPPED';
  document.getElementById('bfl-status').textContent = 'Status: STOPPED';
  toast('Attack stopped');
}

// ── Logs ────────────────────────────────────────────────────────
async function fetchLogs() {
  const data = await api('/api/logs');
  if (!data || !Array.isArray(data)) return;
  const box = document.getElementById('log-stream');
  box.innerHTML = data.map(e =>
    `<div class="log-entry log-${e.lvl}">[${e.t}s][${e.lvl}][${e.tag}] ${e.msg}</div>`
  ).join('');
  box.scrollTop = box.scrollHeight;
}

async function clearLogs() {
  await api('/api/logs/clear', 'POST');
  document.getElementById('log-stream').innerHTML = '<div class="log-entry log-INF">[SYS] Logs cleared</div>';
}

// ── System Info ──────────────────────────────────────────────────
async function fetchSystem() {
  const data = await api('/api/info');
  if (!data) return;
  document.getElementById('si-platform').textContent = data.platform ?? '--';
  document.getElementById('si-chip').textContent     = data.chip     ?? '--';
  document.getElementById('si-cores').textContent    = data.cores    ?? '--';
  document.getElementById('si-freq').textContent     = (data.cpu_mhz ?? '--') + ' MHz';
  document.getElementById('si-mac').textContent      = data.mac      ?? '--';
  document.getElementById('si-flash').textContent    = data.flash_kb ? data.flash_kb + ' KB' : '--';
  document.getElementById('si-sdk').textContent      = data.sdk      ?? '--';
  document.getElementById('si-temp').textContent     = data.temp     ? data.temp + '°C' : 'N/A';
}

// ── Download ─────────────────────────────────────────────────────
function downloadScan() {
  if (!scanData.length) { toast('No scan data', 'var(--red)'); return; }
  const blob = new Blob([JSON.stringify(scanData,null,2)],{type:'application/json'});
  const a = document.createElement('a'); a.href = URL.createObjectURL(blob);
  a.download = 'scan_' + Date.now() + '.json'; a.click();
}

function setChannel(ch) { api('/api/sniffer/channel', 'POST', { channel: ch }); }

function formatUptime(s) {
  const h = Math.floor(s/3600), m = Math.floor((s%3600)/60), sec = s%60;
  return h > 0 ? `${h}h ${m}m` : m > 0 ? `${m}m ${sec}s` : `${sec}s`;
}

// ── Init ─────────────────────────────────────────────────────────
refreshDashboard();
refreshTimer = setInterval(refreshDashboard, 3000);
</script>
</body>
</html>
)rawhtml";

#pragma once

#include <pgmspace.h>

static const char WEB_UI_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1">
<title>Illuminati</title>
<style>
:root{
  --bg:#0d1017;--card:#161b26;--card2:#1d2433;--border:#2a3347;
  --text:#e8edf7;--muted:#8d99b2;--accent:#6c8cff;--accent2:#9b7bff;
  --danger:#ef5350;--ok:#34d399;--warn:#fbbf24;
  --radius:14px;
}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
body{margin:0;font-family:-apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,sans-serif;background:var(--bg);color:var(--text);line-height:1.45;padding-bottom:40px}
header{position:sticky;top:0;z-index:20;background:rgba(13,16,23,.9);backdrop-filter:blur(12px);border-bottom:1px solid var(--border);padding:12px 16px}
.head-inner{max-width:780px;margin:0 auto;display:flex;align-items:center;justify-content:space-between;gap:10px}
.brand{display:flex;align-items:center;gap:10px;font-weight:700;font-size:1.15rem;letter-spacing:.3px}
.dot{width:12px;height:12px;border-radius:50%;background:var(--accent);box-shadow:0 0 12px var(--accent)}
.head-right{display:flex;align-items:center;gap:8px}
.pill{font-size:.78rem;color:var(--muted);background:var(--card2);border:1px solid var(--border);padding:5px 10px;border-radius:999px;cursor:pointer;white-space:nowrap}
.pill.ap{color:var(--warn);border-color:rgba(251,191,36,.4)}
.pwr-btn{border:1px solid var(--border);background:var(--card2);color:var(--text);padding:6px 12px;border-radius:999px;font-size:.82rem;font-weight:600;cursor:pointer}
.pwr-btn.on{background:rgba(52,211,153,.15);border-color:rgba(52,211,153,.45);color:var(--ok)}
.pwr-btn.off{background:rgba(239,83,80,.15);border-color:rgba(239,83,80,.45);color:var(--danger)}
main{max-width:780px;margin:0 auto;padding:16px}
.tabs{display:flex;gap:8px;margin-bottom:16px}
.tab{flex:1;padding:10px;border-radius:10px;border:1px solid var(--border);background:var(--card);color:var(--muted);font-weight:600;font-size:.92rem;cursor:pointer}
.tab.active{background:linear-gradient(135deg,var(--accent),var(--accent2));color:#fff;border-color:transparent}
.banner{background:rgba(251,191,36,.12);border:1px solid rgba(251,191,36,.35);color:#fde68a;padding:12px 14px;border-radius:var(--radius);margin-bottom:14px;font-size:.88rem;display:none}
.banner a{color:#fff;font-weight:600;cursor:pointer;text-decoration:underline}
.card{background:var(--card);border:1px solid var(--border);border-radius:var(--radius);padding:16px;margin-bottom:14px}
.card-head{display:flex;align-items:center;justify-content:space-between;margin-bottom:12px}
h2{margin:0;font-size:.88rem;text-transform:uppercase;letter-spacing:.8px;color:var(--muted)}
.hint{font-size:.8rem;color:var(--muted)}
.routines{display:grid;grid-template-columns:repeat(auto-fill,minmax(92px,1fr));gap:8px}
.rbtn{padding:11px 8px;border-radius:10px;border:1px solid var(--border);background:var(--card2);color:var(--text);font-weight:600;font-size:.88rem;text-transform:capitalize;cursor:pointer;transition:.12s}
.rbtn:hover{border-color:var(--accent)}
.rbtn.active{background:linear-gradient(135deg,var(--accent),var(--accent2));border-color:transparent;color:#fff;box-shadow:0 4px 14px rgba(108,140,255,.3)}
.swatches{display:flex;flex-wrap:wrap;gap:8px;align-items:center}
.swatch{width:44px;height:44px;border-radius:10px;border:2px solid rgba(255,255,255,.18);cursor:pointer;position:relative;display:flex;align-items:center;justify-content:center;transition:transform .1s}
.swatch:active{transform:scale(.94)}
.swatch.removable::after{content:"×";position:absolute;top:-6px;right:-6px;width:18px;height:18px;border-radius:50%;background:#111;color:#fff;font-size:12px;line-height:18px;text-align:center;border:1px solid var(--border)}
.swatch-label{font-size:.66rem;font-weight:700;text-transform:capitalize;text-shadow:0 1px 2px rgba(0,0,0,.75);color:#fff;pointer-events:none}
.swatch-label.dark{color:#111;text-shadow:none}
.themes{display:grid;grid-template-columns:repeat(auto-fill,minmax(108px,1fr));gap:8px}
.theme-btn{height:48px;border-radius:10px;border:2px solid rgba(255,255,255,.16);cursor:pointer;display:flex;align-items:center;justify-content:center;font-weight:700;font-size:.82rem;color:#fff;text-shadow:0 1px 4px rgba(0,0,0,.9);text-transform:capitalize}
.custom-row{display:flex;align-items:center;gap:8px;margin-top:10px}
input[type=color]{width:44px;height:38px;border:1px solid var(--border);border-radius:8px;background:var(--card2);padding:2px;cursor:pointer}
.btn{padding:8px 14px;border-radius:9px;border:1px solid var(--border);background:var(--card2);color:var(--text);font-weight:600;font-size:.85rem;cursor:pointer}
.btn.primary{background:var(--accent);border-color:transparent;color:#fff}
.btn.danger{background:rgba(239,83,80,.15);border-color:rgba(239,83,80,.45);color:var(--danger)}
.btn.sm{padding:5px 10px;font-size:.78rem}
.ctrl{margin-bottom:14px}
.ctrl:last-child{margin-bottom:0}
.ctrl-top{display:flex;justify-content:space-between;align-items:center;margin-bottom:6px;font-size:.9rem}
.ctrl-top label{font-weight:600}
.ctrl-val{font-variant-numeric:tabular-nums;color:var(--accent);font-weight:700;font-size:.88rem}
.range-row{display:flex;align-items:center;gap:10px}
input[type=range]{flex:1;accent-color:var(--accent);height:6px;cursor:pointer}
input[type=number],input[type=text],input[type=password],select{background:var(--card2);border:1px solid var(--border);color:var(--text);border-radius:8px;padding:8px 10px;font-size:.9rem;width:100%}
.range-row input[type=number]{width:76px;text-align:center;padding:6px}
.toggle-row{display:flex;align-items:center;justify-content:space-between;padding:4px 0}
.toggle-row input[type=checkbox]{width:20px;height:20px;accent-color:var(--accent);cursor:pointer}
.form-grid{display:grid;grid-template-columns:1fr 1fr;gap:12px}
@media(max-width:520px){.form-grid{grid-template-columns:1fr}}
.field label{display:block;font-size:.8rem;color:var(--muted);margin-bottom:5px;font-weight:600}
.actions{display:flex;flex-wrap:wrap;gap:8px;margin-top:14px}
.wifi-list{display:flex;flex-direction:column;gap:6px;margin:10px 0;max-height:210px;overflow-y:auto}
.wifi-item{display:flex;justify-content:space-between;align-items:center;padding:9px 12px;border-radius:9px;background:var(--card2);border:1px solid var(--border);cursor:pointer;font-size:.88rem}
.wifi-item:hover{border-color:var(--accent)}
.toast{position:fixed;bottom:18px;left:50%;transform:translateX(-50%);background:#1f2937;color:#fff;padding:10px 18px;border-radius:999px;border:1px solid var(--border);font-size:.85rem;box-shadow:0 8px 24px rgba(0,0,0,.45);opacity:0;pointer-events:none;transition:opacity .2s;z-index:50}
.toast.show{opacity:1}
.hidden{display:none!important}
.preview-bar{height:8px;border-radius:999px;margin-bottom:14px;background:var(--card2);border:1px solid var(--border)}
.alert-banner{background:linear-gradient(135deg,rgba(229,96,0,.28),rgba(11,35,128,.45));border:1px solid #e56000;color:#fff;padding:12px 14px;border-radius:var(--radius);margin-bottom:14px;display:none;align-items:center;justify-content:space-between;gap:10px;font-weight:700}
.alert-banner.show{display:flex}
.sports-grid{display:grid;grid-template-columns:1fr 1fr;gap:12px;margin-bottom:14px}
@media(max-width:560px){.sports-grid{grid-template-columns:1fr}}
.game-card{background:linear-gradient(160deg,rgba(11,35,128,.35),var(--card));border:1px solid rgba(229,96,0,.35);border-radius:var(--radius);padding:15px}
.game-top{display:flex;justify-content:space-between;align-items:center;margin-bottom:8px;gap:8px}
.game-title{font-weight:700;font-size:.95rem}
.badge{font-size:.7rem;font-weight:800;letter-spacing:.6px;text-transform:uppercase;padding:3px 8px;border-radius:999px;background:var(--card2);color:var(--muted);border:1px solid var(--border)}
.badge.live{background:rgba(229,96,0,.25);color:#ff944d;border-color:#e56000}
.badge.final{background:rgba(52,211,153,.15);color:var(--ok);border-color:rgba(52,211,153,.4)}
.matchup{font-size:1.15rem;font-weight:800;margin-bottom:4px}
.score-line{font-size:1.45rem;font-weight:800;color:#ff944d;font-variant-numeric:tabular-nums;margin:4px 0}
.aub-btn{background:linear-gradient(135deg,#e56000,#b84600);border:none;color:#fff}
.aub-navy{background:linear-gradient(135deg,#173fa8,#0b2380);border:1px solid rgba(229,96,0,.5);color:#fff}
.test-grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(132px,1fr));gap:8px}
.prog-wrap{width:100%;height:10px;background:var(--card2);border:1px solid var(--border);border-radius:999px;overflow:hidden;margin-top:10px;display:none}
.prog-bar{height:100%;width:0%;background:linear-gradient(90deg,var(--accent),var(--ok));transition:width .15s}
</style>
</head>
<body>
<header>
  <div class="head-inner">
    <div class="brand"><span class="dot" id="statusDot"></span>Illuminati</div>
    <div class="head-right">
      <span class="pill" id="netPill" onclick="showTab('settings')">Connecting...</span>
      <button class="pwr-btn" id="pwrBtn" onclick="togglePower()">Off</button>
    </div>
  </div>
</header>

<main>
  <div class="tabs">
    <button class="tab active" id="tabLights" onclick="showTab('lights')">Lights</button>
    <button class="tab" id="tabSports" onclick="showTab('sports')">Auburn Sports</button>
    <button class="tab" id="tabSettings" onclick="showTab('settings')">Settings</button>
  </div>

  <div class="alert-banner" id="alertBanner">
    <span id="alertText">War Eagle!</span>
    <button class="btn sm" onclick="stopAlert()">Stop</button>
  </div>

  <div class="banner" id="apBanner">
    Running in setup hotspot mode (<strong>Illuminati-Setup</strong>). You can control the lights right now, or open <a onclick="showTab('settings')">Settings → Wi-Fi</a> to connect to your home Wi-Fi.
  </div>

  <!-- LIGHTS VIEW -->
  <section id="viewLights">
    <div class="preview-bar" id="previewBar"></div>

    <div class="card">
      <div class="card-head">
        <h2>Routine</h2>
        <span class="hint" id="clockReadout"></span>
      </div>
      <div class="routines" id="routinesGrid"></div>
    </div>

    <div class="card">
      <div class="ctrl">
        <div class="ctrl-top"><label for="brightnessRange">Brightness</label><span class="ctrl-val"><span id="brightnessVal">50</span>%</span></div>
        <div class="range-row">
          <input type="range" id="brightnessRange" min="1" max="100" value="50" oninput="setParam('brightness', +this.value)">
          <input type="number" id="brightnessNum" min="1" max="100" value="50" oninput="setParam('brightness', +this.value)">
        </div>
      </div>
    </div>

    <div class="card" id="colorsCard">
      <div class="card-head">
        <h2>Active Colors</h2>
        <button class="btn sm" onclick="clearColors()">Clear</button>
      </div>
      <div class="swatches" id="activeColors"></div>
      <div class="hint" id="colorHint" style="margin-top:8px"></div>

      <div class="card-head" style="margin-top:16px"><h2>Palette</h2></div>
      <div class="swatches" id="paletteColors"></div>
      <div class="custom-row">
        <input type="color" id="customPicker" value="#ff6600">
        <button class="btn" onclick="addCustomColor()">+ Add Custom Color</button>
      </div>

      <div class="card-head" style="margin-top:16px"><h2>Themes</h2></div>
      <div class="themes" id="themesGrid"></div>
    </div>

    <div class="card" id="paramsCard">
      <div class="card-head">
        <h2>Parameters</h2>
        <label class="hint" style="display:flex;align-items:center;gap:5px;cursor:pointer">
          <input type="checkbox" id="showAllParams" onchange="renderParamsVisibility()"> Show all
        </label>
      </div>

      <div class="ctrl" data-param="delay">
        <div class="ctrl-top"><label>Delay (speed)</label><span class="ctrl-val"><span id="delayVal">100</span> ms</span></div>
        <div class="range-row">
          <input type="range" id="delayRange" min="5" max="1000" step="5" value="100" oninput="setParam('delay', +this.value)">
          <input type="number" id="delayNum" min="5" max="2000" value="100" oninput="setParam('delay', +this.value)">
        </div>
      </div>

      <div class="ctrl" data-param="length">
        <div class="ctrl-top"><label>Length</label><span class="ctrl-val" id="lengthVal">1</span></div>
        <div class="range-row">
          <input type="range" id="lengthRange" min="1" max="50" value="1" oninput="setParam('length', +this.value)">
          <input type="number" id="lengthNum" min="1" max="100" value="1" oninput="setParam('length', +this.value)">
        </div>
      </div>

      <div class="ctrl" data-param="spread">
        <div class="ctrl-top"><label>Spread (hue variance)</label><span class="ctrl-val"><span id="spreadVal">15</span>°</span></div>
        <div class="range-row">
          <input type="range" id="spreadRange" min="0" max="180" value="15" oninput="setParam('spread', +this.value)">
          <input type="number" id="spreadNum" min="0" max="180" value="15" oninput="setParam('spread', +this.value)">
        </div>
      </div>

      <div class="ctrl" data-param="spacing">
        <div class="ctrl-top"><label>Spacing (between colors)</label><span class="ctrl-val" id="spacingVal">0</span></div>
        <div class="range-row">
          <input type="range" id="spacingRange" min="0" max="20" value="0" oninput="setParam('spacing', +this.value)">
          <input type="number" id="spacingNum" min="0" max="50" value="0" oninput="setParam('spacing', +this.value)">
        </div>
      </div>

      <div class="ctrl" data-param="surround_spacing">
        <div class="ctrl-top"><label>Surround Spacing</label><span class="ctrl-val" id="surroundVal">0</span></div>
        <div class="range-row">
          <input type="range" id="surroundRange" min="0" max="20" value="0" oninput="setParam('surround_spacing', +this.value)">
          <input type="number" id="surroundNum" min="0" max="50" value="0" oninput="setParam('surround_spacing', +this.value)">
        </div>
      </div>

      <div class="ctrl toggle-row" data-param="reverse">
        <label for="reverseChk" style="font-weight:600">Reverse Direction</label>
        <input type="checkbox" id="reverseChk" onchange="setParam('reverse', this.checked)">
      </div>
    </div>
  </section>

  <!-- SPORTS VIEW -->
  <section id="viewSports" class="hidden">
    <div class="sports-grid">
      <div class="game-card" id="mbbCard">
        <div class="game-top">
          <span class="game-title">Men's Basketball</span>
          <span class="badge" id="mbbBadge">—</span>
        </div>
        <div class="matchup" id="mbbMatchup">Loading...</div>
        <div class="score-line hidden" id="mbbScore"></div>
        <div class="hint" id="mbbDetail">Waiting for Wi-Fi...</div>
      </div>

      <div class="game-card" id="cfbCard">
        <div class="game-top">
          <span class="game-title">Football</span>
          <span class="badge" id="cfbBadge">—</span>
        </div>
        <div class="matchup" id="cfbMatchup">Loading...</div>
        <div class="score-line hidden" id="cfbScore"></div>
        <div class="hint" id="cfbDetail">Waiting for Wi-Fi...</div>
      </div>
    </div>

    <div class="card">
      <div class="card-head">
        <h2>Live Score Tracking</h2>
        <button class="btn sm" onclick="refreshSports()">Refresh Now</button>
      </div>
      <div class="toggle-row">
        <label for="spMbb" style="font-weight:600">Track Auburn Basketball</label>
        <input type="checkbox" id="spMbb" checked>
      </div>
      <div class="toggle-row">
        <label for="spCfb" style="font-weight:600">Track Auburn Football</label>
        <input type="checkbox" id="spCfb" checked>
      </div>
      <div class="toggle-row">
        <div>
          <label for="spAmb" style="font-weight:600">Game-Day Ambiance</label>
          <div class="hint">Slow Auburn orange &amp; blue fade while a game is live</div>
        </div>
        <input type="checkbox" id="spAmb">
      </div>
      <div class="field" style="margin-top:12px">
        <label for="spPoll">Live Game Poll Interval (seconds)</label>
        <input type="number" id="spPoll" min="5" max="60" value="10">
      </div>
      <div class="actions">
        <button class="btn aub-btn" onclick="saveSports()">Save Sports Settings</button>
      </div>
    </div>

    <div class="card">
      <div class="card-head">
        <h2>Test Celebrations</h2>
        <span class="hint">Restores previous lights after playing</span>
      </div>
      <div class="hint" style="margin-bottom:8px">Basketball</div>
      <div class="test-grid" style="margin-bottom:14px">
        <button class="btn aub-navy" onclick="testSports('mbb_1')">Free Throw (+1)</button>
        <button class="btn aub-btn" onclick="testSports('mbb_2')">2-Pointer (+2)</button>
        <button class="btn aub-btn" onclick="testSports('mbb_3')">3-Pointer (+3)</button>
      </div>
      <div class="hint" style="margin-bottom:8px">Football &amp; Victory</div>
      <div class="test-grid">
        <button class="btn aub-navy" onclick="testSports('cfb_1')">Extra Point (+1)</button>
        <button class="btn aub-navy" onclick="testSports('cfb_2')">2-Pt / Safety (+2)</button>
        <button class="btn aub-btn" onclick="testSports('cfb_3')">Field Goal (+3)</button>
        <button class="btn aub-btn" onclick="testSports('cfb_td')">Touchdown (+6)</button>
        <button class="btn primary" onclick="testSports('win')">War Eagle Win!</button>
        <button class="btn danger" onclick="stopAlert()">Stop Celebration</button>
      </div>
    </div>
  </section>

  <!-- SETTINGS VIEW -->
  <section id="viewSettings" class="hidden">
    <div class="card">
      <div class="card-head">
        <h2>LED Strip Hardware</h2>
        <span class="hint">Saved to ESP32 flash</span>
      </div>
      <div class="form-grid">
        <div class="field">
          <label for="hwPixels">Number of Pixels</label>
          <input type="number" id="hwPixels" min="1" max="600" value="50">
        </div>
        <div class="field">
          <label for="hwPin">Data GPIO Pin</label>
          <select id="hwPin">
            <option value="18">GPIO 18 (Recommended)</option>
            <option value="4">GPIO 4</option>
            <option value="5">GPIO 5</option>
            <option value="13">GPIO 13</option>
            <option value="14">GPIO 14</option>
            <option value="16">GPIO 16</option>
            <option value="17">GPIO 17</option>
            <option value="19">GPIO 19</option>
            <option value="21">GPIO 21</option>
            <option value="22">GPIO 22</option>
            <option value="23">GPIO 23</option>
            <option value="25">GPIO 25</option>
            <option value="26">GPIO 26</option>
            <option value="27">GPIO 27</option>
            <option value="32">GPIO 32</option>
            <option value="33">GPIO 33</option>
          </select>
        </div>
        <div class="field">
          <label for="hwOrder">LED Type / Color Order</label>
          <select id="hwOrder">
            <option value="GRB">GRB — WS2812B / NeoPixel RGB</option>
            <option value="RGB">RGB — WS2811 / 12V Pixel Strings</option>
            <option value="GRBW">GRBW — SK6812 RGBW</option>
            <option value="RGBW">RGBW — RGBW Variant</option>
            <option value="BRG">BRG — Alternate RGB</option>
            <option value="RBG">RBG — Alternate RGB</option>
          </select>
        </div>
        <div class="field">
          <label for="hwTop">Top Light Index (for Clock)</label>
          <input type="number" id="hwTop" min="0" max="599" value="4">
        </div>
      </div>
      <div class="toggle-row" style="margin-top:12px">
        <label for="hwCw" style="font-size:.9rem;font-weight:600">Clock Direction: Clockwise</label>
        <input type="checkbox" id="hwCw" checked>
      </div>
      <div class="actions">
        <button class="btn primary" onclick="saveSettings()">Save Hardware Settings</button>
        <button class="btn" onclick="testColorOrder()">Test Color Order (R-G-B-W)</button>
      </div>
      <p class="hint" style="margin:10px 0 0">Tip: Click <strong>Test Color Order</strong> to light the first 4 LEDs as Red, Green, Blue, White for 6 seconds so you can verify RGB vs. RGBW and channel order.</p>
    </div>

    <div class="card">
      <div class="card-head">
        <h2>Wi-Fi Connection</h2>
        <span class="hint" id="wifiStatusText">—</span>
      </div>
      <div class="actions" style="margin-top:0;margin-bottom:10px">
        <button class="btn" id="scanBtn" onclick="scanWifi()">Scan Nearby Networks</button>
      </div>
      <div class="wifi-list hidden" id="wifiList"></div>
      <div class="form-grid">
        <div class="field">
          <label for="wifiSsid">Wi-Fi Network (SSID)</label>
          <input type="text" id="wifiSsid" placeholder="Home Wi-Fi name">
        </div>
        <div class="field">
          <label for="wifiPass">Wi-Fi Password</label>
          <input type="password" id="wifiPass" placeholder="Leave blank if open">
        </div>
      </div>
      <div class="actions">
        <button class="btn primary" onclick="saveWifi()">Connect &amp; Save Wi-Fi</button>
        <button class="btn danger" onclick="resetWifi()">Reset Wi-Fi (Setup AP)</button>
      </div>
    </div>

    <div class="card">
      <div class="card-head">
        <h2>Hostname &amp; Clock Timezone</h2>
      </div>
      <div class="form-grid">
        <div class="field">
          <label for="netHost">mDNS Hostname (.local)</label>
          <input type="text" id="netHost" value="illuminati">
        </div>
        <div class="field">
          <label for="tzPreset">Timezone Preset</label>
          <select id="tzPreset" onchange="if(this.value)document.getElementById('netTz').value=this.value">
            <option value="">Custom POSIX TZ...</option>
            <option value="EST5EDT,M3.2.0,M11.1.0">US Eastern</option>
            <option value="CST6CDT,M3.2.0,M11.1.0">US Central</option>
            <option value="MST7MDT,M3.2.0,M11.1.0">US Mountain</option>
            <option value="MST7">US Arizona (No DST)</option>
            <option value="PST8PDT,M3.2.0,M11.1.0">US Pacific</option>
            <option value="AKST9AKDT,M3.2.0,M11.1.0">US Alaska</option>
            <option value="HST10">US Hawaii</option>
            <option value="UTC0">UTC</option>
            <option value="GMT0BST,M3.5.0/1,M10.5.0">UK / London</option>
            <option value="CET-1CEST,M3.5.0,M10.5.0/3">Central Europe</option>
          </select>
        </div>
      </div>
      <div class="field" style="margin-top:10px">
        <label for="netTz">POSIX Timezone String</label>
        <input type="text" id="netTz" value="CST6CDT,M3.2.0,M11.1.0">
      </div>
      <div class="actions">
        <button class="btn primary" onclick="saveSettings()">Save Hostname &amp; Timezone</button>
      </div>
    </div>

    <div class="card">
      <div class="card-head">
        <h2>Firmware Update (OTA)</h2>
        <span class="hint" id="fwInfo">—</span>
      </div>
      <p class="hint" style="margin:0 0 10px">Upload a compiled <code>firmware.bin</code> over Wi-Fi, or run <code>pio run -t upload -e esp32dev-ota</code> from your terminal.</p>
      <input type="file" id="otaFile" accept=".bin" style="margin-bottom:8px;color:var(--muted)">
      <div class="prog-wrap" id="otaProgWrap"><div class="prog-bar" id="otaProgBar"></div></div>
      <div class="hint" id="otaStatus" style="margin-top:6px"></div>
      <div class="actions">
        <button class="btn primary" id="otaBtn" onclick="uploadFirmware()">Upload Firmware</button>
      </div>
    </div>

    <div class="card">
      <div class="card-head">
        <h2>Developer API</h2>
        <span class="hint">Hosted locally on this ESP32</span>
      </div>
      <p class="hint" style="margin:0 0 12px">Explore all REST &amp; webhook endpoints with live Try-It forms, copyable <code>curl</code> examples, and an OpenAPI 3.0 schema.</p>
      <div class="actions" style="margin-top:0">
        <a class="btn primary" href="/docs" style="text-decoration:none">Open Interactive API Docs</a>
        <a class="btn" href="/api/openapi.json" target="_blank" style="text-decoration:none">View OpenAPI JSON</a>
      </div>
    </div>
  </section>
</main>

<div class="toast" id="toast"></div>

<script>
let state = null;
let currentTab = 'lights';
let lastActiveRoutine = 'rainbow';
let updateTimer = null;

const ROUTINE_PARAMS = {
  off:      [],
  solid:    ['length','spacing','surround_spacing'],
  chase:    ['delay','length','spacing','surround_spacing','reverse'],
  cycle:    ['delay','reverse'],
  fade:     ['delay','length','reverse'],
  flicker:  ['delay','spread'],
  rainbow:  ['delay','reverse'],
  trails:   ['delay','length','reverse'],
  twinkle:  ['delay','length','spacing','surround_spacing'],
  clock:    ['delay']
};

function toast(msg){
  const el = document.getElementById('toast');
  el.textContent = msg;
  el.classList.add('show');
  clearTimeout(toast._t);
  toast._t = setTimeout(()=>el.classList.remove('show'), 2600);
}

function showTab(tab){
  currentTab = tab;
  document.getElementById('viewLights').classList.toggle('hidden', tab !== 'lights');
  document.getElementById('viewSports').classList.toggle('hidden', tab !== 'sports');
  document.getElementById('viewSettings').classList.toggle('hidden', tab !== 'settings');
  document.getElementById('tabLights').classList.toggle('active', tab === 'lights');
  document.getElementById('tabSports').classList.toggle('active', tab === 'sports');
  document.getElementById('tabSettings').classList.toggle('active', tab === 'settings');
  if(tab === 'sports') loadStatus();
}

function rgbStr(c){ return `rgb(${c[0]},${c[1]},${c[2]})`; }
function isLight(c){ return (c[0]*0.299 + c[1]*0.587 + c[2]*0.114) > 160; }

async function loadStatus(){
  try{
    const res = await fetch('/api/status');
    state = await res.json();
    if(state.routine.name !== 'off') lastActiveRoutine = state.routine.name;
    renderAll();
  }catch(e){
    toast('Failed to reach ESP32');
  }
}

function renderAll(){
  if(!state) return;
  const r = state.routine;
  const a = r.args;
  const net = state.network;
  const hw = state.hardware;

  // Header & status
  const pill = document.getElementById('netPill');
  if(net.ap_mode){
    pill.textContent = `AP · ${net.ip}`;
    pill.classList.add('ap');
    document.getElementById('apBanner').style.display = 'block';
  }else{
    pill.textContent = `${net.hostname}.local · ${net.ip}`;
    pill.classList.remove('ap');
    document.getElementById('apBanner').style.display = 'none';
  }

  const pwr = document.getElementById('pwrBtn');
  if(r.name === 'off'){
    pwr.textContent = 'Turn On';
    pwr.className = 'pwr-btn off';
  }else{
    pwr.textContent = 'Power Off';
    pwr.className = 'pwr-btn on';
  }

  document.getElementById('clockReadout').textContent = net.local_time ? `Time: ${net.local_time}` : '';

  // Preview bar & status dot
  const bar = document.getElementById('previewBar');
  const dot = document.getElementById('statusDot');
  if(r.name === 'off'){
    bar.style.background = '#1d2433';
    dot.style.background = '#556078';
    dot.style.boxShadow = 'none';
  }else if(r.name === 'rainbow' || r.name === 'cycle'){
    bar.style.background = 'linear-gradient(90deg,#f00,#ff0,#0f0,#0ff,#00f,#f0f,#f00)';
    dot.style.background = '#6c8cff';
    dot.style.boxShadow = '0 0 12px #6c8cff';
  }else if(a.colors && a.colors.length){
    const stops = a.colors.map(rgbStr).join(',');
    bar.style.background = a.colors.length === 1 ? stops : `linear-gradient(90deg,${stops})`;
    dot.style.background = rgbStr(a.colors[0]);
    dot.style.boxShadow = `0 0 12px ${rgbStr(a.colors[0])}`;
  }else{
    bar.style.background = '#1d2433';
  }

  // Routines grid
  const rg = document.getElementById('routinesGrid');
  rg.innerHTML = '';
  state.routines.forEach(name => {
    const b = document.createElement('button');
    b.className = 'rbtn' + (name === r.name ? ' active' : '');
    b.textContent = name;
    b.onclick = () => selectRoutine(name);
    rg.appendChild(b);
  });

  // Active colors
  const ac = document.getElementById('activeColors');
  ac.innerHTML = '';
  (a.colors || []).forEach((c, idx) => {
    const d = document.createElement('div');
    d.className = 'swatch removable';
    d.style.background = rgbStr(c);
    d.title = 'Click to remove';
    d.onclick = () => { a.colors.splice(idx, 1); pushRoutine(); renderAll(); };
    ac.appendChild(d);
  });
  const hint = document.getElementById('colorHint');
  if(r.name === 'rainbow' || r.name === 'cycle'){
    hint.textContent = `${r.name} automatically cycles through the full spectrum.`;
  }else if(r.name === 'clock'){
    hint.textContent = 'Colors map to Hour, Minute, and Second hands (defaults: Red, Green, Blue).';
  }else if(!a.colors || a.colors.length === 0){
    hint.textContent = 'No colors selected — tap colors or a theme below.';
  }else{
    hint.textContent = 'Tap an active color above to remove it.';
  }

  // Palette
  const pc = document.getElementById('paletteColors');
  if(!pc.dataset.built){
    pc.dataset.built = '1';
    Object.entries(state.colors).forEach(([name, rgb]) => {
      if(name === 'black') return;
      const d = document.createElement('div');
      d.className = 'swatch';
      d.style.background = rgbStr(rgb);
      d.innerHTML = `<span class="swatch-label ${isLight(rgb)?'dark':''}">${name}</span>`;
      d.onclick = () => addColor(rgb);
      pc.appendChild(d);
    });
  }

  // Themes
  const tg = document.getElementById('themesGrid');
  if(!tg.dataset.built){
    tg.dataset.built = '1';
    Object.entries(state.themes).forEach(([name, cols]) => {
      const w = 14;
      const stops = cols.map((c,i)=>`${rgbStr(c)} ${i*w}px, ${rgbStr(c)} ${i*w+w}px`).join(',');
      const b = document.createElement('button');
      b.className = 'theme-btn';
      b.style.background = `repeating-linear-gradient(55deg,${stops})`;
      b.textContent = name.replace('_',' ');
      b.onclick = () => {
        state.routine.args.colors = cols.map(c=>[...c]);
        pushRoutine();
        renderAll();
      };
      tg.appendChild(b);
    });
  }

  // Parameter values
  syncControl('brightness', a.brightness);
  syncControl('delay', a.delay);
  syncControl('length', a.length);
  syncControl('spread', a.spread);
  syncControl('spacing', a.spacing);
  syncControl('surround', a.surround_spacing);
  document.getElementById('reverseChk').checked = !!a.reverse;
  renderParamsVisibility();

  // Hardware & network settings fields (only populate once unless reloaded)
  if(!document.getElementById('hwPixels').dataset.init){
    document.getElementById('hwPixels').dataset.init = '1';
    document.getElementById('hwPixels').value = hw.num_pixels;
    document.getElementById('hwPin').value = String(hw.data_pin);
    document.getElementById('hwOrder').value = hw.pixel_order;
    document.getElementById('hwTop').value = hw.top_light;
    document.getElementById('hwCw').checked = !!hw.clockwise;
    document.getElementById('wifiSsid').value = net.ssid || '';
    document.getElementById('netHost').value = net.hostname || 'illuminati';
    document.getElementById('netTz').value = net.tz || 'CST6CDT,M3.2.0,M11.1.0';
    const preset = document.getElementById('tzPreset');
    preset.value = [...preset.options].some(o=>o.value === net.tz) ? net.tz : '';
  }

  document.getElementById('wifiStatusText').textContent = net.ap_mode
    ? `Setup AP (${net.ip})`
    : `Connected to ${net.ssid} (${net.ip}, ${net.rssi} dBm)`;

  if(state.firmware){
    document.getElementById('fwInfo').textContent = `${state.firmware.partition} · ${state.firmware.build}`;
  }

  // Alert banner
  const ab = document.getElementById('alertBanner');
  if(state.alert && state.alert.active){
    document.getElementById('alertText').textContent = state.alert.label || 'Celebration active!';
    ab.classList.add('show');
  }else{
    ab.classList.remove('show');
  }

  // Sports cards & settings
  if(state.sports){
    renderGameCard('mbb', state.sports.basketball, state.sports.basketball_enabled, net.connected);
    renderGameCard('cfb', state.sports.football, state.sports.football_enabled, net.connected);
    if(!document.getElementById('spPoll').dataset.init){
      document.getElementById('spPoll').dataset.init = '1';
      document.getElementById('spMbb').checked = !!state.sports.basketball_enabled;
      document.getElementById('spCfb').checked = !!state.sports.football_enabled;
      document.getElementById('spAmb').checked = !!state.sports.game_ambiance;
      document.getElementById('spPoll').value = state.sports.live_poll_sec || 10;
    }
  }
}

function renderGameCard(prefix, g, enabled, wifiConnected){
  const badge = document.getElementById(prefix + 'Badge');
  const matchup = document.getElementById(prefix + 'Matchup');
  const score = document.getElementById(prefix + 'Score');
  const detail = document.getElementById(prefix + 'Detail');

  if(!enabled){
    badge.textContent = 'OFF';
    badge.className = 'badge';
    matchup.textContent = 'Tracking paused';
    score.classList.add('hidden');
    detail.textContent = 'Enable below to track live scores';
    return;
  }
  if(!wifiConnected){
    badge.textContent = 'NO WI-FI';
    badge.className = 'badge';
    matchup.textContent = 'Connect to home Wi-Fi';
    score.classList.add('hidden');
    detail.textContent = 'Live ESPN polling starts once online';
    return;
  }
  if(!g || (!g.poll_ok && !g.short_name)){
    badge.textContent = g && g.error ? 'RETRYING' : 'SYNCING';
    badge.className = 'badge';
    matchup.textContent = 'Checking ESPN...';
    score.classList.add('hidden');
    detail.textContent = g && g.error ? g.error : 'Fetching Auburn schedule';
    return;
  }

  matchup.textContent = g.short_name || 'Auburn Tigers';
  detail.textContent = g.detail || '';

  if(g.state === 'in'){
    badge.textContent = 'LIVE';
    badge.className = 'badge live';
    score.textContent = `AUB ${Math.max(0,g.auburn_score)} – ${g.opp_abbr || 'OPP'} ${Math.max(0,g.opp_score)}`;
    score.classList.remove('hidden');
  }else if(g.state === 'post'){
    badge.textContent = g.auburn_winner ? 'WIN' : 'FINAL';
    badge.className = 'badge final';
    score.textContent = `AUB ${Math.max(0,g.auburn_score)} – ${g.opp_abbr || 'OPP'} ${Math.max(0,g.opp_score)}`;
    score.classList.remove('hidden');
  }else{
    badge.textContent = 'UPCOMING';
    badge.className = 'badge';
    score.classList.add('hidden');
  }
}

async function saveSports(){
  const payload = {
    basketball_enabled: document.getElementById('spMbb').checked,
    football_enabled: document.getElementById('spCfb').checked,
    game_ambiance: document.getElementById('spAmb').checked,
    live_poll_sec: +document.getElementById('spPoll').value
  };
  try{
    await fetch('/api/sports', {
      method: 'POST',
      headers: {'Content-Type':'application/json'},
      body: JSON.stringify(payload)
    });
    toast('Sports settings saved!');
    setTimeout(loadStatus, 1200);
  }catch(e){
    toast('Failed to save sports settings');
  }
}

async function refreshSports(){
  try{
    await fetch('/api/sports/refresh', {method:'POST'});
    toast('Polling ESPN...');
    setTimeout(loadStatus, 2500);
  }catch(e){
    toast('Refresh failed');
  }
}

async function testSports(preset){
  try{
    const res = await fetch('/api/sports/test', {
      method: 'POST',
      headers: {'Content-Type':'application/json'},
      body: JSON.stringify({preset})
    });
    const d = await res.json();
    toast(d.label || 'Celebration triggered!');
    loadStatus();
  }catch(e){
    toast('Test trigger failed');
  }
}

async function stopAlert(){
  try{
    await fetch('/api/alert/stop', {method:'POST'});
    toast('Celebration stopped');
    loadStatus();
  }catch(e){}
}

function syncControl(idPrefix, val){
  const r = document.getElementById(idPrefix + 'Range');
  const n = document.getElementById(idPrefix + 'Num');
  const v = document.getElementById(idPrefix + 'Val');
  if(r && document.activeElement !== r) r.value = val;
  if(n && document.activeElement !== n) n.value = val;
  if(v) v.textContent = val;
}

function renderParamsVisibility(){
  if(!state) return;
  const showAll = document.getElementById('showAllParams').checked;
  const allowed = ROUTINE_PARAMS[state.routine.name] || [];
  let visibleCount = 0;
  document.querySelectorAll('#paramsCard [data-param]').forEach(el => {
    const show = showAll || allowed.includes(el.dataset.param);
    el.classList.toggle('hidden', !show);
    if(show) visibleCount++;
  });
  document.getElementById('paramsCard').classList.toggle('hidden', visibleCount === 0 && !showAll);
}

async function selectRoutine(name){
  if(!state) return;
  if(name !== 'off') lastActiveRoutine = name;
  const res = await fetch('/api/routine', {
    method: 'POST',
    headers: {'Content-Type':'application/json'},
    body: JSON.stringify({
      name,
      colors: state.routine.args.colors,
      brightness: state.routine.args.brightness,
      apply_defaults: true
    })
  });
  state.routine = await res.json();
  renderAll();
}

function togglePower(){
  if(!state) return;
  if(state.routine.name === 'off'){
    selectRoutine(lastActiveRoutine || 'rainbow');
  }else{
    selectRoutine('off');
  }
}

function addColor(rgb){
  if(!state) return;
  if(state.routine.args.colors.length >= 16){ toast('Max 16 colors'); return; }
  state.routine.args.colors.push([...rgb]);
  if(state.routine.name === 'off') state.routine.name = 'solid';
  pushRoutine();
  renderAll();
}

function addCustomColor(){
  const hex = document.getElementById('customPicker').value.replace('#','');
  const rgb = [parseInt(hex.slice(0,2),16), parseInt(hex.slice(2,4),16), parseInt(hex.slice(4,6),16)];
  addColor(rgb);
}

function clearColors(){
  if(!state) return;
  state.routine.args.colors = [];
  pushRoutine();
  renderAll();
}

function setParam(key, val){
  if(!state || Number.isNaN(val)) return;
  state.routine.args[key] = val;
  const idMap = {brightness:'brightness',delay:'delay',length:'length',spread:'spread',spacing:'spacing',surround_spacing:'surround'};
  if(idMap[key]) syncControl(idMap[key], val);
  pushRoutine();
}

function pushRoutine(){
  clearTimeout(updateTimer);
  updateTimer = setTimeout(async ()=>{
    if(!state) return;
    const r = state.routine;
    try{
      const res = await fetch('/api/routine', {
        method: 'POST',
        headers: {'Content-Type':'application/json'},
        body: JSON.stringify({
          name: r.name,
          colors: r.args.colors,
          brightness: r.args.brightness,
          delay: r.args.delay,
          length: r.args.length,
          spacing: r.args.spacing,
          surround_spacing: r.args.surround_spacing,
          spread: r.args.spread,
          reverse: !!r.args.reverse,
          apply_defaults: false
        })
      });
      state.routine = await res.json();
    }catch(e){}
  }, 75);
}

async function saveSettings(){
  const payload = {
    num_pixels: +document.getElementById('hwPixels').value,
    data_pin: +document.getElementById('hwPin').value,
    pixel_order: document.getElementById('hwOrder').value,
    top_light: +document.getElementById('hwTop').value,
    clockwise: document.getElementById('hwCw').checked,
    hostname: document.getElementById('netHost').value.trim(),
    tz: document.getElementById('netTz').value.trim()
  };
  try{
    const res = await fetch('/api/settings', {
      method: 'POST',
      headers: {'Content-Type':'application/json'},
      body: JSON.stringify(payload)
    });
    if(!res.ok) throw new Error();
    toast('Settings saved & applied!');
    document.getElementById('hwPixels').dataset.init = '';
    loadStatus();
  }catch(e){
    toast('Failed to save settings');
  }
}

async function testColorOrder(){
  try{
    await fetch('/api/test-order', {method:'POST'});
    toast('Lighting LEDs 1–4 as Red, Green, Blue, White (6s)');
  }catch(e){
    toast('Test request failed');
  }
}

async function scanWifi(){
  const btn = document.getElementById('scanBtn');
  const list = document.getElementById('wifiList');
  btn.textContent = 'Scanning...';
  btn.disabled = true;
  try{
    const res = await fetch('/api/wifi/scan');
    const nets = await res.json();
    list.innerHTML = '';
    list.classList.remove('hidden');
    if(!nets.length){
      list.innerHTML = '<div class="hint">No networks found.</div>';
    }
    nets.forEach(n => {
      const div = document.createElement('div');
      div.className = 'wifi-item';
      div.innerHTML = `<span>${n.ssid}</span><span class="hint">${n.secure?'🔒 ':''}${n.rssi} dBm</span>`;
      div.onclick = () => {
        document.getElementById('wifiSsid').value = n.ssid;
        document.getElementById('wifiPass').focus();
      };
      list.appendChild(div);
    });
  }catch(e){
    toast('Wi-Fi scan failed');
  }finally{
    btn.textContent = 'Scan Nearby Networks';
    btn.disabled = false;
  }
}

async function saveWifi(){
  const ssid = document.getElementById('wifiSsid').value.trim();
  const password = document.getElementById('wifiPass').value;
  if(!ssid){ toast('Enter a Wi-Fi SSID'); return; }
  try{
    await fetch('/api/wifi', {
      method: 'POST',
      headers: {'Content-Type':'application/json'},
      body: JSON.stringify({ssid, password})
    });
    const host = document.getElementById('netHost').value.trim() || 'illuminati';
    toast(`Connecting to "${ssid}"... Open http://${host}.local shortly.`);
  }catch(e){
    toast('Failed to save Wi-Fi');
  }
}

async function resetWifi(){
  if(!confirm('Clear saved Wi-Fi credentials and start the Illuminati-Setup hotspot?')) return;
  try{
    await fetch('/api/wifi/reset', {method:'POST'});
    toast('Wi-Fi cleared. Join "Illuminati-Setup" hotspot.');
  }catch(e){}
}

function uploadFirmware(){
  const input = document.getElementById('otaFile');
  const file = input.files && input.files[0];
  if(!file){ toast('Choose a firmware.bin file first'); return; }
  const btn = document.getElementById('otaBtn');
  const wrap = document.getElementById('otaProgWrap');
  const bar = document.getElementById('otaProgBar');
  const st = document.getElementById('otaStatus');

  btn.disabled = true;
  wrap.style.display = 'block';
  bar.style.width = '0%';
  st.textContent = 'Uploading firmware...';

  const xhr = new XMLHttpRequest();
  xhr.open('POST', '/api/ota', true);
  xhr.upload.onprogress = (e) => {
    if(e.lengthComputable){
      const pct = Math.round((e.loaded / e.total) * 100);
      bar.style.width = pct + '%';
      st.textContent = `Uploading... ${pct}%`;
    }
  };
  xhr.onload = () => {
    if(xhr.status === 200){
      bar.style.width = '100%';
      st.textContent = 'Update complete! Rebooting ESP32...';
      toast('Firmware updated! Reloading in 6s...');
      setTimeout(()=>location.reload(), 6000);
    }else{
      btn.disabled = false;
      st.textContent = 'Update failed: ' + xhr.responseText;
      toast('Firmware update failed');
    }
  };
  xhr.onerror = () => {
    btn.disabled = false;
    st.textContent = 'Upload interrupted.';
    toast('Upload error');
  };
  const fd = new FormData();
  fd.append('firmware', file, file.name);
  xhr.send(fd);
}

loadStatus();
setInterval(()=>{
  if(!state) return;
  if(currentTab === 'sports' || (state.alert && state.alert.active) || state.routine.name === 'clock'){
    loadStatus();
  }
}, 5000);
</script>
</body>
</html>
)rawliteral";

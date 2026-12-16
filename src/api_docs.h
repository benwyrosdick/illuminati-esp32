#pragma once

#include <pgmspace.h>

static const char API_OPENAPI_JSON[] PROGMEM = R"rawliteral({
  "openapi": "3.0.3",
  "info": {
    "title": "Illuminati ESP32 API",
    "version": "1.0.0",
    "description": "REST API for controlling Illuminati NeoPixel LED routines, celebration alert overlays, Auburn live sports tracking, hardware settings, and Wi-Fi."
  },
  "paths": {
    "/api/status": {
      "get": {
        "summary": "Get full device status",
        "description": "Returns current routine, available routines, named colors, themes, hardware config, network status, active alert, and Auburn sports snapshots.",
        "responses": { "200": { "description": "JSON status object" } }
      }
    },
    "/off": {
      "get": {
        "summary": "Turn all LEDs off (legacy)",
        "responses": { "200": { "description": "Updated routine state" } }
      }
    },
    "/routine/{name}": {
      "get": {
        "summary": "Set routine via query parameters (legacy)",
        "parameters": [
          { "name": "name", "in": "path", "required": true, "schema": { "type": "string", "enum": ["off","chase","cycle","fade","flicker","rainbow","solid","trails","twinkle","clock"] } },
          { "name": "color", "in": "query", "description": "Repeatable. Theme name, color name, 6-char hex, or hue degrees.", "schema": { "type": "string" } },
          { "name": "brightness", "in": "query", "schema": { "type": "integer", "minimum": 1, "maximum": 100 } },
          { "name": "delay", "in": "query", "schema": { "type": "integer", "minimum": 5, "maximum": 2000 } },
          { "name": "length", "in": "query", "schema": { "type": "integer", "minimum": 1, "maximum": 100 } },
          { "name": "spacing", "in": "query", "schema": { "type": "integer", "minimum": 0, "maximum": 50 } },
          { "name": "surround_spacing", "in": "query", "schema": { "type": "integer", "minimum": 0, "maximum": 50 } },
          { "name": "spread", "in": "query", "schema": { "type": "integer", "minimum": 0, "maximum": 180 } },
          { "name": "reverse", "in": "query", "schema": { "type": "boolean" } }
        ],
        "responses": { "200": { "description": "Updated routine state" }, "400": { "description": "Unknown routine" } }
      }
    },
    "/api/routine": {
      "post": {
        "summary": "Set routine and parameters via JSON",
        "requestBody": {
          "required": true,
          "content": {
            "application/json": {
              "schema": {
                "type": "object",
                "properties": {
                  "name": { "type": "string", "enum": ["off","chase","cycle","fade","flicker","rainbow","solid","trails","twinkle","clock"] },
                  "colors": { "type": "array", "description": "Array of [r,g,b] tuples or color/theme/hex strings" },
                  "brightness": { "type": "integer", "minimum": 1, "maximum": 100 },
                  "delay": { "type": "integer", "minimum": 5, "maximum": 2000 },
                  "length": { "type": "integer", "minimum": 1, "maximum": 100 },
                  "spacing": { "type": "integer", "minimum": 0, "maximum": 50 },
                  "surround_spacing": { "type": "integer", "minimum": 0, "maximum": 50 },
                  "spread": { "type": "integer", "minimum": 0, "maximum": 180 },
                  "reverse": { "type": "boolean" },
                  "apply_defaults": { "type": "boolean", "default": false }
                }
              }
            }
          }
        },
        "responses": { "200": { "description": "Updated routine state" } }
      }
    },
    "/api/alert": {
      "post": {
        "summary": "Trigger a temporary flash + pattern celebration overlay",
        "description": "Plays a rapid flash burst followed by a pattern, then automatically restores the previous routine and brightness.",
        "requestBody": {
          "required": true,
          "content": {
            "application/json": {
              "schema": {
                "type": "object",
                "properties": {
                  "label": { "type": "string", "default": "Alert!" },
                  "pattern": { "type": "string", "enum": ["chase","trails","twinkle"], "default": "chase" },
                  "colors": { "type": "array", "description": "Array of [r,g,b] tuples or color/theme/hex strings" },
                  "flash_ms": { "type": "integer", "minimum": 0, "maximum": 10000, "default": 1500 },
                  "flash_interval_ms": { "type": "integer", "minimum": 40, "maximum": 1000, "default": 120 },
                  "duration_ms": { "type": "integer", "minimum": 1000, "maximum": 60000, "default": 10000 },
                  "delay": { "type": "integer", "minimum": 15, "maximum": 500, "default": 75 },
                  "brightness": { "type": "integer", "minimum": 10, "maximum": 100, "default": 80 }
                }
              }
            }
          }
        },
        "responses": { "200": { "description": "Alert triggered" } }
      }
    },
    "/api/alert/stop": {
      "post": {
        "summary": "Stop active celebration overlay immediately",
        "responses": { "200": { "description": "Alert cancelled" } }
      }
    },
    "/api/sports": {
      "post": {
        "summary": "Update Auburn sports tracking settings",
        "requestBody": {
          "required": true,
          "content": {
            "application/json": {
              "schema": {
                "type": "object",
                "properties": {
                  "basketball_enabled": { "type": "boolean" },
                  "football_enabled": { "type": "boolean" },
                  "game_ambiance": { "type": "boolean" },
                  "live_poll_sec": { "type": "integer", "minimum": 5, "maximum": 60 }
                }
              }
            }
          }
        },
        "responses": { "200": { "description": "Settings saved" } }
      }
    },
    "/api/sports/refresh": {
      "post": {
        "summary": "Force an immediate ESPN poll for Auburn games",
        "responses": { "200": { "description": "Refresh scheduled" } }
      }
    },
    "/api/sports/test": {
      "post": {
        "summary": "Preview an Auburn score celebration",
        "requestBody": {
          "required": true,
          "content": {
            "application/json": {
              "schema": {
                "type": "object",
                "properties": {
                  "preset": { "type": "string", "enum": ["mbb_1","mbb_2","mbb_3","cfb_1","cfb_2","cfb_3","cfb_td","win"] }
                },
                "required": ["preset"]
              }
            }
          }
        },
        "responses": { "200": { "description": "Celebration triggered" } }
      }
    },
    "/api/settings": {
      "get": {
        "summary": "Read settings and device status",
        "responses": { "200": { "description": "Full device status JSON" } }
      },
      "post": {
        "summary": "Update LED hardware, hostname, and timezone settings",
        "requestBody": {
          "required": true,
          "content": {
            "application/json": {
              "schema": {
                "type": "object",
                "properties": {
                  "num_pixels": { "type": "integer", "minimum": 1, "maximum": 600 },
                  "data_pin": { "type": "integer", "enum": [4,5,13,14,16,17,18,19,21,22,23,25,26,27,32,33] },
                  "pixel_order": { "type": "string", "enum": ["GRB","RGB","BRG","RBG","GRBW","RGBW"] },
                  "top_light": { "type": "integer", "minimum": 0, "maximum": 599 },
                  "clockwise": { "type": "boolean" },
                  "hostname": { "type": "string" },
                  "tz": { "type": "string", "description": "POSIX timezone string" }
                }
              }
            }
          }
        },
        "responses": { "200": { "description": "Settings saved and applied" } }
      }
    },
    "/api/test-order": {
      "post": {
        "summary": "Run 6-second Red/Green/Blue/White channel order test",
        "responses": { "200": { "description": "Test started" } }
      }
    },
    "/api/wifi/scan": {
      "get": {
        "summary": "Scan nearby Wi-Fi networks",
        "responses": { "200": { "description": "Array of {ssid, rssi, secure}" } }
      }
    },
    "/api/wifi": {
      "post": {
        "summary": "Save Wi-Fi credentials and connect",
        "requestBody": {
          "required": true,
          "content": {
            "application/json": {
              "schema": {
                "type": "object",
                "properties": {
                  "ssid": { "type": "string" },
                  "password": { "type": "string" }
                },
                "required": ["ssid"]
              }
            }
          }
        },
        "responses": { "200": { "description": "Credentials saved; reconnecting" } }
      }
    },
    "/api/wifi/reset": {
      "post": {
        "summary": "Clear saved Wi-Fi credentials and start Illuminati-Setup AP",
        "responses": { "200": { "description": "Wi-Fi reset" } }
      }
    },
    "/api/ota": {
      "post": {
        "summary": "Upload new ESP32 firmware binary over HTTP (OTA)",
        "requestBody": {
          "required": true,
          "content": {
            "multipart/form-data": {
              "schema": {
                "type": "object",
                "properties": {
                  "firmware": { "type": "string", "format": "binary" }
                },
                "required": ["firmware"]
              }
            }
          }
        },
        "responses": { "200": { "description": "Firmware written; device rebooting" }, "500": { "description": "OTA error" } }
      }
    }
  }
})rawliteral";

static const char API_DOCS_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Illuminati API Docs</title>
<style>
:root{
  --bg:#0d1017;--card:#161b26;--card2:#1d2433;--border:#2a3347;
  --text:#e8edf7;--muted:#8d99b2;--accent:#6c8cff;--accent2:#9b7bff;
  --get:#34d399;--post:#60a5fa;--warn:#fbbf24;--danger:#ef5350;--radius:14px;
}
*{box-sizing:border-box}
body{margin:0;font-family:-apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,sans-serif;background:var(--bg);color:var(--text);line-height:1.5;padding-bottom:48px}
header{position:sticky;top:0;z-index:20;background:rgba(13,16,23,.92);backdrop-filter:blur(12px);border-bottom:1px solid var(--border);padding:12px 16px}
.head-inner{max-width:900px;margin:0 auto;display:flex;align-items:center;justify-content:space-between;gap:12px;flex-wrap:wrap}
.brand{font-weight:800;font-size:1.1rem;display:flex;align-items:center;gap:10px}
.links{display:flex;gap:8px;align-items:center}
a.pill,button.pill{text-decoration:none;font-size:.82rem;font-weight:600;color:var(--text);background:var(--card2);border:1px solid var(--border);padding:6px 12px;border-radius:999px;cursor:pointer}
a.pill:hover,button.pill:hover{border-color:var(--accent)}
main{max-width:900px;margin:0 auto;padding:18px 16px}
.intro{background:var(--card);border:1px solid var(--border);border-radius:var(--radius);padding:16px;margin-bottom:18px}
.intro p{margin:6px 0;color:var(--muted);font-size:.92rem}
.chips{display:flex;flex-wrap:wrap;gap:6px;margin-top:10px}
.chip{font-family:ui-monospace,SFMono-Regular,Menlo,monospace;font-size:.76rem;background:var(--card2);border:1px solid var(--border);padding:3px 8px;border-radius:6px;color:#cbd5e1}
h2{margin:24px 0 10px;font-size:.86rem;text-transform:uppercase;letter-spacing:1px;color:var(--muted)}
.ep{background:var(--card);border:1px solid var(--border);border-radius:var(--radius);margin-bottom:12px;overflow:hidden}
.ep-head{display:flex;align-items:center;gap:10px;padding:13px 15px;cursor:pointer;user-select:none;flex-wrap:wrap}
.ep-head:hover{background:rgba(255,255,255,.02)}
.method{font-family:ui-monospace,SFMono-Regular,Menlo,monospace;font-size:.75rem;font-weight:800;padding:3px 9px;border-radius:6px;min-width:54px;text-align:center}
.method.GET{background:rgba(52,211,153,.15);color:var(--get);border:1px solid rgba(52,211,153,.35)}
.method.POST{background:rgba(96,165,250,.15);color:var(--post);border:1px solid rgba(96,165,250,.35)}
.path{font-family:ui-monospace,SFMono-Regular,Menlo,monospace;font-weight:700;font-size:.95rem}
.sum{color:var(--muted);font-size:.86rem;margin-left:auto}
.ep-body{border-top:1px solid var(--border);padding:14px 15px;display:none}
.ep.open .ep-body{display:block}
.desc{margin:0 0 12px;color:var(--muted);font-size:.9rem}
table{width:100%;border-collapse:collapse;font-size:.84rem;margin-bottom:12px}
th,td{text-align:left;padding:7px 8px;border-bottom:1px solid var(--border);vertical-align:top}
th{color:var(--muted);font-weight:600;font-size:.76rem;text-transform:uppercase;letter-spacing:.5px}
code{font-family:ui-monospace,SFMono-Regular,Menlo,monospace;font-size:.82rem;background:var(--card2);padding:2px 5px;border-radius:5px;color:#cbd5e1}
.try-box{background:var(--bg);border:1px solid var(--border);border-radius:10px;padding:12px;margin-top:8px}
.try-row{display:flex;gap:8px;align-items:center;margin-bottom:8px;flex-wrap:wrap}
input[type=text],textarea{width:100%;font-family:ui-monospace,SFMono-Regular,Menlo,monospace;font-size:.82rem;background:var(--card2);color:var(--text);border:1px solid var(--border);border-radius:8px;padding:8px 10px}
textarea{min-height:92px;resize:vertical}
.btn{padding:7px 13px;border-radius:8px;border:1px solid var(--border);background:var(--card2);color:var(--text);font-weight:600;font-size:.82rem;cursor:pointer}
.btn.primary{background:var(--accent);border-color:transparent;color:#fff}
.btn.danger{background:rgba(239,83,80,.15);border-color:rgba(239,83,80,.45);color:var(--danger)}
pre.resp{margin:10px 0 0;background:#090c12;border:1px solid var(--border);border-radius:8px;padding:10px;font-family:ui-monospace,SFMono-Regular,Menlo,monospace;font-size:.78rem;overflow-x:auto;max-height:260px;display:none;white-space:pre-wrap;word-break:break-word}
pre.resp.show{display:block}
.curl-preview{font-family:ui-monospace,SFMono-Regular,Menlo,monospace;font-size:.76rem;color:#93c5fd;background:#090c12;border:1px solid var(--border);border-radius:8px;padding:8px 10px;overflow-x:auto;margin-top:8px;white-space:pre-wrap;word-break:break-all}
.toast{position:fixed;bottom:18px;left:50%;transform:translateX(-50%);background:#1f2937;color:#fff;padding:9px 16px;border-radius:999px;border:1px solid var(--border);font-size:.84rem;opacity:0;pointer-events:none;transition:opacity .2s;z-index:50}
.toast.show{opacity:1}
</style>
</head>
<body>
<header>
  <div class="head-inner">
    <div class="brand">Illuminati API Docs</div>
    <div class="links">
      <a class="pill" href="/">← Lights UI</a>
      <a class="pill" href="/api/openapi.json" target="_blank">OpenAPI JSON</a>
    </div>
  </div>
</header>

<main>
  <div class="intro">
    <div><strong>Base URL:</strong> <code id="baseUrl"></code> · <strong>CORS:</strong> Enabled (<code>*</code>) · <strong>Auth:</strong> None (LAN only)</div>
    <p>Click any endpoint below to inspect its parameters, copy a ready-to-run <code>curl</code> command, or test it live against your ESP32.</p>
    <div class="chips">
      <span class="chip">Routines: off, solid, chase, cycle, fade, flicker, rainbow, trails, twinkle, clock</span>
      <span class="chip">Themes: mardi_gras, rainbow, xmas, easter, rgb, auburn</span>
      <span class="chip">Colors: red, orange, yellow, green, blue, indigo, violet, white, black, #RRGGBB, 0-360°</span>
    </div>
  </div>

  <div id="sections"></div>
</main>

<div class="toast" id="toast"></div>

<script>
const BASE = window.location.origin;
document.getElementById('baseUrl').textContent = BASE;

const SECTIONS = [
  {
    title: 'Status & Lights',
    endpoints: [
      {
        method: 'GET',
        path: '/api/status',
        summary: 'Full device, lights, network & sports state',
        desc: 'Returns the active routine and args, all available routines/colors/themes, hardware config, Wi-Fi/NTP info, active alert status, and Auburn basketball & football snapshots.',
        params: []
      },
      {
        method: 'POST',
        path: '/api/routine',
        summary: 'Set routine & parameters (JSON)',
        desc: 'Updates the active LED routine and persists to NVS flash after 2 seconds. Colors can be RGB tuples ([229,96,0]) or strings (color names, theme names like "auburn", 6-char hex, or hue degrees).',
        params: [
          ['name', 'string', 'off | solid | chase | cycle | fade | flicker | rainbow | trails | twinkle | clock'],
          ['colors', 'array', 'Up to 16 colors: [r,g,b] or strings ("auburn", "red", "ff6600", "120")'],
          ['brightness', 'int', '1–100 (%)'],
          ['delay', 'int', '5–2000 (ms between animation ticks)'],
          ['length', 'int', '1–100 (pixels per color / trail or fade length)'],
          ['spacing', 'int', '0–50 (dark pixels between colors)'],
          ['surround_spacing', 'int', '0–50 (dark pixels after full color group)'],
          ['spread', 'int', '0–180 (hue jitter degrees for flicker)'],
          ['reverse', 'bool', 'Reverse animation direction'],
          ['apply_defaults', 'bool', 'If true, loads routine defaults before applying explicit fields']
        ],
        body: {
          name: 'chase',
          colors: ['auburn'],
          brightness: 50,
          delay: 120,
          length: 3,
          surround_spacing: 3,
          reverse: false
        }
      },
      {
        method: 'GET',
        path: '/routine/chase?color=auburn&brightness=50&delay=150',
        displayPath: '/routine/{name}',
        summary: 'Legacy query-parameter routine endpoint',
        desc: 'Compatible with the original Raspberry Pi illuminati Flask server. Repeatable color query params accept theme names, named colors, 6-char hex, or hue degrees.',
        params: [
          ['name (path)', 'string', 'Routine name (e.g. solid, chase, rainbow, twinkle, clock)'],
          ['color', 'query (repeatable)', 'e.g. ?color=ff0000&color=00ff00 or ?color=auburn'],
          ['brightness', 'query int', '1–100'],
          ['delay', 'query int', '5–2000 ms'],
          ['length / spacing / surround_spacing / spread', 'query int', 'Optional routine parameters'],
          ['reverse', 'query bool', 'true or 1']
        ]
      },
      {
        method: 'GET',
        path: '/off',
        summary: 'Turn all LEDs off',
        desc: 'Immediately sets the active routine to off.',
        params: []
      }
    ]
  },
  {
    title: 'Alerts & Celebrations (Webhooks)',
    endpoints: [
      {
        method: 'POST',
        path: '/api/alert',
        summary: 'Trigger temporary flash + pattern overlay',
        desc: 'Great for webhooks (Home Assistant, CI/CD, doorbells, timers). Plays a rapid flash burst for flash_ms, runs a high-energy pattern until duration_ms, then automatically restores whatever routine and brightness were active before.',
        params: [
          ['label', 'string', 'Short label shown in Web UI banner'],
          ['pattern', 'string', 'chase | trails | twinkle (default: chase)'],
          ['colors', 'array', 'RGB tuples or strings (e.g. ["auburn"] or ["00ff00","ffffff"])'],
          ['flash_ms', 'int', '0–10000 ms (Phase 1 flash burst duration, default 1500)'],
          ['flash_interval_ms', 'int', '40–1000 ms (flash toggle speed, default 120)'],
          ['duration_ms', 'int', '1000–60000 ms (total alert duration, default 10000)'],
          ['delay', 'int', '15–500 ms (Phase 2 pattern speed, default 75)'],
          ['brightness', 'int', '10–100 (minimum brightness during alert, default 80)']
        ],
        body: {
          label: 'Build Succeeded!',
          pattern: 'trails',
          colors: ['00ff66', 'ffffff'],
          flash_ms: 1200,
          flash_interval_ms: 120,
          duration_ms: 8000,
          delay: 55,
          brightness: 75
        }
      },
      {
        method: 'POST',
        path: '/api/alert/stop',
        summary: 'Stop active alert / celebration',
        desc: 'Immediately cancels any running celebration overlay and restores the previous routine.',
        params: []
      }
    ]
  },
  {
    title: 'Auburn Live Sports',
    endpoints: [
      {
        method: 'POST',
        path: '/api/sports',
        summary: 'Configure Auburn Basketball & Football tracking',
        desc: 'Saves tracking preferences to flash and updates the Core 0 ESPN polling task immediately.',
        params: [
          ['basketball_enabled', 'bool', 'Track Auburn Men\'s Basketball (ESPN Team 2)'],
          ['football_enabled', 'bool', 'Track Auburn Football (ESPN Team 2)'],
          ['game_ambiance', 'bool', 'Slow Auburn orange & blue fade while a game is live'],
          ['live_poll_sec', 'int', '5–60 seconds between ESPN polls during live games']
        ],
        body: {
          basketball_enabled: true,
          football_enabled: true,
          game_ambiance: false,
          live_poll_sec: 10
        }
      },
      {
        method: 'POST',
        path: '/api/sports/refresh',
        summary: 'Poll ESPN immediately',
        desc: 'Triggers an immediate out-of-cycle ESPN poll for enabled Auburn sports.',
        params: []
      },
      {
        method: 'POST',
        path: '/api/sports/test',
        summary: 'Preview an Auburn celebration',
        desc: 'Triggers one of the built-in Auburn Basketball / Football score or victory celebrations.',
        params: [
          ['preset', 'string', 'mbb_1 | mbb_2 | mbb_3 | cfb_1 | cfb_2 | cfb_3 | cfb_td | win']
        ],
        body: { preset: 'mbb_3' }
      }
    ]
  },
  {
    title: 'Hardware, Time & Wi-Fi',
    endpoints: [
      {
        method: 'POST',
        path: '/api/settings',
        summary: 'Update LED hardware, hostname, and timezone',
        desc: 'Reconfigures the NeoPixel driver live and saves all fields to NVS flash. Only include fields you want to change.',
        params: [
          ['num_pixels', 'int', '1–600'],
          ['data_pin', 'int', 'Safe ESP32 GPIOs: 4,5,13,14,16,17,18,19,21,22,23,25,26,27,32,33'],
          ['pixel_order', 'string', 'GRB | RGB | BRG | RBG | GRBW | RGBW'],
          ['top_light', 'int', '0..(num_pixels-1) — 12 o\'clock pixel for clock routine'],
          ['clockwise', 'bool', 'Clock hand direction'],
          ['hostname', 'string', 'mDNS hostname (e.g. "illuminati" -> illuminati.local)'],
          ['tz', 'string', 'POSIX TZ string (e.g. "CST6CDT,M3.2.0,M11.1.0")']
        ],
        body: {
          num_pixels: 50,
          pixel_order: 'RGB',
          top_light: 4,
          clockwise: true
        }
      },
      {
        method: 'POST',
        path: '/api/test-order',
        summary: 'Run 6-second R-G-B-W channel order test',
        desc: 'Lights the first LEDs Red, Green, Blue, White for 6 seconds to verify RGB/RGBW channel order.',
        params: []
      },
      {
        method: 'GET',
        path: '/api/wifi/scan',
        summary: 'Scan nearby Wi-Fi networks',
        desc: 'Scans 2.4 GHz Wi-Fi networks and returns deduplicated [{ssid, rssi, secure}] entries.',
        params: []
      },
      {
        method: 'POST',
        path: '/api/wifi',
        summary: 'Save Wi-Fi credentials & connect',
        desc: 'Saves SSID and password to NVS flash and reconnects in STA mode (falls back to Illuminati-Setup AP if connection fails after 15s).',
        params: [
          ['ssid', 'string', '2.4 GHz Wi-Fi network name'],
          ['password', 'string', 'Wi-Fi password (empty for open networks)']
        ],
        body: { ssid: 'MyWiFi', password: 'secret' },
        danger: true
      },
      {
        method: 'POST',
        path: '/api/wifi/reset',
        summary: 'Clear Wi-Fi & start Illuminati-Setup AP',
        desc: 'Erases saved Wi-Fi credentials and starts the fallback setup hotspot at 192.168.4.1.',
        params: [],
        danger: true
      },
      {
        method: 'POST',
        path: '/api/ota',
        summary: 'Upload new firmware.bin over HTTP (OTA)',
        desc: 'Accepts a multipart/form-data upload (field name "firmware") containing a compiled ESP32 .bin image, writes it to the inactive OTA partition, and reboots automatically. You can also upload via Settings → Firmware Update or "pio run -t upload -e esp32dev-ota".',
        params: [
          ['firmware', 'file (.bin)', 'Compiled .pio/build/esp32dev/firmware.bin uploaded as multipart/form-data']
        ],
        customCurl: 'curl -F "firmware=@.pio/build/esp32dev/firmware.bin" "{BASE}/api/ota"',
        noTry: true
      }
    ]
  }
];

function toast(msg){
  const t = document.getElementById('toast');
  t.textContent = msg;
  t.classList.add('show');
  clearTimeout(toast._t);
  toast._t = setTimeout(()=>t.classList.remove('show'), 2200);
}

function buildCurl(method, path, bodyStr){
  const url = `${BASE}${path.startsWith('/') ? path : '/' + path}`;
  if(method === 'GET') return `curl "${url}"`;
  if(!bodyStr || !bodyStr.trim()) return `curl -X POST "${url}"`;
  const compact = bodyStr.replace(/\s+/g, ' ').trim().replace(/'/g, "'\\''");
  return `curl -X POST "${url}" -H "Content-Type: application/json" -d '${compact}'`;
}

const root = document.getElementById('sections');
let epIdx = 0;

SECTIONS.forEach(sec => {
  const h = document.createElement('h2');
  h.textContent = sec.title;
  root.appendChild(h);

  sec.endpoints.forEach(ep => {
    const id = epIdx++;
    const card = document.createElement('div');
    card.className = 'ep' + (id === 0 ? ' open' : '');

    let paramsHtml = '';
    if(ep.params && ep.params.length){
      paramsHtml = `<table><thead><tr><th>Field</th><th>Type</th><th>Description</th></tr></thead><tbody>` +
        ep.params.map(p => `<tr><td><code>${p[0]}</code></td><td>${p[1]}</td><td>${p[2]}</td></tr>`).join('') +
        `</tbody></table>`;
    }

    const initBody = ep.body ? JSON.stringify(ep.body, null, 2) : '';
    const hasBody = ep.method === 'POST' && ep.body !== undefined;

    card.innerHTML = `
      <div class="ep-head" onclick="this.parentElement.classList.toggle('open')">
        <span class="method ${ep.method}">${ep.method}</span>
        <span class="path">${ep.displayPath || ep.path}</span>
        <span class="sum">${ep.summary}</span>
      </div>
      <div class="ep-body">
        <p class="desc">${ep.desc}</p>
        ${paramsHtml}
        <div class="try-box">
          <div class="try-row">
            <input type="text" id="path-${id}" value="${ep.path}" oninput="refreshCurl(${id},'${ep.method}')">
          </div>
          ${hasBody ? `<textarea id="body-${id}" oninput="refreshCurl(${id},'${ep.method}')">${initBody}</textarea>` : ''}
          <div class="try-row" style="margin-top:8px;margin-bottom:0">
            ${ep.noTry ? '' : `<button class="btn ${ep.danger ? 'danger' : 'primary'}" onclick="tryEndpoint(${id},'${ep.method}',${!!ep.danger})">Try It</button>`}
            <button class="btn" onclick="copyCurl(${id},'${ep.method}')">Copy curl</button>
          </div>
          <div class="curl-preview" id="curl-${id}"></div>
          <pre class="resp" id="resp-${id}"></pre>
        </div>
      </div>`;
    root.appendChild(card);
    if(ep.customCurl){
      document.getElementById(`curl-${id}`).textContent = ep.customCurl.replace('{BASE}', BASE);
    }else{
      refreshCurl(id, ep.method);
    }
  });
});

function refreshCurl(id, method){
  const path = document.getElementById(`path-${id}`).value.trim();
  const bodyEl = document.getElementById(`body-${id}`);
  const body = bodyEl ? bodyEl.value : '';
  document.getElementById(`curl-${id}`).textContent = buildCurl(method, path, body);
}

async function copyCurl(id, method){
  const cmd = document.getElementById(`curl-${id}`).textContent;
  try{
    await navigator.clipboard.writeText(cmd);
    toast('Copied curl command!');
  }catch(e){
    const ta = document.createElement('textarea');
    ta.value = cmd;
    document.body.appendChild(ta);
    ta.select();
    document.execCommand('copy');
    ta.remove();
    toast('Copied curl command!');
  }
}

async function tryEndpoint(id, method, danger){
  if(danger && !confirm('This will change or reset your ESP32 Wi-Fi connection. Continue?')) return;
  const path = document.getElementById(`path-${id}`).value.trim();
  const bodyEl = document.getElementById(`body-${id}`);
  const respEl = document.getElementById(`resp-${id}`);
  respEl.classList.add('show');
  respEl.textContent = 'Sending...';
  try{
    const opts = { method };
    if(method === 'POST' && bodyEl){
      opts.headers = { 'Content-Type': 'application/json' };
      opts.body = bodyEl.value;
    }
    const res = await fetch(path, opts);
    const txt = await res.text();
    let pretty = txt;
    try{ pretty = JSON.stringify(JSON.parse(txt), null, 2); }catch(e){}
    respEl.textContent = `HTTP ${res.status} ${res.statusText}\n\n${pretty}`;
  }catch(e){
    respEl.textContent = 'Request failed: ' + e.message;
  }
}
</script>
</body>
</html>
)rawliteral";

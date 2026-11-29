// Small built-in web server for the live preview page. Handles one short request at a time,
// which is plenty for a few people watching on the local network. It only answers GET
// requests, so nothing on the page can change the panels.

#include "web.h"

#include <arpa/inet.h>
#include <cerrno>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <netinet/in.h>
#include <poll.h>
#include <string>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

static const char kPage[] = R"HTML(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Matrix display preview</title>
<style>
  :root { color-scheme: dark; --fg: #9fd89f; --dim: #5d8a5d; --line: #1c2a1c; --panel: #0a0f0a; --warn: #e0c060; }
  html, body { margin: 0; min-height: 100%; background: #050705; color: var(--fg);
    font: 14px/1.4 ui-monospace, SFMono-Regular, Menlo, Consolas, monospace; }
  main { display: flex; flex-direction: column; align-items: center; gap: 14px;
    padding: 24px 16px 40px; box-sizing: border-box; }
  .views { display: inline-flex; border: 1px solid var(--line); border-radius: 6px; overflow: hidden; }
  .views button { border: 0; border-radius: 0; background: transparent; color: var(--dim); }
  .views button[aria-pressed=true] { background: #142614; color: var(--fg); }
  .frame { position: relative; padding: 10px; background: #000; border-radius: 6px;
    box-shadow: 0 0 0 1px var(--line), 0 10px 40px rgba(0,0,0,.6); max-width: 100%; box-sizing: border-box; }
  .frame.draft { box-shadow: 0 0 0 2px var(--warn), 0 10px 40px rgba(0,0,0,.6); }
  canvas { display: block; max-width: 100%; height: auto; }
  .status { display: flex; flex-wrap: wrap; justify-content: center; gap: 6px 18px; font-size: 12px; color: var(--dim); }
  .status .what { color: var(--fg); }
  .status .what.draft { color: var(--warn); }
  .dot { display: inline-block; width: 8px; height: 8px; border-radius: 50%; background: #3a3a3a; margin-right: 6px; }
  .live .dot { background: #3f3; box-shadow: 0 0 6px #3f3; }
  .down .dot { background: #c33; }
  section { width: min(100%, 640px); background: var(--panel); border: 1px solid var(--line);
    border-radius: 8px; padding: 16px 18px; box-sizing: border-box; }
  h2 { margin: 0 0 12px; font-size: 13px; font-weight: 600; letter-spacing: .08em;
    text-transform: uppercase; color: var(--dim); }
  .colors { display: grid; grid-template-columns: repeat(auto-fit, minmax(270px, 1fr)); gap: 8px 20px; }
  .row { display: grid; grid-template-columns: 38px 1fr 76px; align-items: center; gap: 10px; }
  .row label { cursor: pointer; }
  .row small { display: block; color: var(--dim); font-size: 11px; }
  .row.changed label::after { content: " *"; color: var(--warn); }
  input[type=color] { width: 38px; height: 30px; padding: 0; border: 1px solid var(--line);
    border-radius: 5px; background: none; cursor: pointer; }
  input[type=text] { width: 100%; box-sizing: border-box; background: #000; color: var(--fg);
    border: 1px solid var(--line); border-radius: 5px; padding: 5px 6px; font: inherit; }
  input[type=text].bad { border-color: #c33; }
  .buttons { display: flex; flex-wrap: wrap; gap: 8px; margin-top: 16px; }
  button { background: #102010; color: var(--fg); border: 1px solid #2a4a2a; border-radius: 5px;
    padding: 7px 12px; font: inherit; cursor: pointer; }
  button:hover { background: #183018; }
  button:disabled { opacity: .5; cursor: default; }
  button.primary { background: #2a5a1a; border-color: #4a8a3a; color: #eaffea; }
  .note { margin: 12px 0 0; font-size: 12px; color: var(--dim); }
  .note.draft { color: var(--warn); }
  .flags { margin-top: 16px; }
  .flags p, .flags li { margin: 0 0 6px; color: var(--dim); font-size: 12px; }
  .flags ol { margin: 10px 0 8px; padding-left: 20px; }
  .flags code { color: var(--fg); }
  .flags pre { margin: 0; padding: 8px 10px; background: #000; border: 1px solid var(--line);
    border-radius: 5px; white-space: pre-wrap; word-break: break-all; min-height: 1.4em; }
  .flags .copy { margin-top: 8px; }
  #msg { margin-top: 10px; min-height: 1.2em; font-size: 12px; color: var(--dim); }
  #msg.err { color: #e66; }
  [hidden] { display: none !important; }
</style>
</head>
<body>
<main>
  <div class="views" id="views" role="group" aria-label="What to preview" hidden>
    <button id="viewLive" aria-pressed="true">Live display</button>
    <button id="viewSample" aria-pressed="false">Sample plane screen</button>
  </div>
  <div class="frame" id="frame"><canvas id="led" aria-label="Preview of the LED matrix display"></canvas></div>
  <div class="status">
    <span id="state"><span class="dot"></span><span id="stateText">Connecting</span></span>
    <span class="what" id="what"></span>
    <span id="size"></span>
    <span id="fps"></span>
  </div>

  <section>
    <h2>Colors</h2>
    <div class="colors" id="colors"></div>
    <div class="buttons">
      <button id="startup">Display's colors</button>
      <button id="defaults">Built-in defaults</button>
      <button class="primary" id="showCli">Show command-line options</button>
    </div>
    <p class="note" id="note">Colors you pick here only change this preview. The panels keep their colors
      until you add the command-line options to the service and restart it.</p>

    <div id="msg"></div>

    <div class="flags" id="cli" hidden>
      <p>To use the colors shown above on the panels:</p>
      <ol>
        <li>Log in to the Pi: <code id="sshCommand"></code></li>
        <li>Run this command. It sets the colors in the service and restarts it:</li>
      </ol>
      <pre id="flags"></pre>
      <button class="copy" id="copy">Copy command</button>
    </div>
  </section>
</main>
<script>
const $ = id => document.getElementById(id);

// ---- State ----
let settings = null;      // Last answer from the server: the colors the display uses, and the defaults
let draft = null;         // Colors being tried on this page: key -> "rrggbb"
let view = 'live';        // 'live' or 'sample'
const rows = {};          // key -> {row, picker, text}

const toRgb = hex => [parseInt(hex.slice(0, 2), 16), parseInt(hex.slice(2, 4), 16), parseInt(hex.slice(4, 6), 16)];
const isDirty = () => !!(settings && draft && settings.fields.some(f => draft[f.key] !== settings.colors[f.key]));
function message(text, isError) { $('msg').textContent = text || ''; $('msg').className = isError ? 'err' : ''; }

// ---- Drawing the preview ----
const led = $('led'), ctx = led.getContext('2d');
const small = document.createElement('canvas'), sctx = small.getContext('2d');   // one pixel per LED
let mask = null, w = 0, h = 0, cell = 0, image = null;

function layout() {
  if (!w) return;
  const room = Math.min(window.innerWidth - 52, 1400);
  const css = Math.max(2, Math.floor(room / w));
  const dpr = window.devicePixelRatio || 1;
  cell = Math.max(2, Math.round(css * dpr));
  led.width = w * cell; led.height = h * cell;
  led.style.width = (w * css) + 'px';
  mask = document.createElement('canvas');           // black sheet with a round hole per LED
  mask.width = led.width; mask.height = led.height;
  const m = mask.getContext('2d');
  m.fillStyle = '#000'; m.fillRect(0, 0, mask.width, mask.height);
  m.globalCompositeOperation = 'destination-out';
  const r = cell * 0.42;
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
    m.beginPath(); m.arc((x + .5) * cell, (y + .5) * cell, r, 0, Math.PI * 2); m.fill();
  }
}
window.addEventListener('resize', layout);

function draw() {
  ctx.globalCompositeOperation = 'source-over';
  ctx.fillStyle = '#0c110c';                         // unlit LEDs
  ctx.fillRect(0, 0, led.width, led.height);
  ctx.imageSmoothingEnabled = false;
  ctx.globalCompositeOperation = 'lighter';
  ctx.drawImage(small, 0, 0, led.width, led.height);
  ctx.globalCompositeOperation = 'source-over';
  ctx.drawImage(mask, 0, 0);
  ctx.globalCompositeOperation = 'lighter';           // soft glow over the gaps
  ctx.globalAlpha = 0.35;
  ctx.imageSmoothingEnabled = true;
  ctx.filter = 'blur(' + Math.round(cell * 0.6) + 'px)';
  ctx.drawImage(small, 0, 0, led.width, led.height);
  ctx.filter = 'none';
  ctx.globalAlpha = 1;
}

function setState(cls, text) { $('state').className = cls; $('stateText').textContent = text; }

function showWhat() {
  const dirty = isDirty();
  const where = view === 'sample' ? 'Sample plane screen (not on the panels)' : 'Live display';
  if (!settings) return;
  $('what').textContent = dirty ? where + ' with your draft colors' : where;
  $('what').className = 'what' + (dirty ? ' draft' : '');
  $('frame').classList.toggle('draft', dirty);
}

let frames = 0, lastFps = performance.now();
async function frameLoop() {
  for (;;) {
    const started = performance.now();
    try {
      const res = await fetch(view === 'sample' ? 'layers?view=sample' : 'layers', { cache: 'no-store' });
      if (!res.ok) throw new Error(res.status);
      const buf = new Uint8Array(await res.arrayBuffer());
      // The number of colors comes from the settings, so wait for them.
      const roles = settings ? settings.fields.length : 0, start = 4 + roles * 3;
      const fw = buf[0] | buf[1] << 8, fh = buf[2] | buf[3] << 8;
      if (roles && fw && fh && buf.length >= start + fw * fh * 2) {
        if (fw !== w || fh !== h) {
          w = fw; h = fh; small.width = w; small.height = h;
          image = sctx.createImageData(w, h);
          $('size').textContent = w + ' x ' + h;
          layout();
        }
        // Colors to show: the draft if there is one, else the ones the frame was drawn with.
        const pal = [];
        const keys = settings ? settings.fields.map(f => f.key) : null;
        for (let r = 0; r < roles; r++)
          pal.push(isDirty() ? toRgb(draft[keys[r]]) : [buf[4 + r * 3], buf[5 + r * 3], buf[6 + r * 3]]);
        const d = image.data;
        for (let i = 0, j = start; i < w * h; i++, j += 2) {
          const role = buf[j], level = buf[j + 1], k = i * 4;
          if (role === 0 || role > roles) { d[k] = d[k + 1] = d[k + 2] = 0; }
          else {
            const c = pal[role - 1];
            d[k] = (c[0] * level / 255) | 0; d[k + 1] = (c[1] * level / 255) | 0; d[k + 2] = (c[2] * level / 255) | 0;
          }
          d[k + 3] = 255;
        }
        sctx.putImageData(image, 0, 0);
        draw();
        frames++;
        setState('live', 'Connected');
      } else {
        setState('', view === 'sample' ? 'Drawing the sample' : 'Waiting for the first frame');
      }
    } catch (e) {
      setState('down', 'Display not reachable, retrying');
      await new Promise(r => setTimeout(r, 2000));
    }
    const now = performance.now();
    if (now - lastFps > 1000) {
      $('fps').textContent = Math.round(frames * 1000 / (now - lastFps)) + ' fps';
      frames = 0; lastFps = now;
    }
    const wait = 50 - (performance.now() - started);   // the display draws about 20 frames a second
    if (wait > 0) await new Promise(r => setTimeout(r, wait));
  }
}

function setView(v) {
  view = v;
  $('viewLive').setAttribute('aria-pressed', v === 'live');
  $('viewSample').setAttribute('aria-pressed', v === 'sample');
  showWhat();
}
$('viewLive').onclick = () => setView('live');
$('viewSample').onclick = () => setView('sample');

// ---- Color controls: they only change this preview, never the panels ----
function buildRows(fields) {
  for (const f of fields) {
    const row = document.createElement('div');
    row.className = 'row';
    const picker = document.createElement('input');
    picker.type = 'color'; picker.id = 'c-' + f.key;
    const label = document.createElement('label');
    label.htmlFor = picker.id; label.textContent = f.description;
    const flag = document.createElement('small');
    flag.textContent = f.flag;
    const name = document.createElement('div');
    name.append(label, flag);
    const text = document.createElement('input');
    text.type = 'text'; text.maxLength = 7; text.spellcheck = false;
    text.setAttribute('aria-label', f.description + ' hex color');
    row.append(picker, name, text);
    $('colors').append(row);
    rows[f.key] = { row, picker, text };
    picker.addEventListener('input', () => { draft[f.key] = picker.value.slice(1); text.value = draft[f.key]; text.classList.remove('bad'); refresh(); });
    text.addEventListener('input', () => {
      const v = text.value.trim().replace(/^#/, '').toLowerCase();
      const ok = /^[0-9a-f]{6}$/.test(v);
      text.classList.toggle('bad', !ok);
      if (ok) { draft[f.key] = v; picker.value = '#' + v; refresh(); }
    });
  }
}

// Updates everything that depends on the draft colors.
function refresh(fillInputs) {
  if (!settings) return;
  const dirty = isDirty();
  for (const f of settings.fields) {
    const r = rows[f.key], v = draft[f.key];
    if (fillInputs) { r.text.value = v; r.picker.value = '#' + v; r.text.classList.remove('bad'); }
    r.row.classList.toggle('changed', v !== settings.colors[f.key]);
  }
  $('note').classList.toggle('draft', dirty);
  $('sshCommand').textContent = settings.sshCommand || ('ssh <your-user>@' + location.hostname);
  // --reset first, so the display ends up with exactly these colors.
  const flags = settings.fields.filter(f => draft[f.key] !== settings.defaults[f.key]).map(f => f.flag + ' ' + draft[f.key]);
  $('flags').textContent = ['sudo', settings.applyCommand, '--reset'].concat(flags).join(' ');
  // The sample plane screen only exists when the app has one and its fonts loaded.
  $('views').hidden = !settings.canSample;
  if (!settings.canSample && view === 'sample') setView('live');
  showWhat();
}

function setDraft(colors) { draft = Object.assign({}, colors); refresh(true); }
$('startup').onclick = () => settings && setDraft(settings.colors);
$('defaults').onclick = () => settings && setDraft(settings.defaults);

// ---- Command-line options ----
$('showCli').onclick = (e) => {
  $('cli').hidden = !$('cli').hidden;
  e.currentTarget.textContent = $('cli').hidden ? 'Show command-line options' : 'Hide command-line options';
};
$('copy').onclick = async () => {
  try { await navigator.clipboard.writeText($('flags').textContent); message('Copied'); }
  catch (e) {   // Clipboard needs https on most browsers; select the text instead.
    $('cli').hidden = false;
    const range = document.createRange(); range.selectNodeContents($('flags'));
    const sel = getSelection(); sel.removeAllRanges(); sel.addRange(range);
    message('Selected; press Ctrl+C or Cmd+C to copy');
  }
};

// ---- Load the colors the display uses ----
async function poll() {
  try {
    const res = await fetch('settings', { cache: 'no-store' });
    if (res.ok) {
      const s = await res.json();
      const wasDirty = isDirty();
      settings = s;
      if (!rows[s.fields[0].key]) buildRows(s.fields);
      if (!draft || !wasDirty) setDraft(s.colors); else refresh();
    }
  } catch (e) { }
  setTimeout(poll, settings ? 3000 : 1000);
}
poll();
frameLoop();
</script>
</body>
</html>
)HTML";

static bool sendAll(int fd, const char *data, size_t len) {
    while (len > 0) {
        ssize_t n = send(fd, data, len, MSG_NOSIGNAL);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) return false;
        data += n;
        len -= static_cast<size_t>(n);
    }
    return true;
}

static void respond(int fd, const char *status, const char *type, const std::string &body) {
    std::string head = std::string("HTTP/1.1 ") + status + "\r\n"
        "Content-Type: " + type + "\r\n"
        "Content-Length: " + std::to_string(body.size()) + "\r\n"
        "Cache-Control: no-store\r\n"
        "Connection: close\r\n\r\n";
    if (sendAll(fd, head.data(), head.size())) sendAll(fd, body.data(), body.size());
}

static double secondsNow() {
    using namespace std::chrono;
    return duration<double>(steady_clock::now().time_since_epoch()).count();
}

static std::string jsonString(const std::string &text) {
    std::string out = "\"";
    for (unsigned char ch : text) {
        if (ch == '"' || ch == '\\') { out += '\\'; out += static_cast<char>(ch); }
        else if (ch < 0x20) { char buf[8]; snprintf(buf, sizeof(buf), "\\u%04x", ch); out += buf; }
        else out += static_cast<char>(ch);
    }
    return out + "\"";
}

static std::string colorsJson(const Colors &c) {
    int n;
    const ColorField *fields = colorFields(n);
    std::string j = "{";
    for (int i = 0; i < n; ++i)
        j += std::string(i ? "," : "") + "\"" + fields[i].key + "\":\"" + toHex(c.*(fields[i].member)) + "\"";
    return j + "}";
}

static std::string settingsJson(const WebContext &ctx) {
    int n;
    const ColorField *fields = colorFields(n);
    std::string j = "{\"fields\":[";
    for (int i = 0; i < n; ++i)
        j += std::string(i ? "," : "") + "{\"key\":\"" + fields[i].key + "\",\"flag\":\"" + fields[i].flag +
             "\",\"description\":\"" + fields[i].description + "\"}";
    j += "],\"colors\":" + colorsJson(ctx.colors);
    j += ",\"defaults\":" + colorsJson(Colors());
    j += std::string(",\"canSample\":") + (ctx.canSample ? "true" : "false");
    j += ",\"sshCommand\":" + jsonString(ctx.sshCommand);
    j += ",\"applyCommand\":" + jsonString(ctx.applyCommand);
    return j + "}";
}

static std::string frameBytes(FrameStore &store) {
    std::lock_guard<std::mutex> g(store.lock);
    std::string out;
    out.reserve(4 + store.pixels.size());
    out.push_back(static_cast<char>(store.width & 0xff));
    out.push_back(static_cast<char>(store.width >> 8));
    out.push_back(static_cast<char>(store.height & 0xff));
    out.push_back(static_cast<char>(store.height >> 8));
    out.append(reinterpret_cast<const char *>(store.pixels.data()), store.pixels.size());
    return out;
}

static std::string layerBytes(FrameStore &store) {
    int n;
    const ColorField *fields = colorFields(n);
    std::lock_guard<std::mutex> g(store.lock);
    std::string out;
    out.reserve(4 + n * 3 + store.roles.size());
    out.push_back(static_cast<char>(store.width & 0xff));
    out.push_back(static_cast<char>(store.width >> 8));
    out.push_back(static_cast<char>(store.height & 0xff));
    out.push_back(static_cast<char>(store.height >> 8));
    for (int i = 0; i < n; ++i) {
        const Rgb &c = store.colors.*(fields[i].member);
        out.push_back(static_cast<char>(c.r));
        out.push_back(static_cast<char>(c.g));
        out.push_back(static_cast<char>(c.b));
    }
    out.append(reinterpret_cast<const char *>(store.roles.data()), store.roles.size());
    return out;
}

static void handle(int fd, WebContext &ctx) {
    // Only the request line matters; read until the end of the headers or a small limit.
    std::string req;
    char buf[1024];
    while (req.size() < 8192 && req.find("\r\n\r\n") == std::string::npos) {
        ssize_t n = recv(fd, buf, sizeof(buf), 0);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) break;
        req.append(buf, static_cast<size_t>(n));
    }
    size_t sp1 = req.find(' ');
    size_t sp2 = sp1 == std::string::npos ? sp1 : req.find(' ', sp1 + 1);
    if (sp2 == std::string::npos) return;
    std::string method = req.substr(0, sp1);
    std::string path = req.substr(sp1 + 1, sp2 - sp1 - 1);
    std::string query;
    size_t q = path.find('?');
    if (q != std::string::npos) { query = path.substr(q + 1); path.resize(q); }

    if (method != "GET") {
        respond(fd, "405 Method Not Allowed", "text/plain", "The preview is view only\n");
    } else if (path == "/" || path == "/index.html") {
        respond(fd, "200 OK", "text/html; charset=utf-8", std::string(kPage, sizeof(kPage) - 1));
    } else if (path == "/frame") {
        respond(fd, "200 OK", "application/octet-stream", frameBytes(ctx.frames));
    } else if (path == "/layers") {
        bool sample = query == "view=sample";
        if (sample) ctx.sampleWantedUntil = secondsNow() + 3;   // Keep drawing samples while someone watches
        respond(fd, "200 OK", "application/octet-stream", layerBytes(sample ? ctx.sampleFrames : ctx.frames));
    } else if (path == "/settings") {
        respond(fd, "200 OK", "application/json", settingsJson(ctx));
    } else {
        respond(fd, "404 Not Found", "text/plain", "Not found\n");
    }
}

bool runWebServer(int port, WebContext ctx) {
    int server = socket(AF_INET6, SOCK_STREAM, 0);   // IPv6 socket also takes IPv4
    bool v6 = server >= 0;
    if (!v6) server = socket(AF_INET, SOCK_STREAM, 0);
    if (server < 0) {
        std::cerr << "Preview server: socket failed: " << strerror(errno) << std::endl;
        return false;
    }
    int on = 1, off = 0;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));
    int rc;
    if (v6) {
        setsockopt(server, IPPROTO_IPV6, IPV6_V6ONLY, &off, sizeof(off));
        sockaddr_in6 addr{};
        addr.sin6_family = AF_INET6;
        addr.sin6_addr = in6addr_any;
        addr.sin6_port = htons(static_cast<uint16_t>(port));
        rc = bind(server, reinterpret_cast<sockaddr *>(&addr), sizeof(addr));
    } else {
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_ANY);
        addr.sin_port = htons(static_cast<uint16_t>(port));
        rc = bind(server, reinterpret_cast<sockaddr *>(&addr), sizeof(addr));
    }
    if (rc < 0 || listen(server, 16) < 0) {
        std::cerr << "Preview server: can't listen on port " << port << ": " << strerror(errno) << std::endl;
        close(server);
        return false;
    }
    std::cerr << "Preview page at http://<this-pi>:" << port << "/" << std::endl;

    while (ctx.running) {
        pollfd p{server, POLLIN, 0};
        if (poll(&p, 1, 250) <= 0) continue;   // Wake up regularly to notice shutdown
        int client = accept(server, nullptr, nullptr);
        if (client < 0) continue;
        // A slow or stuck browser must not hold up everyone else.
        timeval tv{2, 0};
        setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
        setsockopt(client, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
        handle(client, ctx);
        close(client);
    }
    close(server);
    return true;
}

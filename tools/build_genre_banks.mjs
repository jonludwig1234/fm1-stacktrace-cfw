#!/usr/bin/env node
/**
 * Compiles all 5 curated 32-slot / Multi-Sample Keygroup .fm1bank files directly
 * through the live Web Workstation in headless Chrome (via real pointer clicks),
 * saves them to demos/banks/, and captures screenshots of the drawer UI.
 */
import { spawn } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';

const ROOT = path.resolve(import.meta.dirname, '..');
const OUT_DIR = path.join(ROOT, 'demos', 'banks');
const SHOT_DIR = '/tmp/hwbank_qa_shots';
fs.mkdirSync(OUT_DIR, { recursive: true });
fs.mkdirSync(SHOT_DIR, { recursive: true });

const PORT = 18945 + Math.floor(Math.random() * 200);
const srv = spawn('python3', ['-m', 'http.server', String(PORT), '--directory', path.join(ROOT, 'docs')], {
  stdio: ['ignore', 'ignore', 'ignore']
});

const CHROME_PORT = 9422 + Math.floor(Math.random() * 300);
const chrome = spawn('google-chrome', [
  '--headless=new', '--disable-gpu', '--no-sandbox',
  '--autoplay-policy=no-user-gesture-required',
  `--remote-debugging-port=${CHROME_PORT}`,
  'about:blank'
], { stdio: ['ignore', 'pipe', 'pipe'] });

async function waitDevTools(port) {
  for (let i = 0; i < 60; i++) {
    try {
      const r = await fetch(`http://127.0.0.1:${port}/json/list`);
      const list = await r.json();
      const page = list.find(t => t.type === 'page');
      if (page?.webSocketDebuggerUrl) return page.webSocketDebuggerUrl;
    } catch {}
    await new Promise(r => setTimeout(r, 150));
  }
  throw new Error('Chrome DevTools timeout');
}

class CDP {
  constructor(url) {
    this.ws = new WebSocket(url);
    this.id = 0;
    this.pending = new Map();
    this.ready = new Promise((res, rej) => { this.ws.onopen = res; this.ws.onerror = rej; });
    this.ws.onmessage = (ev) => {
      const m = JSON.parse(ev.data);
      if (m.id && this.pending.has(m.id)) {
        const { res, rej } = this.pending.get(m.id);
        this.pending.delete(m.id);
        if (m.error) rej(new Error(m.error.message));
        else res(m.result);
      }
    };
  }
  send(method, params = {}) {
    const id = ++this.id;
    return new Promise((res, rej) => {
      this.pending.set(id, { res, rej });
      this.ws.send(JSON.stringify({ id, method, params }));
    });
  }
  async eval(expression) {
    const r = await this.send('Runtime.evaluate', { expression, returnByValue: true, awaitPromise: true });
    if (r.exceptionDetails) throw new Error(r.exceptionDetails.text || JSON.stringify(r.exceptionDetails));
    return r.result?.value;
  }
  async clickSelector(sel) {
    const pos = await this.eval(`(() => {
      const el = document.querySelector(${JSON.stringify(sel)});
      if (!el) return null;
      el.scrollIntoView({ block: 'center', inline: 'center' });
      const b = el.getBoundingClientRect();
      return { x: b.left + b.width / 2, y: b.top + b.height / 2 };
    })()`);
    if (!pos) throw new Error('Selector not found: ' + sel);
    await this.send('Input.dispatchMouseEvent', { type: 'mousePressed', x: pos.x, y: pos.y, button: 'left', clickCount: 1 });
    await this.send('Input.dispatchMouseEvent', { type: 'mouseReleased', x: pos.x, y: pos.y, button: 'left', clickCount: 1 });
  }
  async screenshot(filePath) {
    const { data } = await this.send('Page.captureScreenshot', { format: 'png' });
    fs.writeFileSync(filePath, Buffer.from(data, 'base64'));
  }
  close() { this.ws.close(); }
}

const PACKS = [
  { btn: '#hwPackMaster', file: 'complete_30in1_studio.fm1bank' },
  { btn: '#hwPackCinema', file: 'cinema_keygroups.fm1bank' },
  { btn: '#hwPackJazz',   file: 'jazz_combo_keygroups.fm1bank' },
  { btn: '#hwPackBand',   file: 'rock_metal_keygroups.fm1bank' },
  { btn: '#hwPackHiphop', file: 'hiphop_crate_keygroups.fm1bank' },
];

(async () => {
  let cdp;
  try {
    const wsUrl = await waitDevTools(CHROME_PORT);
    cdp = new CDP(wsUrl);
    await cdp.ready;
    await cdp.send('Page.enable');
    await cdp.send('Runtime.enable');
    await cdp.send('Emulation.setDeviceMetricsOverride', { width: 1440, height: 960, deviceScaleFactor: 1, mobile: false });
    await cdp.send('Page.navigate', { url: `http://127.0.0.1:${PORT}/index.html` });
    await new Promise(r => setTimeout(r, 1500));

    // Open FM-1 K250 BANK drawer via real pointer click
    await cdp.clickSelector('[data-drawer="hwbank"]');
    await new Promise(r => setTimeout(r, 250));

    for (const pk of PACKS) {
      await cdp.clickSelector(pk.btn);
      await new Promise(r => setTimeout(r, 150));
      const res = await cdp.eval(`(async () => {
        const img = await compileFm1K250Bank();
        return {
          len: img.length,
          slots: hwBankState.slots.length,
          b64: btoa(Array.from(img, b => String.fromCharCode(b)).join(''))
        };
      })()`);
      const buf = Buffer.from(res.b64, 'base64');
      fs.writeFileSync(path.join(OUT_DIR, pk.file), buf);
      console.log(`Built ${pk.file}: ${res.slots} slots | ${res.len} bytes (${(res.len / 1024).toFixed(1)} KiB)`);
    }

    // Test "+ Keygroup (3x)" real button click and inspect drawer layout on Desktop + Mobile
    await cdp.clickSelector('#hwPackCinema');
    await new Promise(r => setTimeout(r, 150));
    await cdp.screenshot(path.join(SHOT_DIR, 'hwbank_cinema_desktop.png'));

    await cdp.clickSelector('#hwPackHiphop');
    await new Promise(r => setTimeout(r, 120));
    const beforeSlots = await cdp.eval('hwBankState.slots.length');
    await cdp.clickSelector('#hwAddKgBtn');
    await new Promise(r => setTimeout(r, 150));
    const afterSlots = await cdp.eval('hwBankState.slots.length');
    console.log(`Clicked + Keygroup (3x): slots ${beforeSlots} -> ${afterSlots}`);

    await cdp.clickSelector('#hwPackMaster');
    await new Promise(r => setTimeout(r, 120));
    await cdp.screenshot(path.join(SHOT_DIR, 'hwbank_master30_desktop.png'));

    await cdp.send('Emulation.setDeviceMetricsOverride', { width: 390, height: 844, deviceScaleFactor: 2, mobile: true });
    await new Promise(r => setTimeout(r, 200));
    await cdp.screenshot(path.join(SHOT_DIR, 'hwbank_master30_mobile.png'));

  } finally {
    if (cdp) cdp.close();
    chrome.kill('SIGKILL');
    srv.kill('SIGKILL');
  }
})();

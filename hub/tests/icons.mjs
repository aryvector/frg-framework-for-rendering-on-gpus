// The app icon (E1, "F + lit triangle") as PNGs and icon.ico, drawn by Edge from the two SVG drawings.
//   node icons.mjs <e1-f-triangle.svg> <e1-f-triangle-16.svg> <icons folder>
// The 16 px frame comes from its own pixel drawing; 24 px and up from the big one. Then icon.ico is read back:
// every frame's size, and its PNG the same bytes as the one drawn.
import fs from 'node:fs';
import path from 'node:path';
import { chromium } from 'playwright-core';

const [BIG, SMALL, OUT] = process.argv.slice(2);
if (!BIG || !SMALL || !OUT) { console.error('usage: node icons.mjs <big.svg> <16.svg> <icons folder>'); process.exit(2); }
const ICO_SIZES = [16, 24, 32, 48, 256];

const browser = await chromium.launch({ channel: 'msedge', headless: true });
const page = await browser.newPage({ deviceScaleFactor: 1 });
async function draw(svgFile, size) {
  const svg = fs.readFileSync(svgFile, 'utf8');
  await page.setViewportSize({ width: size, height: size });
  await page.setContent('<html><body style="margin:0"><img id="i" width="' + size + '" height="' + size +
    '" style="display:block" src="data:image/svg+xml;base64,' + Buffer.from(svg).toString('base64') + '"></body></html>');
  await page.locator('#i').evaluate((i) => i.decode());
  return page.locator('#i').screenshot({ type: 'png', omitBackground: true });
}
const png = {};
for (const s of [16, 24, 32, 48, 128, 256, 512]) png[s] = await draw(s === 16 ? SMALL : BIG, s);
await browser.close();

fs.mkdirSync(OUT, { recursive: true });
fs.writeFileSync(path.join(OUT, '32x32.png'), png[32]);
fs.writeFileSync(path.join(OUT, '128x128.png'), png[128]);
fs.writeFileSync(path.join(OUT, '128x128@2x.png'), png[256]);
fs.writeFileSync(path.join(OUT, 'icon.png'), png[512]);

// icon.ico: a 6-byte header, a 16-byte entry per frame, then each frame as a whole PNG (Windows Vista and later read them).
const head = Buffer.alloc(6 + 16 * ICO_SIZES.length);
head.writeUInt16LE(0, 0); head.writeUInt16LE(1, 2); head.writeUInt16LE(ICO_SIZES.length, 4);
let at = head.length;
ICO_SIZES.forEach((s, i) => {
  const e = 6 + 16 * i, b = png[s];
  head.writeUInt8(s >= 256 ? 0 : s, e); head.writeUInt8(s >= 256 ? 0 : s, e + 1);   // 0 means 256
  head.writeUInt8(0, e + 2); head.writeUInt8(0, e + 3);
  head.writeUInt16LE(1, e + 4); head.writeUInt16LE(32, e + 6);
  head.writeUInt32LE(b.length, e + 8); head.writeUInt32LE(at, e + 12);
  at += b.length;
});
const ico = Buffer.concat([head, ...ICO_SIZES.map((s) => png[s])]);
fs.writeFileSync(path.join(OUT, 'icon.ico'), ico);

// read it back
const back = fs.readFileSync(path.join(OUT, 'icon.ico'));
let bad = 0;
const n = back.readUInt16LE(4);
console.log('icon.ico: type ' + back.readUInt16LE(2) + ', ' + n + ' frames, ' + back.length + ' bytes');
for (let i = 0; i < n; i++) {
  const e = 6 + 16 * i, len = back.readUInt32LE(e + 8), off = back.readUInt32LE(e + 12);
  const w = back.readUInt8(e) || 256, h = back.readUInt8(e + 1) || 256;
  const frame = back.subarray(off, off + len);
  const pngW = frame.readUInt32BE(16), pngH = frame.readUInt32BE(20);   // the PNG's IHDR
  const want = ICO_SIZES[i], same = frame.equals(png[want]);
  const ok = w === want && h === want && pngW === want && pngH === want && same && frame.readUInt32BE(0) === 0x89504e47;
  if (!ok) bad++;
  console.log('  frame ' + i + ': entry ' + w + 'x' + h + ', PNG ' + pngW + 'x' + pngH + ', ' + len + ' bytes, ' +
    (want === 16 ? 'from the 16 px drawing' : 'from the big drawing') + (same ? ', same bytes as drawn' : ', NOT the bytes drawn') + (ok ? '' : '  <- WRONG'));
}
for (const f of ['32x32.png', '128x128.png', '128x128@2x.png', 'icon.png']) {
  const b = fs.readFileSync(path.join(OUT, f));
  console.log('  ' + f + ': ' + b.readUInt32BE(16) + 'x' + b.readUInt32BE(20));
}
console.log(bad ? bad + ' frames wrong' : 'all frames right');
process.exit(bad ? 1 : 0);

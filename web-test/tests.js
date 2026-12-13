// Automated tests for web/index.html (spec AC-1, 2, 3, 5, 6, 7, 8, 9, 10, 12 and AC-13 timings).
// Runs in a desktop browser, served by web-test/mock_server.py. No third-party code (spec C3).
// The page under test runs in an iframe from the same origin; tests use window.KeychainApp
// and the page's own DOM.
'use strict';

var TESTS = [];
var results = [];
window.__results = results;
window.__artifacts = {};
window.__done = false;
var ctx = { win: null, doc: null, App: null, errors: [] };

function test(ac, name, fn) { TESTS.push({ ac: ac, name: name, fn: fn }); }
function sleep(ms) { return new Promise(function (r) { setTimeout(r, ms); }); }
async function waitFor(pred, timeoutMs, stepMs) {
  var end = performance.now() + (timeoutMs || 5000);
  while (performance.now() < end) { var v = pred(); if (v) return v; await sleep(stepMs || 20); }
  throw new Error('timed out waiting for condition');
}
function assert(cond, msg) { if (!cond) throw new Error(msg); }

// ------------------------------------------------------------------ page + fixtures
async function loadApp() {
  var frame = document.getElementById('app');
  await new Promise(function (resolve) { frame.onload = resolve; frame.src = '/?t=' + Date.now(); });
  ctx.win = frame.contentWindow; ctx.doc = frame.contentDocument; ctx.App = ctx.win.KeychainApp;
  ctx.errors = [];
  ctx.win.addEventListener('error', function (e) { ctx.errors.push(String(e.message)); });
  ctx.win.addEventListener('unhandledrejection', function (e) { ctx.errors.push(String(e.reason)); });
  await ctx.App.browserAppliesExif();
}
async function fixtureBlob(path) {
  var r = await fetch('/web-test/fixtures/' + path, { cache: 'no-store' });
  assert(r.ok, 'missing fixture ' + path);
  return r.blob();
}
async function loadFixture(path) { await ctx.App.loadImageFromBlob(await fixtureBlob(path)); }
async function photoList() {
  var r = await fetch('/web-test/fixtures/photos/photos.json', { cache: 'no-store' });
  return (await r.json()).map(function (f) { return 'photos/' + f; });
}
function D() { return ctx.App.derive(ctx.App.config); }
function previewData() { return ctx.doc.getElementById('preview').getContext('2d').getImageData(0, 0, 240, 240).data; }
function $(id) { return ctx.doc.getElementById(id); }
function statusState() { return $('status').getAttribute('data-state'); }
function statusText() { return $('statusText').textContent; }
function S(key) { return ctx.App.strings[key]; }
async function mock(path, body) {
  var r = await fetch('/__mock/' + path, { method: body === undefined ? 'GET' : 'POST', body: body === undefined ? undefined : JSON.stringify(body) });
  return path === 'last-body' ? new Uint8Array(await r.arrayBuffer()) : r.json().catch(function () { return null; });
}
function bytesEqual(a, b) {
  if (a.length !== b.length) return false;
  for (var i = 0; i < a.length; i++) if (a[i] !== b[i]) return false;
  return true;
}
function countMismatch(a, b) { var n = 0; for (var i = 0; i < a.length; i += 4) if (a[i] !== b[i] || a[i + 1] !== b[i + 1] || a[i + 2] !== b[i + 2]) n++; return n; }
function fractionOf(data, rgb, x0, y0, x1, y1) {
  var hit = 0, all = 0;
  for (var y = y0; y < y1; y++) for (var x = x0; x < x1; x++) {
    var o = (y * 240 + x) * 4; all++;
    if (data[o] === rgb[0] && data[o + 1] === rgb[1] && data[o + 2] === rgb[2]) hit++;
  }
  return hit / all;
}
function rgbOf(role) { return ctx.App.config.palette.filter(function (p) { return p.role === role; })[0].rgb; }
function countRole(data, role) { return Math.round(fractionOf(data, rgbOf(role), 0, 0, 240, 240) * 57600); }
function toB64(u8) { var s = ''; for (var i = 0; i < u8.length; i += 0x8000) s += String.fromCharCode.apply(null, u8.subarray(i, i + 0x8000)); return btoa(s); }
async function blobBytes(b) { return new Uint8Array(await b.arrayBuffer()); }
async function decodePng(blob) {
  var bmp = await createImageBitmap(blob);
  var c = document.getElementById('scratch'), g = c.getContext('2d');
  g.clearRect(0, 0, 240, 240); g.drawImage(bmp, 0, 0);
  return g.getImageData(0, 0, 240, 240).data;
}
function pct(x) { return (100 * x).toFixed(2) + ' %'; }

// ================================================================== AC-1 / AC-2 / AC-10
test('AC-1', 'Pack round-trip on every acceptance image (G4 bytes, 0 mismatched pixels)', async function () {
  await loadApp();
  var images = (await photoList()).concat(['test-card.png']), lines = [];
  for (var i = 0; i < images.length; i++) {
    await loadFixture(images[i]);
    var d = D(), buf = ctx.App.state.buffer, dl = await blobBytes(ctx.App.binBlob());
    assert(buf.length === d.frameBytes && d.frameBytes === 28800, images[i] + ': buffer is ' + buf.length + ' bytes');
    assert(bytesEqual(buf, dl), images[i] + ': download differs from buffer');
    var shown = ctx.App.indicesToImageData(ctx.App.unpack(dl, d), d).data, mism = countMismatch(shown, previewData());
    assert(mism === 0, images[i] + ': ' + mism + ' mismatched pixels');
    lines.push(images[i].replace('photos/', '') + ': ' + buf.length + ' B, ' + mism + '/57600 mismatched');
    if (images[i].indexOf('photos/') === 0) {
      var png = await ctx.App.pngBlob();
      window.__artifacts[images[i].slice(7).replace('.jpg', '')] = { bin: toB64(buf), png: toB64(await blobBytes(png)) };
    }
  }
  return lines.join('\n');
});

test('AC-1', 'Round-trip holds for every rotation and both nibble orders (US-6)', async function () {
  await loadApp(); await loadFixture('photos/face.jpg');
  var cfg = ctx.App.config.panel, base = previewData().slice(), baseBuf = ctx.App.state.buffer.slice(), lines = [];
  try {
    [[90, 'firstPixelHigh'], [180, 'firstPixelHigh'], [270, 'firstPixelHigh'], [0, 'firstPixelLow']].forEach(function (v) {
      cfg.rotation = v[0]; cfg.nibbleOrder = v[1]; ctx.App.render();
      var d = D(), buf = ctx.App.state.buffer;
      var mism = countMismatch(ctx.App.indicesToImageData(ctx.App.unpack(buf, d), d).data, previewData());
      var same = countMismatch(base, previewData());
      assert(mism === 0 && same === 0, 'rotation ' + v[0] + ' / ' + v[1] + ': ' + mism + ' round-trip, ' + same + ' preview changes');
      assert(!bytesEqual(buf, baseBuf), 'rotation ' + v[0] + ' / ' + v[1] + ' did not change the packed bytes');
      lines.push('rotation ' + v[0] + ', ' + v[1] + ': 0 mismatched, preview unchanged, bytes differ');
    });
  } finally { cfg.rotation = 0; cfg.nibbleOrder = 'firstPixelHigh'; ctx.App.render(); }
  return lines.join('\n');
});

test('AC-2', 'Palette purity: every preview pixel is one of the six G5 colours', async function () {
  await loadApp();
  var pal = ctx.App.config.palette.map(function (p) { return p.rgb.join(','); });
  var images = (await photoList()).concat(['test-card.png', 'grey-128.png', 'red-blue-1000x500.png', 'quadrants-1000x1000.png', 'exif-orientation-6.jpg']), lines = [];
  for (var i = 0; i < images.length; i++) {
    await loadFixture(images[i]);
    var data = previewData(), bad = 0, used = {};
    for (var o = 0; o < data.length; o += 4) {
      var k = data[o] + ',' + data[o + 1] + ',' + data[o + 2];
      if (pal.indexOf(k) < 0) bad++; else used[k] = 1;
    }
    assert(bad === 0, images[i] + ': ' + bad + ' pixels outside the palette');
    lines.push(images[i].replace('photos/', '') + ': 0 off-palette, ' + Object.keys(used).length + ' inks used');
  }
  return lines.join('\n');
});

test('AC-10', 'Downloads: .bin byte-identical to the buffer, PNG pixel-identical to the preview', async function () {
  await loadApp();
  var lines = [], list = ['photos/face.jpg', 'photos/dark.jpg', 'test-card.png'];
  for (var i = 0; i < list.length; i++) {
    await loadFixture(list[i]);
    var bin = await blobBytes(ctx.App.binBlob());
    assert(bytesEqual(bin, ctx.App.state.buffer), list[i] + ': .bin differs');
    var png = await decodePng(await ctx.App.pngBlob()), mism = countMismatch(png, previewData());
    assert(mism === 0, list[i] + ': PNG differs in ' + mism + ' pixels');
    lines.push(list[i].replace('photos/', '') + ': .bin ' + bin.length + ' B identical; PNG 0/57600 pixels differ');
  }
  return lines.join('\n') + '\n(blobs are the exact objects the download buttons save)';
});

// ================================================================== AC-3
test('AC-3', 'Known pattern: six-bar test card packs to the hand-computed bytes; one code change moves only its bar', async function () {
  await loadApp(); await loadFixture('test-card.png');
  // Hand-computed from the config table: bars of 40 px in config order (black, white, yellow,
  // red, blue, green) with codes 0, 1, 2, 3, 5, 6. 40 px = 20 bytes; each byte holds two equal
  // pixels, so the byte is code*0x11. Every one of the 240 rows is identical.
  var EXPECTED_ROW_HEX = '00'.repeat(20) + '11'.repeat(20) + '22'.repeat(20) + '33'.repeat(20) + '55'.repeat(20) + '66'.repeat(20);
  var expected = new Uint8Array(28800);
  for (var y = 0; y < 240; y++) for (var b = 0; b < 120; b++) expected[y * 120 + b] = parseInt(EXPECTED_ROW_HEX.substr(b * 2, 2), 16);
  var before = ctx.App.state.buffer.slice(), diff = 0;
  for (var i = 0; i < 28800; i++) if (before[i] !== expected[i]) diff++;
  assert(diff === 0, diff + ' bytes differ from the expected sequence');
  var green = ctx.App.config.palette[5];
  assert(green.role === 'green' && green.code === 6, 'config order changed; update the expected row');
  green.code = 4;  // code 4 is unused by the panel, so it is free for the test
  try {
    ctx.App.render();
    var after = ctx.App.state.buffer, changed = 0, outside = 0, wrong = 0;
    for (i = 0; i < 28800; i++) {
      if (after[i] === before[i]) continue;
      changed++;
      var col = i % 120;
      if (col < 100) outside++; else if (after[i] !== 0x44) wrong++;
    }
    assert(changed === 4800 && outside === 0 && wrong === 0, 'changed ' + changed + ', outside green bar ' + outside + ', wrong value ' + wrong);
  } finally { green.code = 6; ctx.App.render(); }
  return '28800/28800 bytes match the hand-computed row (00x20 11x20 22x20 33x20 55x20 66x20, x240 rows).\n' +
         'Green code 6 -> 4: 4800 bytes changed (all in bytes 100-119 of each row, all now 0x44), 0 elsewhere.';
});

// ================================================================== AC-5
test('AC-5', 'Crop: left/right squares of a red|blue image; 2x zoom on four quadrants', async function () {
  await loadApp(); await loadFixture('red-blue-1000x500.png');
  ctx.App.setCrop({ zoom: 1, cx: 0, cy: 250 });
  var left = fractionOf(previewData(), rgbOf('red'), 0, 0, 240, 240);
  ctx.App.setCrop({ zoom: 1, cx: 1e9, cy: 250 });
  var right = fractionOf(previewData(), rgbOf('blue'), 0, 0, 240, 240);
  assert(left >= 0.95 && right >= 0.95, 'left red ' + pct(left) + ', right blue ' + pct(right));
  await loadFixture('quadrants-1000x1000.png');
  ctx.App.setCrop({ zoom: 2, cx: 500, cy: 500 });
  var d = previewData(), q = {
    'top-left red': fractionOf(d, rgbOf('red'), 0, 0, 120, 120),
    'top-right green': fractionOf(d, rgbOf('green'), 120, 0, 240, 120),
    'bottom-left blue': fractionOf(d, rgbOf('blue'), 0, 120, 120, 240),
    'bottom-right yellow': fractionOf(d, rgbOf('yellow'), 120, 120, 240, 240)
  };
  var side = ctx.App.cropSide();
  for (var k in q) assert(q[k] >= 0.95, k + ' only ' + pct(q[k]));
  return 'Left-most square: ' + pct(left) + ' palette red. Right-most: ' + pct(right) + ' palette blue.\n' +
    '2x zoom (crop ' + side + ' px around 500,500): ' + Object.keys(q).map(function (k) { return k + ' ' + pct(q[k]); }).join(', ') +
    ' (each 120x120 quadrant, so the four colours meet at the centre).';
});

test('US-2', 'Gestures: one-finger drag pans, two-finger pinch zooms', async function () {
  await loadApp(); await loadFixture('photos/face.jpg');
  var box = $('cropBox'), r = box.getBoundingClientRect(), W = ctx.win.PointerEvent;
  function fire(type, id, x, y) { box.dispatchEvent(new W(type, { pointerId: id, clientX: r.left + x, clientY: r.top + y, bubbles: true, cancelable: true, pointerType: 'touch' })); }
  ctx.App.setCrop({ zoom: 2, cx: ctx.App.state.src.w / 2, cy: ctx.App.state.src.h / 2 });
  var c0 = Object.assign({}, ctx.App.state.crop);
  fire('pointerdown', 1, 200, 200); fire('pointermove', 1, 150, 180); fire('pointerup', 1, 150, 180);
  var c1 = Object.assign({}, ctx.App.state.crop);
  assert(c1.cx > c0.cx && c1.cy > c0.cy && c1.zoom === c0.zoom, 'drag did not pan: ' + JSON.stringify([c0, c1]));
  fire('pointerdown', 1, 150, 200); fire('pointerdown', 2, 250, 200);
  fire('pointermove', 1, 100, 200); fire('pointermove', 2, 300, 200);
  fire('pointerup', 1, 100, 200); fire('pointerup', 2, 300, 200);
  var c2 = ctx.App.state.crop;
  assert(Math.abs(c2.zoom / c1.zoom - 2) < 0.05, 'pinch zoom factor ' + (c2.zoom / c1.zoom));
  await waitFor(function () { return ctx.App.state.renderCount > 0; });
  return 'Drag 50 px left / 20 px up moved the crop centre by (' + (c1.cx - c0.cx).toFixed(1) + ', ' + (c1.cy - c0.cy).toFixed(1) +
    ') image px. Pinch from 100 px to 200 px apart: zoom ' + c1.zoom.toFixed(2) + ' -> ' + c2.zoom.toFixed(2) + '.';
});

// ================================================================== AC-6
test('AC-6', 'EXIF orientation 6 portrait JPEG previews upright', async function () {
  await loadApp();
  var blob = await fixtureBlob('exif-orientation-6.jpg');
  var orient = await ctx.App.readExifOrientation(blob), applied = await ctx.App.browserAppliesExif();
  await ctx.App.loadImageFromBlob(blob);
  var s = ctx.App.state.src, d = previewData();
  var top = fractionOf(d, rgbOf('red'), 0, 0, 240, 100), bottom = fractionOf(d, rgbOf('blue'), 0, 140, 240, 240);
  assert(orient === 6, 'EXIF reader found orientation ' + orient);
  assert(s.w === 480 && s.h === 640, 'decoded as ' + s.w + 'x' + s.h);
  assert(top >= 0.9 && bottom >= 0.9, 'top red ' + pct(top) + ', bottom blue ' + pct(bottom));
  return 'File stored 640x480 (left red | right blue), EXIF orientation ' + orient + '. Decoded upright as ' + s.w + 'x' + s.h +
    ' (browser applies EXIF itself: ' + applied + '). Preview top 100 rows ' + pct(top) + ' red, bottom 100 rows ' + pct(bottom) + ' blue.';
});

// ================================================================== AC-12
test('AC-12', '(a) neutral sliders give the same bytes as adjustments disabled', async function () {
  await loadApp();
  var list = await photoList(), lines = [];
  for (var i = 0; i < list.length; i++) {
    await loadFixture(list[i]);
    ctx.App.setAdjust(0, 0); var a = ctx.App.state.buffer.slice();
    ctx.App.setAdjustEnabled(false); var b = ctx.App.state.buffer.slice(); ctx.App.setAdjustEnabled(true);
    assert(bytesEqual(a, b), list[i] + ': buffers differ');
    lines.push(list[i].replace('photos/', '') + ': identical');
  }
  return lines.join(', ');
});

test('AC-12', '(b) mid-grey: brightness up never loses white, brightness down never loses black (5 steps each)', async function () {
  await loadApp(); await loadFixture('grey-128.png');
  var white = [], black = [], step = +$('brightness').step;
  for (var k = 0; k <= 5; k++) { ctx.App.setAdjust(k * step, 0); white.push(countRole(previewData(), 'white')); }
  for (k = 0; k <= 5; k++) { ctx.App.setAdjust(-k * step, 0); black.push(countRole(previewData(), 'black')); }
  ctx.App.setAdjust(0, 0);
  for (k = 1; k <= 5; k++) {
    assert(white[k] >= white[k - 1], 'white count fell at +' + k * step + ': ' + white.join(' '));
    assert(black[k] >= black[k - 1], 'black count fell at -' + k * step + ': ' + black.join(' '));
  }
  return 'Slider step ' + step + '. White pixels at 0..+' + 5 * step + ': ' + white.join(', ') +
    '\nBlack pixels at 0..-' + 5 * step + ': ' + black.join(', ');
});

test('AC-12', '(c) moving a slider updates the simulation without re-picking the photo', async function () {
  await loadApp(); await loadFixture('photos/face.jpg');
  var src = ctx.App.state.src, before = previewData().slice(), n0 = ctx.App.state.renderCount;
  var el = $('brightness'); el.value = 40; el.dispatchEvent(new ctx.win.Event('input', { bubbles: true }));
  await waitFor(function () { return ctx.App.state.renderCount > n0; }, 3000);
  var changed = countMismatch(before, previewData());
  var el2 = $('contrast'); el2.value = -30; el2.dispatchEvent(new ctx.win.Event('input', { bubbles: true }));
  await waitFor(function () { return ctx.App.state.renderCount > n0 + 1; }, 3000);
  assert(changed > 0 && ctx.App.state.src === src, 'changed ' + changed + ', same photo ' + (ctx.App.state.src === src));
  ctx.App.setAdjust(0, 0);
  return 'Brightness slider to +40: ' + changed + ' preview pixels changed; contrast slider also re-rendered; photo object unchanged (no re-pick).';
});

// ================================================================== AC-7 + AC-9
test('AC-7', 'Upload against the mock: "don\'t unplug" while pending, then success; body identical to AC-1 buffer', async function () {
  await loadApp(); await mock('reset', {}); await mock('set', { delay_s: 3 });
  await loadFixture('photos/face.jpg');
  var expected = ctx.App.state.buffer.slice(), samples = [], t0 = performance.now();
  $('send').click();
  while (statusState() !== 'success') {
    var st = statusState(), txt = statusText();
    samples.push(st);
    assert(st === 'sending' && /keep it plugged in/i.test(txt) && $('status').offsetHeight > 0, 'while pending: state ' + st + ' text "' + txt + '"');
    assert(performance.now() - t0 < 15000, 'no success after 15 s');
    await sleep(100);
  }
  var took = (performance.now() - t0) / 1000, log = await mock('log'), body = await mock('last-body');
  assert(log.length === 1, log.length + ' requests');
  var e = log[0];
  assert(e.path === '/upload' && !e.force && e.content_type === 'application/octet-stream' && e.length === 28800, JSON.stringify(e));
  assert(bytesEqual(body, expected), 'mock body differs from the page buffer');
  assert(statusText() === S('success'), 'success text: ' + statusText());
  var d = D(), mism = countMismatch(ctx.App.indicesToImageData(ctx.App.unpack(body, d), d).data, previewData());
  assert(mism === 0, 'sent body does not reproduce the preview: ' + mism);
  return 'Mock held 3 s; success after ' + took.toFixed(2) + ' s. ' + samples.length + ' samples while pending, all "' +
    S('sending') + '". One POST /upload, application/octet-stream, 28800 B, body byte-identical to the page buffer and unpacks to the preview with 0 mismatches.';
});

test('AC-7', '409 "too soon": page asks, then resends the identical body to ?force=1', async function () {
  // Continues from the previous test: the mock's last refresh just finished.
  assert(ctx.App && statusState() === 'success', 'previous AC-7 test must pass first');
  var expected = ctx.App.state.buffer.slice();
  $('send').click();
  await waitFor(function () { return statusState() === 'confirm'; }, 5000);
  var question = statusText(), log = await mock('log');
  assert(log.length === 2 && log[1].answer === 409 && !log[1].force, JSON.stringify(log[1]));
  assert(/updated \d+ seconds? ago/.test(question) && /Update anyway\?/.test(question), question);
  $('confirmYes').click();
  await waitFor(function () { return statusState() === 'success'; }, 15000);
  log = await mock('log'); var body = await mock('last-body');
  assert(log.length === 3 && log[2].force && log[2].query === 'force=1' && log[2].answer === 200, JSON.stringify(log[2]));
  assert(bytesEqual(body, expected) && log[2].sha256 === log[1].sha256 && log[1].sha256 === log[0].sha256, 'bodies differ');
  return 'Mock answered 409 "too_soon N"; page asked: "' + question + '". On "' + S('updateAnyway') +
    '" it sent POST /upload?force=1 with the identical body (same SHA-256 as the first upload), then showed success.';
});

test('AC-9', 'Offline: page has no external references; every request went to the mock origin', async function () {
  var html = await (await fetch('/', { cache: 'no-store' })).text();
  var ext = html.match(/https?:\/\/|<link\b|@import|\burl\(|\bsrc\s*=\s*["'](?!data:)/gi) || [];
  assert(ext.length === 0, 'external references in index.html: ' + ext.join(', '));
  var entries = ctx.win.performance.getEntriesByType('resource').map(function (e) { return e.name; });
  var foreign = entries.filter(function (u) { return u.indexOf(ctx.win.location.origin + '/') !== 0; });
  assert(foreign.length === 0, 'requests to other origins: ' + foreign.join(', '));
  return 'index.html: no http(s) URLs, <link>, @import, url() or non-data src. Resource log of the page during AC-7: ' + entries.length +
    ' requests, all to ' + ctx.win.location.origin + ' (' + entries.map(function (u) { return u.replace(ctx.win.location.origin, ''); }).join(', ') + ').';
});

// ================================================================== AC-8
var FAST = { refreshS: 27, minIntervalS: 180, takingLongerAfterS: 1, watchdogS: 2, watchdogMarginS: 1 };
async function failCase(label, setup, expectKey, timeoutMs) {
  await mock('reset', {});
  if (setup) await setup();
  var t0 = performance.now();
  $('send').click();
  await waitFor(function () { return statusState() === 'error'; }, timeoutMs || 10000, 50);
  var took = (performance.now() - t0) / 1000;
  assert(statusText() === S(expectKey), label + ': got "' + statusText() + '"');
  assert(!$('send').disabled, label + ': Send is still disabled');
  return label + ' -> "' + statusText() + '" after ' + took.toFixed(2) + ' s; Send enabled again.';
}

test('AC-8', 'Failure paths: unreachable, 400, 503, held past the watchdog, connection dropped; retry without reload', async function () {
  await loadApp(); await loadFixture('photos/sky-gradient.jpg');
  var lines = [], cfg = ctx.App.config, realPath = cfg.upload.path, realTiming = Object.assign({}, cfg.timing);
  try {
    // (a) unreachable: nothing listens on port 9.
    cfg.upload.path = 'http://127.0.0.1:9/upload';
    lines.push('(a) ' + await failCase('unreachable', null, 'unreachable', 20000));
    cfg.upload.path = realPath;
    // (b) 400 and 503.
    lines.push('(b) ' + await failCase('400', function () { return mock('set', { mode: 'status', status: 400 }); }, 'badSize'));
    lines.push('(b) ' + await failCase('503', function () { return mock('set', { mode: 'status', status: 503 }); }, 'busy'));
    // (c) held past "taking longer" and past G9 + margin, with timing scaled down: 1 s / 2 s + 1 s.
    Object.assign(cfg.timing, FAST);
    await mock('reset', {}); await mock('set', { mode: 'hold', hold_s: 10 });
    var t0 = performance.now(), seen = [];
    $('send').click();
    while (performance.now() - t0 < 4500) {
      seen.push([(performance.now() - t0) / 1000, statusState(), statusText()]);
      await sleep(50);
    }
    var bad = seen.filter(function (s) {
      var t = s[0];
      if (t < 0.9) return !(s[1] === 'sending' && s[2] === S('sending'));
      if (t > 1.15 && t < 2.85) return !(s[1] === 'slow' && s[2] === S('slow'));
      if (t > 3.3) return !(s[1] === 'error' && s[2] === S('restarted'));
      return false;
    });
    assert(bad.length === 0, '(c) wrong message at ' + bad.slice(0, 3).map(function (s) { return s[0].toFixed(2) + 's ' + s[1]; }).join('; '));
    function firstAt(st) { var f = seen.filter(function (s) { return s[1] === st; })[0]; return f ? f[0].toFixed(2) + ' s' : 'never'; }
    lines.push('(c) scaled timing (taking longer at 1 s, watchdog 2 s + 1 s margin), mock holding 10 s: "slow" from ' + firstAt('slow') +
      ', "restarted" from ' + firstAt('error') + '; ' + seen.length + ' samples all correct.');
    Object.assign(cfg.timing, realTiming);
    // (d) connection dropped after the body was received (simulates a G9 restart).
    lines.push('(d) ' + await failCase('dropped', function () { return mock('set', { mode: 'drop', drop_after_s: 1 }); }, 'restarted'));
    // Retry without reloading: the same page instance now succeeds.
    await mock('reset', {}); await mock('set', { delay_s: 1 });
    $('send').click();
    await waitFor(function () { return statusState() === 'success'; }, 10000);
    lines.push('Retry in the same page (no reload) -> "' + statusText() + '".');
    assert(ctx.errors.length === 0, 'page errors: ' + ctx.errors.join('; '));
    lines.push('Page errors during all cases: 0.');
  } finally { cfg.upload.path = realPath; Object.assign(cfg.timing, realTiming); await mock('reset', {}); }
  return lines.join('\n');
});

// ================================================================== runner
function row(t) {
  var tr = document.createElement('tr');
  tr.innerHTML = '<td></td><td></td><td class="run">running</td><td><pre></pre></td>';
  tr.children[0].textContent = t.ac; tr.children[1].textContent = t.name;
  document.getElementById('rows').appendChild(tr);
  return tr;
}
async function runAll() {
  results.length = 0; window.__done = false;
  document.getElementById('rows').innerHTML = '';
  for (var i = 0; i < TESTS.length; i++) {
    var t = TESTS[i], tr = row(t), t0 = performance.now(), res;
    try { res = { ac: t.ac, name: t.name, pass: true, evidence: String(await t.fn()) }; }
    catch (e) { res = { ac: t.ac, name: t.name, pass: false, evidence: String(e && e.stack || e) }; }
    res.seconds = +((performance.now() - t0) / 1000).toFixed(2);
    results.push(res);
    tr.children[2].className = res.pass ? 'pass' : 'fail';
    tr.children[2].textContent = res.pass ? 'pass' : 'FAIL';
    tr.children[3].firstChild.textContent = res.evidence;
  }
  var failed = results.filter(function (r) { return !r.pass; }).length;
  document.getElementById('summary').textContent = (results.length - failed) + ' passed, ' + failed + ' failed';
  window.__done = true;
}

// ================================================================== AC-13 timings
window.__bench = null;
async function runBench() {
  window.__bench = null;
  await loadApp(); await mock('reset', {});
  var input = $('file'), out = { photos: {} };
  async function pick(name) {
    var blob = await fixtureBlob('photos/' + name), dt = new ctx.win.DataTransfer();
    dt.items.add(new ctx.win.File([blob], name, { type: 'image/jpeg' }));
    var n0 = ctx.App.state.renderCount, t0 = performance.now();
    input.files = dt.files; input.dispatchEvent(new ctx.win.Event('change', { bubbles: true }));
    await waitFor(function () { return ctx.App.state.renderCount > n0; }, 60000, 5);
    return performance.now() - t0;
  }
  var names = await (await fetch('/web-test/fixtures/photos/photos.json')).json();
  for (var i = 0; i < names.length; i++) {
    var s = ctx.App.state.src;
    out.photos[names[i]] = { selectToFirstSimulationMs: Math.round(await pick(names[i])) };
    out.photos[names[i]].workingSize = ctx.App.state.src.w + 'x' + ctx.App.state.src.h;
  }
  // Slider release -> updated simulation (5 releases on the last photo, full-size).
  var slider = [], el = $('brightness');
  for (var k = 1; k <= 5; k++) {
    var n0 = ctx.App.state.renderCount, t0 = performance.now();
    el.value = (k % 2 ? 30 : -30); el.dispatchEvent(new ctx.win.Event('change', { bubbles: true }));
    await waitFor(function () { return ctx.App.state.renderCount > n0; }, 30000, 2);
    slider.push(Math.round(performance.now() - t0));
  }
  out.sliderReleaseToSimulationMs = slider;
  out.renderOnlyMs = Math.round(ctx.App.state.lastRenderMs);
  // Send -> success against the mock with its default G7 hold.
  var st = await mock('state');
  out.mockHoldS = st.delay_s;
  var t1 = performance.now();
  $('send').click();
  await waitFor(function () { return statusState() === 'success' || statusState() === 'error'; }, 120000, 20);
  out.sendToSuccessS = +((performance.now() - t1) / 1000).toFixed(2);
  out.sendResult = statusState();
  out.overheadMs = Math.round(out.sendToSuccessS * 1000 - st.delay_s * 1000);
  window.__bench = out;
  document.getElementById('summary').textContent = 'AC-13: ' + JSON.stringify(out);
  return out;
}

document.getElementById('runAll').onclick = runAll;
document.getElementById('runBench').onclick = runBench;
var q = new URLSearchParams(location.search);
if (q.has('autorun')) runAll();
if (q.has('bench')) runBench();

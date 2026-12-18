// Phone page for the Niklas hat. WebSocket JSON protocol, see README.
// Flip to -1 once the hat is assembled if the camper on screen runs the wrong way.
const CAR_DIR = 1;

(function () {
  'use strict';
  var LED_COUNT = 38;      // must match LED_COUNT in include/config.h
  var DRIVE_MAX = 6.0;     // must match DRIVE_MAX_RAD_S

  var $ = function (id) { return document.getElementById(id); };
  var ws = null;
  var touching = {};       // control id -> true while the user holds it
  var lastSent = {};       // control id -> ms of last send
  var dots = [];
  var enOn = false, dirNeg = false, curMode = 'rainbow';
  var TURBO_MS = 3000;     // must match TURBO_MS
  // light state of the last status, drawn by the animation loop
  var light = { mode: 'rainbow', color: [255, 140, 0], bri: 80, speed: 5 };
  // chase position like effects_chase_pos(): re-anchored when dir or speed changes
  var chase = { dir: 1, t0: 0, p0: 0 };
  var pixels = [];
  for (var p = 0; p < LED_COUNT; p++) pixels.push([0, 0, 0]);
  var turboOn = false, turboEnd = 0;
  var carAngle = 0, carAct = 0, carFace = 1;

  // ring of dots
  var ring = $('ring');
  for (var i = 0; i < LED_COUNT; i++) {
    var d = document.createElement('div');
    d.className = 'dot';
    var a = (i / LED_COUNT) * 2 * Math.PI - Math.PI / 2;
    d.style.left = (50 + 45 * Math.cos(a)) + '%';
    d.style.top = (50 + 45 * Math.sin(a)) + '%';
    d.dataset.i = i;
    ring.appendChild(d);
    dots.push(d);
  }
  var camper = document.createElement('div');
  camper.id = 'camper';
  camper.innerHTML = '<svg viewBox="0 0 46 26">' +
    '<path d="M2 4h30c6 0 10 3 12 9l1 5v3H2z" fill="#f5f5f5" stroke="#8a8a8a" stroke-width="1"/>' +
    '<rect x="6" y="7" width="9" height="6" rx="1" fill="#4fc3f7"/>' +
    '<rect x="18" y="7" width="9" height="6" rx="1" fill="#4fc3f7"/>' +
    '<path d="M30 7h4c3 0 5 2 6 5h-10z" fill="#4fc3f7"/>' +
    '<path d="M29 6v14" stroke="#8a8a8a" stroke-width="1"/>' +
    '<circle cx="12" cy="21" r="4" fill="#111"/><circle cx="35" cy="21" r="4" fill="#111"/>' +
    '<circle cx="12" cy="21" r="1.5" fill="#777"/><circle cx="35" cy="21" r="1.5" fill="#777"/></svg>';  ring.appendChild(camper);

  function hexRgb(h) {
    return [parseInt(h.substr(1, 2), 16), parseInt(h.substr(3, 2), 16), parseInt(h.substr(5, 2), 16)];
  }

  // JS port of effects_render / effects_render_turbo (lib/hat_core/effects.cpp).
  function scaleC(c, num, den) {
    return [Math.floor(c[0] * num / den), Math.floor(c[1] * num / den), Math.floor(c[2] * num / den)];
  }
  function hsv(h) {
    var region = Math.floor(h / 43);
    var rem = (h - region * 43) * 6;
    var q = 255 - rem;
    switch (region) {
      case 0: return [255, rem, 0];
      case 1: return [q, 255, 0];
      case 2: return [0, 255, rem];
      case 3: return [0, q, 255];
      case 4: return [rem, 0, 255];
      default: return [255, 0, q];
    }
  }
  function chasePos(now, n) {
    var span = n * 100, sp = light.speed < 1 ? 1 : light.speed;
    var d = (Math.floor(now) - chase.t0) * sp;
    var p = (chase.p0 + (chase.dir < 0 ? -d : d)) % span;
    return p < 0 ? p + span : p;
  }
  function chaseAnchor() {
    var now = Math.floor(performance.now());
    chase.p0 = chasePos(now, LED_COUNT);
    chase.t0 = now;
  }
  function renderEffect(l, now, out, n) {
    var i, speed = l.speed < 1 ? 1 : l.speed;
    now = Math.floor(now);
    if (l.mode === 'off') {
      for (i = 0; i < n; i++) out[i] = [0, 0, 0];
    } else if (l.mode === 'solid') {
      for (i = 0; i < n; i++) out[i] = l.color;
    } else if (l.mode === 'custom') {
      for (i = 0; i < n; i++) out[i] = pixels[i];
    } else if (l.mode === 'chase') {
      for (i = 0; i < n; i++) out[i] = [0, 0, 0];
      var head = Math.floor(chasePos(now, n) / 100) % n;
      out[head] = l.color;
      for (var k = 1; k <= 4; k++) {
        var idx = chase.dir < 0 ? (head + k) % n : (head + n - k % n) % n;
        if (idx !== head) out[idx] = scaleC(l.color, 5 - k, 5);
      }
    } else if (l.mode === 'rainbow') {
      for (i = 0; i < n; i++) {
        out[i] = hsv((Math.floor(i * 256 / n) + Math.floor(now * speed / 20)) & 0xFF);
      }
    } else if (l.mode === 'pulse') {
      var period = Math.floor(4000 / speed);
      if (period === 0) period = 1;
      var ph = Math.floor((now % period) * 1000 / period);
      var tri = ph < 500 ? ph * 2 : (1000 - ph) * 2;
      var c = scaleC(l.color, 100 + Math.floor(tri * 900 / 1000), 1000);
      for (i = 0; i < n; i++) out[i] = c;
    }
  }
  var COMET = [[255, 255, 255], [255, 220, 60], [255, 180, 0], [255, 130, 0],
               [255, 80, 0], [220, 40, 0], [160, 15, 0], [100, 0, 0]];
  function renderTurbo(now, out, n) {
    var i;
    for (i = 0; i < n; i++) out[i] = [25, 0, 0];
    var head = Math.floor(Math.floor(now) * 3 * n / 1000) % n;
    for (var k = 0; k < 8 && k < n; k++) out[(head + n - k) % n] = COMET[k];
  }

  var frame = [], shown = [], lastT = 0;
  function animate(t) {
    var dt = Math.min(0.1, (t - (lastT || t)) / 1000);
    lastT = t;
    var bri = light.bri;
    if (turboOn && t >= turboEnd) turboOn = false;   // status clears it for real
    if (turboOn && light.mode !== 'off') { renderTurbo(t, frame, LED_COUNT); bri = 255; }
    else renderEffect(light, t, frame, LED_COUNT);
    for (var i = 0; i < LED_COUNT; i++) {
      var c = frame[i] || [0, 0, 0];
      var s = 'rgb(' + Math.floor(c[0] * bri / 256) + ',' + Math.floor(c[1] * bri / 256) + ',' +
              Math.floor(c[2] * bri / 256) + ')';
      if (shown[i] !== s) { shown[i] = s; dots[i].style.background = s; }
    }
    // camper: the arm speed is the camper speed (direct drive)
    carAngle += CAR_DIR * carAct * dt;
    if (carAct !== 0) carFace = (CAR_DIR * carAct) >= 0 ? 1 : -1;
    var deg = carAngle * 180 / Math.PI;
    camper.style.left = (50 + 57 * Math.sin(carAngle)) + '%';
    camper.style.top = (50 - 57 * Math.cos(carAngle)) + '%';
    camper.style.transform = 'translate(-50%,-50%) rotate(' + deg + 'deg) scaleX(' + carFace + ')';
    if (turboOn) {
      $('tsec').textContent = Math.max(0, (turboEnd - t) / 1000).toFixed(1) + 's';
    }
    requestAnimationFrame(animate);
  }
  ring.addEventListener('click', function (e) {
    var t = e.target;
    if (t.className.indexOf('dot') < 0) return;
    var c = $('color').value;
    pixels[parseInt(t.dataset.i, 10)] = hexRgb(c);
    light.mode = 'custom'; showMode('custom');
    send({ t: 'pixel', i: parseInt(t.dataset.i, 10), color: c });
  });

  function send(o) {
    if (ws && ws.readyState === 1) ws.send(JSON.stringify(o));
  }
  // at most one message per 100 ms for continuous controls; the last value is
  // always sent (trailing timer).
  function throttled(id, fn) {
    var now = Date.now();
    var wait = 100 - (now - (lastSent[id] || 0));
    if (wait <= 0) { lastSent[id] = now; fn(); return; }
    if (lastSent[id + '_t']) return;
    lastSent[id + '_t'] = setTimeout(function () {
      lastSent[id + '_t'] = 0; lastSent[id] = Date.now(); fn();
    }, wait);
  }
  function hold(id) {
    var el = $(id);
    var on = function () { touching[id] = true; };
    var off = function () { setTimeout(function () { touching[id] = false; }, 300); };
    el.addEventListener('touchstart', on); el.addEventListener('mousedown', on);
    el.addEventListener('touchend', off); el.addEventListener('mouseup', off);
    el.addEventListener('touchcancel', off);
  }
  ['color', 'bri', 'spd', 'dsp', 'duty'].forEach(hold);

  function sendLight(fields) { fields.t = 'light'; send(fields); }
  function sendDrive() {
    var v = parseFloat($('dsp').value) * (dirNeg ? -1 : 1);
    send({ t: 'drive', en: enOn, speed: v });
  }

  $('color').addEventListener('input', function () {
    throttled('color', function () { sendLight({ color: $('color').value }); });
  });
  $('bri').addEventListener('input', function () {
    $('briv').textContent = $('bri').value;
    throttled('bri', function () { sendLight({ bri: parseInt($('bri').value, 10) }); });
  });
  $('spd').addEventListener('input', function () {
    $('spdv').textContent = $('spd').value;
    throttled('spd', function () { sendLight({ speed: parseInt($('spd').value, 10) }); });
  });
  var dutyOn = false;
  function sendDuty() {
    send({ t: 'duty', en: dutyOn, duty: parseInt($('duty').value, 10) });
  }
  function showDuty() {
    $('dutyv').textContent = $('duty').value;
    $('den').textContent = dutyOn ? 'On' : 'Off';
    $('den').className = dutyOn ? 'on' : '';
  }
  $('duty').addEventListener('input', function () {
    showDuty();
    throttled('duty', sendDuty);
  });
  $('den').addEventListener('click', function () { dutyOn = !dutyOn; showDuty(); sendDuty(); });
  var chaseRev = false;
  function showCrev() {
    $('crev').textContent = chaseRev ? 'Reversed' : 'Normal';
    $('crev').className = chaseRev ? 'on' : '';
  }
  $('crev').addEventListener('click', function () {
    chaseRev = !chaseRev; showCrev();
    send({ t: 'config', chase_rev: chaseRev });
  });
  $('modes').addEventListener('click', function (e) {
    var m = e.target.dataset && e.target.dataset.mode;
    if (m) sendLight({ mode: m, color: $('color').value });
  });
  $('dsp').addEventListener('input', function () {
    showDsp();
    throttled('dsp', sendDrive);
  });
  $('rev').addEventListener('click', function () { dirNeg = true; showDir(); sendDrive(); });
  $('fwd').addEventListener('click', function () { dirNeg = false; showDir(); sendDrive(); });
  // One button: Play while the car stands, Pause while it drives.
  // Play sets the speed to 1 rad/s; Pause sends stop and sets the slider to 0.
  $('run').addEventListener('click', function () {
    if (enOn) { enOn = false; showEn(); $('dsp').value = 0; showDsp(); send({ t: 'stop' }); }
    else { enOn = true; showEn(); $('dsp').value = 1; showDsp(); sendDrive(); }
  });
  $('turbo').addEventListener('click', function () {
    if (!enOn) return;
    turboOn = true; turboEnd = performance.now() + TURBO_MS;
    send({ t: 'turbo' });
  });

  function showEn() {
    var r = $('run');
    r.className = 'ic' + (enOn ? ' pause' : '');
    r.setAttribute('aria-label', enOn ? 'Stop' : 'Drive on');
    r.title = enOn ? 'Stop' : 'Drive on';
    $('icPlay').style.display = enOn ? 'none' : '';
    $('icPause').style.display = enOn ? '' : 'none';
    if (typeof showTurbo === 'function') showTurbo();
  }
  function showTurbo() {
    var b = $('turbo');
    b.disabled = !enOn;
    b.className = 'ic' + (turboOn ? ' pulse' : '');
    if (!turboOn) $('tsec').textContent = '';
  }
  function showDsp() { $('dspv').textContent = parseFloat($('dsp').value).toFixed(1); }
  function showDir() {
    $('rev').className = 'ic' + (dirNeg ? ' on' : '');
    $('fwd').className = 'ic' + (dirNeg ? '' : ' on');
  }
  function showMode(m) {
    curMode = m;
    var b = $('modes').children;
    for (var i = 0; i < b.length; i++) b[i].className = b[i].dataset.mode === m ? 'on' : '';
  }
  function fmt(v) { return (typeof v === 'number') ? v.toFixed(2) : '-'; }

  function onStatus(s) {
    var L = s.light || {};
    if (s.config && typeof s.config.chase_rev === 'boolean') { chaseRev = s.config.chase_rev; showCrev(); }
    if (L.mode) { showMode(L.mode); light.mode = L.mode; }
    if (L.color) light.color = hexRgb(L.color);
    if (typeof L.bri === 'number') light.bri = L.bri;
    if (typeof L.speed === 'number' && L.speed !== light.speed) { chaseAnchor(); light.speed = L.speed; }
    if ((L.dir === 1 || L.dir === -1) && L.dir !== chase.dir) { chaseAnchor(); chase.dir = L.dir; }
    if (L.color && !touching.color) $('color').value = L.color.toLowerCase();
    if (typeof L.bri === 'number' && !touching.bri) { $('bri').value = L.bri; $('briv').textContent = L.bri; }
    if (typeof L.speed === 'number' && !touching.spd) { $('spd').value = L.speed; $('spdv').textContent = L.speed; }
    if (s.pixels) {
      for (var i = 0; i < LED_COUNT && i < s.pixels.length; i++) pixels[i] = hexRgb(s.pixels[i]);
    }
    var D = s.drive || {};
    enOn = !!D.en; showEn();
    carAct = (typeof D.act === 'number') ? D.act : 0;
    if (s.turbo && !turboOn) { turboOn = true; turboEnd = performance.now() + TURBO_MS; }
    if (!s.turbo) { turboOn = false; }
    showTurbo();
    if (typeof D.set === 'number') {
      dirNeg = D.set < 0 || (D.set === 0 && dirNeg);
      showDir();
      if (!touching.dsp) {
        $('dsp').value = Math.min(DRIVE_MAX, Math.abs(D.set)); showDsp();
      }
    }
    // The duty switch follows the hat; the slider stays where the user put it.
    dutyOn = D.mode === 'duty' && !!D.en; showDuty();
    $('dutyapp').textContent = 'Applied on ESP-motor: ' +
      (D.link === false ? 'no link' : (typeof D.duty === 'number' ? D.duty.toFixed(1) + ' %' : '-'));
    $('dset').textContent = fmt(D.set);
    $('dact').textContent = fmt(D.act);
    if (D.link === false) $('dbat').textContent = 'Motor not connected';
    else $('dbat').textContent = (typeof D.vbat === 'number') ? 'Battery ' + D.vbat.toFixed(1) + ' V' : 'Battery -';
  }

  function setLink(ok, text) {
    var l = $('link'); l.textContent = text; l.className = ok ? 'ok' : 'bad';
  }
  function connect() {
    setLink(false, 'connecting...');
    ws = new WebSocket('ws://' + location.host + '/ws');
    ws.onopen = function () { setLink(true, 'connected'); };
    ws.onmessage = function (e) {
      try { var m = JSON.parse(e.data); if (m.t === 'status') onStatus(m); } catch (x) {}
    };
    ws.onclose = function () { setLink(false, 'reconnecting...'); setTimeout(connect, 1000); };
    ws.onerror = function () { try { ws.close(); } catch (x) {} };
  }
  setInterval(function () { send({ t: 'ping' }); }, 500);
  requestAnimationFrame(animate);
  showDir(); showEn();
  connect();
})();

// Phone page for the Niklas hat. WebSocket JSON protocol, see README.
(function () {
  'use strict';
  var LED_COUNT = 36;      // must match LED_COUNT in include/config.h
  var DRIVE_MAX = 6.0;     // must match DRIVE_MAX_RAD_S

  var $ = function (id) { return document.getElementById(id); };
  var ws = null;
  var touching = {};       // control id -> true while the user holds it
  var lastSent = {};       // control id -> ms of last send
  var dots = [];
  var enOn = false, dirNeg = false, curMode = 'rainbow';

  // ring of dots
  var ring = $('ring');
  for (var i = 0; i < LED_COUNT; i++) {
    var d = document.createElement('div');
    d.className = 'dot';
    var a = (i / LED_COUNT) * 2 * Math.PI - Math.PI / 2;
    d.style.left = (50 + 44 * Math.cos(a)) + '%';
    d.style.top = (50 + 44 * Math.sin(a)) + '%';
    d.dataset.i = i;
    ring.appendChild(d);
    dots.push(d);
  }
  ring.addEventListener('click', function (e) {
    var t = e.target;
    if (t.className.indexOf('dot') < 0) return;
    var c = $('color').value;
    t.style.background = c;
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
  ['color', 'bri', 'spd', 'dsp'].forEach(hold);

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
  $('modes').addEventListener('click', function (e) {
    var m = e.target.dataset && e.target.dataset.mode;
    if (m) sendLight({ mode: m, color: $('color').value });
  });
  $('dsp').addEventListener('input', function () {
    $('dspv').textContent = parseFloat($('dsp').value).toFixed(1) + ' rad/s';
    throttled('dsp', sendDrive);
  });
  $('en').addEventListener('click', function () { enOn = !enOn; showEn(); sendDrive(); });
  $('dir').addEventListener('click', function () { dirNeg = !dirNeg; showDir(); sendDrive(); });
  $('stop').addEventListener('click', function () {
    enOn = false; showEn();
    $('dsp').value = 0; $('dspv').textContent = '0.0 rad/s';
    send({ t: 'stop' });
  });

  function showEn() {
    $('en').textContent = enOn ? 'Drive on' : 'Drive off';
    $('en').className = enOn ? 'on' : '';
  }
  function showDir() { $('dir').textContent = dirNeg ? 'Reverse' : 'Forward'; }
  function showMode(m) {
    curMode = m;
    var b = $('modes').children;
    for (var i = 0; i < b.length; i++) b[i].className = b[i].dataset.mode === m ? 'on' : '';
  }
  function fmt(v) { return (typeof v === 'number') ? v.toFixed(2) + ' rad/s' : '-'; }

  function onStatus(s) {
    var L = s.light || {};
    if (L.mode) showMode(L.mode);
    if (L.color && !touching.color) $('color').value = L.color.toLowerCase();
    if (typeof L.bri === 'number' && !touching.bri) { $('bri').value = L.bri; $('briv').textContent = L.bri; }
    if (typeof L.speed === 'number' && !touching.spd) { $('spd').value = L.speed; $('spdv').textContent = L.speed; }
    if (s.pixels) {
      for (var i = 0; i < dots.length && i < s.pixels.length; i++) dots[i].style.background = s.pixels[i];
    }
    var D = s.drive || {};
    enOn = !!D.en; showEn();
    if (typeof D.set === 'number') {
      dirNeg = D.set < 0 || (D.set === 0 && dirNeg);
      showDir();
      if (!touching.dsp) {
        $('dsp').value = Math.min(DRIVE_MAX, Math.abs(D.set));
        $('dspv').textContent = Math.abs(D.set).toFixed(1) + ' rad/s';
      }
    }
    $('dset').textContent = fmt(D.set);
    $('dact').textContent = fmt(D.act);
    $('dbat').textContent = (typeof D.vbat === 'number') ? D.vbat.toFixed(1) + ' V' : '-';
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
  connect();
})();

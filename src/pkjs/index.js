/* grocy-Einkaufsliste – PebbleKit JS */
var MAX_ITEMS = 40;
var items = []; // [{id, name, done}] in Anzeige-Reihenfolge
var productCache = null;

function cfg() {
  return {
    url: (localStorage.getItem('grocyUrl') || '').replace(/\/+$/, ''),
    key: localStorage.getItem('apiKey') || '',
    list: localStorage.getItem('listId') || '1'
  };
}

function send(msg) {
  Pebble.sendAppMessage(msg, null, function (e) { console.log('send failed ' + JSON.stringify(e)); });
}
function status(t) { send({ STATUS: t }); }

function api(method, path, body, ok, fail) {
  var c = cfg();
  var x = new XMLHttpRequest();
  x.open(method, c.url + '/api' + path, true);
  x.setRequestHeader('GROCY-API-KEY', c.key);
  x.setRequestHeader('Accept', 'application/json');
  if (body) x.setRequestHeader('Content-Type', 'application/json');
  x.timeout = 15000;
  x.onload = function () {
    if (x.status >= 200 && x.status < 300) {
      var d = null;
      try { d = x.responseText ? JSON.parse(x.responseText) : null; } catch (e) {}
      ok(d);
    } else fail('HTTP ' + x.status);
  };
  x.onerror = function () { fail('Netzwerkfehler'); };
  x.ontimeout = function () { fail('Zeitüberschreitung'); };
  x.send(body ? JSON.stringify(body) : null);
}

function loadProducts(cb) {
  if (productCache) return cb(productCache);
  api('GET', '/objects/products', null, function (d) {
    productCache = {};
    (d || []).forEach(function (p) { productCache[p.id] = p.name; });
    cb(productCache);
  }, function () { cb({}); });
}

function ascii(s) {
  return String(s).replace(/ä/g, 'ae').replace(/ö/g, 'oe').replace(/ü/g, 'ue')
    .replace(/Ä/g, 'Ae').replace(/Ö/g, 'Oe').replace(/Ü/g, 'Ue').replace(/ß/g, 'ss')
    .replace(/\n/g, ' ');
}

function refresh() {
  var c = cfg();
  if (!c.url || !c.key) { status('Bitte in den Einstellungen am Telefon konfigurieren'); return; }
  api('GET', '/objects/shopping_list?query%5B%5D=' + encodeURIComponent('shopping_list_id=' + c.list), null, function (rows) {
    loadProducts(function (prod) {
      items = (rows || []).map(function (r) {
        var n = r.product_id ? (prod[r.product_id] || ('Produkt ' + r.product_id)) : (r.note || '?');
        if (r.amount && Number(r.amount) !== 1 && r.product_id) n = Number(r.amount) + 'x ' + n;
        return { id: r.id, name: ascii(n).substr(0, 31), done: Number(r.done) === 1 };
      });
      items.sort(function (a, b) { return (a.done - b.done) || a.name.localeCompare(b.name); });
      items = items.slice(0, MAX_ITEMS);
      send({
        NAMES: items.map(function (i) { return i.name; }).join('\n'),
        DONE: items.map(function (i) { return i.done ? '1' : '0'; }).join('')
      });
    });
  }, function (err) { status('Fehler: ' + err); });
}

function toggle(idx) {
  var it = items[idx];
  if (!it) return refresh();
  api('PUT', '/objects/shopping_list/' + it.id, { done: it.done ? 0 : 1 }, function () {
    refresh();
  }, function (err) { status('Speichern fehlgeschlagen: ' + err); });
}

Pebble.addEventListener('ready', refresh);

Pebble.addEventListener('appmessage', function (e) {
  var p = e.payload;
  if (p.ACTION === 2) toggle(p.INDEX); else refresh();
});

function esc(s) { return String(s).replace(/&/g, '&amp;').replace(/"/g, '&quot;').replace(/</g, '&lt;'); }

Pebble.addEventListener('showConfiguration', function () {
  var c = cfg();
  var html = '<!DOCTYPE html><html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width">' +
    '<style>body{font-family:sans-serif;padding:16px}input{width:100%;padding:8px;margin:4px 0 14px;box-sizing:border-box}button{width:100%;padding:12px;background:#2a8;color:#fff;border:0;font-size:16px}</style></head><body>' +
    '<h2>grocy Einkaufsliste</h2>' +
    '<label>grocy-URL (https://...)</label><input id="u" value="' + esc(c.url) + '" placeholder="https://grocy.example.com">' +
    '<label>API-Key</label><input id="k" value="' + esc(c.key) + '">' +
    '<label>Listen-ID</label><input id="l" type="number" value="' + esc(c.list) + '">' +
    '<button onclick="var r={grocyUrl:document.getElementById(\'u\').value.trim(),apiKey:document.getElementById(\'k\').value.trim(),listId:document.getElementById(\'l\').value.trim()||\'1\'};location.href=\'pebblejs://close#\'+encodeURIComponent(JSON.stringify(r));">Speichern</button>' +
    '</body></html>';
  Pebble.openURL('data:text/html;charset=utf-8,' + encodeURIComponent(html));
});

Pebble.addEventListener('webviewclosed', function (e) {
  if (!e || !e.response) return;
  try {
    var r = JSON.parse(decodeURIComponent(e.response));
    localStorage.setItem('grocyUrl', r.grocyUrl || '');
    localStorage.setItem('apiKey', r.apiKey || '');
    localStorage.setItem('listId', r.listId || '1');
    productCache = null;
    refresh();
  } catch (err) { console.log('config parse error ' + err); }
});

// pebble-grocy – Phone-Seite (PebbleKit JS)
// Spricht die REST-API deiner selbst gehosteten grocy-Instanz an.
// WICHTIG: Der API-Key wird nur lokal auf dem Telefon gespeichert
// und niemals in dieses Repository committed.

var grocyUrl = '';
var apiKey = '';
var listId = '1';
var currentItems = []; // gemappte Liste (Index -> grocy shopping_list-Eintrag)

function loadSettings() {
  grocyUrl = (localStorage.getItem('grocyUrl') || '').replace(/\/+$/, '');
  apiKey = localStorage.getItem('apiKey') || '';
  listId = localStorage.getItem('listId') || '1';
}

function sendStatus(msg) {
  Pebble.sendAppMessage({ 'STATUS': msg });
}

function apiRequest(method, path, body, onOk, onErr) {
  var xhr = new XMLHttpRequest();
  xhr.open(method, grocyUrl + path, true);
  xhr.setRequestHeader('GROCY-API-KEY', apiKey);
  xhr.setRequestHeader('Accept', 'application/json');
  if (body !== null) xhr.setRequestHeader('Content-Type', 'application/json');
  xhr.timeout = 15000;
  xhr.onload = function () {
    if (xhr.status >= 200 && xhr.status < 300) {
      if (onOk) onOk(xhr.responseText);
    } else {
      if (xhr.status === 401 || xhr.status === 403) sendStatus('API-Key ungültig');
      else sendStatus('HTTP ' + xhr.status);
      if (onErr) onErr(xhr.status);
    }
  };
  xhr.onerror = function () { sendStatus('Netzwerkfehler'); if (onErr) onErr(-1); };
  xhr.ontimeout = function () { sendStatus('Timeout'); if (onErr) onErr(-2); };
  xhr.send(body !== null ? JSON.stringify(body) : null);
}

function fetchList() {
  loadSettings();
  if (!grocyUrl || !apiKey) {
    sendStatus('URL/API-Key fehlt (Einstellungen)');
    return;
  }
  sendStatus('Lade...');
  apiRequest(
    'GET',
    '/api/objects/shopping_list?query[]=shopping_list_id==' + encodeURIComponent(listId),
    null,
    function (text) {
      try {
        var items = JSON.parse(text);
        // offene Artikel zuerst
        items.sort(function (a, b) { return (a.done ? 1 : 0) - (b.done ? 1 : 0); });
        currentItems = items;
        var names = [];
        var dones = [];
        items.forEach(function (it) {
          var name = it.note || ('Produkt #' + it.product_id);
          if (it.amount && Number(it.amount) !== 1) name += ' x' + it.amount;
          names.push(name);
          dones.push(it.done ? 1 : 0);
        });
        Pebble.sendAppMessage({ 'ITEMS': names.join('\n'), 'DONE': dones.join(',') });
      } catch (e) {
        sendStatus('Antwort nicht lesbar');
      }
    }
  );
}

function toggleItem(index) {
  loadSettings();
  var it = currentItems[index];
  if (!it) return;
  var done = it.done ? 0 : 1;
  apiRequest(
    'POST',
    '/api/shopping_list/' + it.id,
    { done: done },
    function () { fetchList(); },
    function () { sendStatus('Fehler beim Abhaken'); }
  );
}

Pebble.addEventListener('ready', function () {
  loadSettings();
  fetchList();
});

Pebble.addEventListener('appmessage', function (e) {
  var action = e.payload.ACTION;
  if (action === 'REFRESH') {
    fetchList();
  } else if (action === 'TOGGLE') {
    toggleItem(e.payload.INDEX);
  }
});

Pebble.addEventListener('showConfiguration', function () {
  // Konfigurationsseite wird über GitHub Pages dieses Repos gehostet.
  // Der API-Key wird aus Sicherheitsgründen NICHT in die URL geschrieben.
  var url = 'https://pommesbude3.github.io/pebble-grocy/config/?' +
    'grocyUrl=' + encodeURIComponent(localStorage.getItem('grocyUrl') || '') +
    '&listId=' + encodeURIComponent(localStorage.getItem('listId') || '1');
  Pebble.openURL(url);
});

Pebble.addEventListener('webviewclosed', function (e) {
  if (!e.response) return;
  try {
    var data = JSON.parse(decodeURIComponent(e.response));
    if (data.grocyUrl) localStorage.setItem('grocyUrl', data.grocyUrl);
    // leeres Key-Feld = alten Key behalten (Key wird nie über die Webseite transportiert)
    if (data.apiKey) localStorage.setItem('apiKey', data.apiKey);
    if (data.listId) localStorage.setItem('listId', data.listId);
    fetchList();
  } catch (err) {
    console.log('config parse error: ' + err);
  }
});

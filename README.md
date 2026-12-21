# pebble-grocy 🛒⌚

Einkaufsliste auf deiner **Pebble (inkl. Pebble Time 2)** – direkt synchronisiert mit deiner **selbst gehosteten [grocy](https://github.com/grocy/grocy)-Instanz** über die REST-API.

Im Gegensatz zu manchen anderen Pebble-Apps brauchst du **keine externe Webseite**, um deine Liste zu pflegen: Die Liste lebt komplett in deinem grocy. Auf der Uhr siehst du die Artikel und kannst sie **abhaken** (mit einem Tippen); Änderungen landen sofort in grocy.

## Funktionen

- 📋 Einkaufsliste aus grocy auf der Uhr anzeigen (offene Artikel zuerst)
- ✅ Artikel per Select-Button abhaken / wieder öffnen → wird in grocy gespeichert
- 🔄 Automatisches Neuladen nach jeder Änderung
- ⚙️ grocy-URL, API-Key und Listen-ID bequem in den App-Einstellungen auf dem Telefon eingeben

> Hinweis: Neue Artikel legst du am besten in grocy selbst an (Web-Oberfläche oder grocy-App) – die Uhr hat keine Tastatur. Die App lädt sie dann automatisch.

## Voraussetzungen

- Eigenes grocy (z. B. v3/v4, selbst gehostet oder lokal im Netzwerk)
- Pebble SDK 4.x (`pebble` CLI, z. B. Version 4.44) – **wichtig:** Das Repo enthält eine `wscript`, die das SDK zwingend für den Build erwartet. Ohne diese Datei bricht `pebble build` mit *„This project is very outdated, and cannot be handled by this SDK."* ab.
- Rebble-App auf dem Telefon zum Sideloaden

## Einrichtung

### 1. API-Key in grocy anlegen
In grocy: **Profil → API-Schlüssel → Neuer API-Schlüssel**. Diesen Key brauchst du gleich.

### 2. App bauen & installieren
```bash
git clone https://github.com/pommesbude3/pebble-grocy.git
cd pebble-grocy
git pull            # wichtig: enthält u. a. den wscript-Workaround (s. u.)
pebble build        # erzeugt build/pebble-grocy.pbw
```
Das `.pbw` über die **Rebble-App** auf die Uhr laden (Sideload).

#### Bekannte Build-Fehler im SDK 4.x (alles bereits im Repo gefixt)

- *„This project is very outdated"*: Die `wscript` im Repo-Root fehlt – sie ist für SDK 4.x Pflicht. Ggf. `pebble sdk install latest` ausführen.
- *`TypeError: list indices must be integers or slices, not str`* in `waflib/extras/report_memory_usage.py`: Bug im SDK 4.x (waf 2.1.x) – dort ist `env.PLATFORM` eine Liste statt eines Dicts, wenn der (rein kosmetische) Memory-Report erzeugt wird. Die `wscript` in diesem Repo patcht die Report-Funktion entsprechend; nach `git pull` sollte der Build durchlaufen.
- *„Found Pebble SDK for emery"* und nur eine Plattform: gewollt – `targetPlatforms` ist auf `["emery"]` (Pebble Time 2) begrenzt.
- Warnung *„enableMultiJS is not enabled... message_keys.json will not be included"*: harmlos, solange kein `pebble-js-app.js` verwendet wird.

### 3. App konfigurieren
- GitHub Pages für dieses Repo aktivieren (Settings → Pages → Branch `main`, Ordner **Root** – die `config/index.html` muss unter `/pebble-grocy/config/` erreichbar sein).
- In der Rebble-App die App-Einstellungen öffnen und eintragen:
  - **grocy-URL** (z. B. `https://grocy.example.de` – muss mit gültigem Zertifikat erreichbar sein, Subpfade wie `/grocy/` werden nicht unterstützt)
  - **API-Key** (wird nur lokal auf dem Telefon gespeichert, nie in dieses Repo committed)
  - **Listen-ID** (Standard: `1`)

### 4. Loslegen
App auf der Uhr öffnen – die Liste lädt automatisch. Tippen = abhaken.

## Sicherheit

- Der grocy-API-Key wird ausschließlich in `localStorage` auf dem Telefon gehalten und per `GROCY-API-KEY`-Header an **deinen** grocy-Server gesendet.
- Die Konfigurationsseite (`config/index.html`) läuft als statische Seite; der Key wird nicht in der URL übertragen und landet nicht in diesem Repository.
- `.gitignore` enthält Schutzregeln gegen versehentliches Committen von Keys.

## Verwendete grocy-API-Endpunkte

| Zweck | Endpunkt |
|---|---|
| Produktnamen (einmalig, gecacht) | `GET /api/objects/products` |
| Liste lesen | `GET /api/objects/shopping_list?query[]=shopping_list_id=<id>` |
| Artikel abhaken | `POST /api/shopping_list/<id>` mit `{"done": 1}` |

## Lizenz

MIT

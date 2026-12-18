# pebble-grocy 🛒⌚

Einkaufsliste auf deiner **Pebble (inkl. Pebble Time 2)** – direkt synchronisiert mit deiner **selbst gehosteten [grocy](https://github.com/grocy/grocy)-Instanz** über die REST-API.

Im Gegensatz zu manchen anderen Pebble-Apps brauchst du **keine externe Webseite**, um deine Liste zu pflegen: Die Liste lebt komplett in deinem grocy. Auf der Uhr siehst du die Artikel und kannst sie **abhaken** (mit einem Tippen); Änderungen landen sofort in grocy.

## Funktionen

- 📋 Einkaufsliste aus grocy auf der Uhr anzeigen (offene Artikel zuerst, Produktnamen statt IDs)
- ✅ Artikel per Select-Button abhaken / wieder öffnen → wird in grocy gespeichert
- 🔄 Automatisches Neuladen nach jeder Änderung
- ⚙️ grocy-URL, API-Key und Listen-ID bequem in den App-Einstellungen auf dem Telefon eingeben

> Hinweis: Neue Artikel legst du am besten in grocy selbst an (Web-Oberfläche oder grocy-App) – die Uhr hat keine Tastatur. Die App lädt sie dann automatisch.

## Voraussetzungen

- Eigenes grocy (z. B. v3/v4, selbst gehostet oder lokal im Netzwerk) mit **HTTPS und gültigem Zertifikat** (z. B. Let's Encrypt hinter einem Reverse Proxy)
- Pebble SDK zum Bauen (`pebble` CLI) oder ein bestehendes Build-Setup
- Rebble-App auf dem Telefon zum Sideloaden

## Einrichtung

### 1. API-Key in grocy anlegen
In grocy: **Profil → API-Schlüssel → Neuer API-Schlüssel**. Diesen Key brauchst du gleich.

### 2. App bauen & installieren
```bash
git clone https://github.com/pommesbude3/pebble-grocy.git
cd pebble-grocy
pebble build        # erzeugt build/pebble-grocy.pbw
```
Das `.pbw` über die **Rebble-App** auf die Uhr laden (Sideload).

### 3. App konfigurieren
- GitHub Pages für dieses Repo aktivieren (Settings → Pages → Branch `main`, Ordner **Root** – die `config/index.html` muss unter `/config/` erreichbar sein).
- In der Rebble-App die App-Einstellungen öffnen und eintragen:
  - **grocy-URL** (z. B. `https://grocy.example.de` – Root-URL, kein Subpfad)
  - **API-Key** (wird nur lokal auf dem Telefon gespeichert, nie in dieses Repo committed)
  - **Listen-ID** (Standard: `1`)

### 4. Loslegen
App auf der Uhr öffnen – die Liste lädt automatisch. Tippen = abhaken.

## Sicherheit

- Der grocy-API-Key wird ausschließlich in `localStorage` auf dem Telefon gehalten und per `GROCY-API-KEY`-Header an **deinen** grocy-Server gesendet. Beim Speichern läuft er einmalig über die lokale `pebble://`-Weiterleitung zurück an die App – er landet weder in diesem Repository noch auf einem externen Server.
- Die Konfigurationsseite (`config/index.html`) ist eine statische Seite; der Key wird nicht in deren URL geschrieben. (`grocyUrl`/`listId` stehen als Query-Parameter in der Seiten-URL, die lokal im Webview vorgeladen werden.)
- `.gitignore` enthält Schutzregeln gegen versehentliches Committen von Keys.

## Verwendete grocy-API-Endpunkte

| Zweck | Endpunkt |
|---|---|
| Liste lesen | `GET /api/objects/shopping_list?query[]=shopping_list_id=<id>` |
| Produktnamen | `GET /api/objects/products` (Cache: 1 h) |
| Artikel abhaken | `POST /api/shopping_list/<id>` mit `{"done": 1}` |

## Bekannte Einschränkungen / Troubleshooting

- **HTTPS mit gültigem Zertifikat nötig** – PebbleKit JS akzeptiert keine selbst-signierten Zertifikate.
- **Kein Subpfad**: grocy muss unter der Root-URL erreichbar sein (`https://host/...`, nicht `https://host/grocy/...`).
- **GitHub Pages mit Ordner „Root"** aktivieren, sonst stimmt die in `index.js` hartkodierte Config-URL nicht.
- **`pebble build` schlägt mit emery (Time 2) fehl?** → `sdkVersion` in `package.json` anheben, falls das verwendete SDK emery noch nicht unterstützt.
- **Aplite (erste Pebble-Generation)**: kleinerer AppMessage-Puffer → nur 4 Artikel à 20 Zeichen sichtbar (per `#ifdef` in `src/main.c` berücksichtigt).
- **Artikel von der Uhr aus hinzufügen** ist nicht umgesetzt (keine Tastatur auf der Uhr).

## Lizenz

MIT

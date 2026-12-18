# Review – pebble-grocy (zweite Prüfung)

## In diesem Commit behoben

1. **grocy-Query korrigiert** (`src/pkjs/index.js`): `query[]=shopping_list_id==<id>` → einzelnes `=`. Die dokumentierte grocy-Syntax verwendet ein einfaches `=`; ein doppeltes `==` kann als Wert `=1` fehlinterpretiert werden und liefert dann keine Treffer.
2. **Aplite-kompatibler Nachrichtenpuffer** (`src/main.c`): `#ifdef PBL_PLATFORM_APLITE` mit kleineren Limits (4 Artikel à 20 Zeichen, Inbox 256 B). Auf Basalt/Chalk/Diorite/Emery (inkl. Time 2) weiterhin 32×32 in 4096 B.
3. **Status „Liste leer"**: bei leerer Liste blieb zuvor der alte Status „Lade ..." stehen.
4. **`out_failed` meldet jetzt „Senden fehlgeschlagen"** statt stillschweigend zu ignorieren.
5. **Produktnamen-Cache mit TTL (1 h)**: `/api/objects/products` wird nicht mehr bei jedem Refresh neu geladen; bei Request-Fehler Fallback auf den Cache.
6. **README ergänzt**: API-Tabelle um `GET /api/objects/products`, Troubleshooting-Sektion (Zertifikate, Subpfade, Pages-Root, sdkVersion/emery, Aplite-Limit).
7. **Config-Seite präzisiert**: Hinweis, dass Eingaben nur lokal über die `pebble://`-Weiterleitung an die App gehen.

## Bewusst offen / bekannte Einschränkungen

- **HTTPS mit gültigem Zertifikat erforderlich** – PebbleKit JS akzeptiert keine selbst-signierten Zertifikate (z. B. Let's Encrypt hinter Reverse Proxy nötig).
- **Kein Subpfad** möglich: grocy muss unter der Root-URL laufen.
- **GitHub Pages mit Ordner „Root"** aktivieren, sonst stimmt die hartkodierte Config-URL in `index.js` nicht.
- **`sdkVersion: "3"` + emery (Time 2)**: beim ersten `pebble build` prüfen; ggf. SDK-Version anheben.
- **Artikel von der Uhr aus hinzufügen** ist nicht umgesetzt (keine Tastatur auf der Uhr) – Anlage erfolgt in grocy.
- **Toggle-Race theoretisch möglich**, wenn die Liste zwischen Anzeige und Tippen extern in grocy geändert wird – der Index bezieht sich auf die zuletzt geladene Reihenfolge.
- **API-Key im Webview-Verlauf**: Beim Speichern läuft der Key einmalig über die lokale `pebble://custom-bootable/set?…`-Weiterleitung (Standard-Mechanismus, bleibt auf dem Gerät). Er landet nicht im Repo und nicht auf einem externen Server. Die Config-Seiten-URL (GitHub Pages) enthält dagegen `grocyUrl`/`listId` als Query-Parameter.
- **Aplite**: max. 4 Artikel sichtbar (kleiner AppMessage-Puffer der ersten Pebble-Generation).

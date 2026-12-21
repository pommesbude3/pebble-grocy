# pebble-grocy

Einkaufsliste auf deiner Pebble (inkl. **Pebble Time 2**) – direkt synchronisiert mit deiner selbst gehosteten [grocy](https://grocy.info)-Instanz über die REST-API.

Keine externe Webseite nötig: Die Liste lebt komplett in grocy. Auf der Uhr siehst du die Artikel und hakst sie mit einem Tippen ab – Änderungen landen sofort in grocy.

## Funktionen

- 📋 Einkaufsliste aus grocy auf der Uhr (offene Artikel zuerst)
- ✅ Artikel per **Select** abhaken / wieder öffnen → wird in grocy gespeichert
- 🔄 Automatisches Neuladen nach jeder Änderung (**Select lang** = manuell neu laden)
- ⚙️ grocy-URL, API-Key und Listen-ID in den App-Einstellungen auf dem Telefon

## Einrichtung

1. In grocy unter *Einstellungen → API-Schlüssel verwalten* einen Key erstellen.
2. App bauen und installieren:
   ```
   pebble build
   pebble install --phone <IP>
   ```
3. In der Pebble-App am Telefon die Einstellungen öffnen und URL (z. B. `https://grocy.example.com`), API-Key und Listen-ID (Standard `1`) eintragen.

Die Einstellungsseite ist in die App eingebettet (data-URI) – es wird kein Webhosting benötigt.

## Verwendete API

| Methode | Pfad | Zweck |
|---|---|---|
| GET | `/api/objects/shopping_list?query[]=shopping_list_id=<id>` | Liste laden |
| GET | `/api/objects/products` | Produktnamen |
| PUT | `/api/objects/shopping_list/<id>` | `done` setzen |

## Hinweise

- grocy muss per **HTTPS mit gültigem Zertifikat** erreichbar sein (selbstsignierte Zertifikate werden vom Telefon meist abgelehnt).
- Max. 40 Artikel, Namen auf 31 Zeichen gekürzt; Umlaute werden zu ae/oe/ue umgeschrieben.
- Artikel werden in grocy angelegt, nicht auf der Uhr.

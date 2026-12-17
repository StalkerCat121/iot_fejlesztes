# Biztonsági dokumentáció

## 1. Támadási felület elemzése
* **MQTT kommunikációs csatorna:** A rendszer a publikus `broker.hivemq.com` szerveren keresztül kommunikál a `thermoguard/room1/#` topicokon. Mivel a bróker nyilvános, bárki feliratkozhat a telemetriára vagy parancsot küldhet az aktuátor topicra.
* **Node-RED szerkesztő és Dashboard:** Alapértelmezés szerint a `1880`-as porton érhető el. Ha publikus hálózatra van kiengedve, jelszavas védelem nélkül bárki módosíthatja a flow-t.
* **Mikrokontroller firmware:** A Wi-Fi hitelesítő adatok a flash memóriában tárolódnak.

## 2. Hitelesítés, jogosultságok és nyitott portok
* **Nyitott portok:** TCP `1883` (kimenő MQTT forgalom az ESP32 és a Node-RED felől), TCP `1880` (helyi Node-RED webes felület).
* **TLS hiányának indoklása:** A prototípus fázisban a tesztelhetőség és az alacsony erőforrásigény miatt titkosítatlan TCP (1883) kapcsolatot használtunk. Éles telepítésnél MQTTS (8883-as port, TLS 1.2+) és bróker oldali ACL (Access Control List) szükséges.

## 3. Végrehajtott biztonsági intézkedések
1. **Titkok teljes kizárása a verziókezelésből:** A Wi-Fi SSID és jelszó külön `secrets.h` és `.env` fájlokba lett kiszervezve, amelyeket a `.gitignore` tilt; a repóban csak sablonok (`.example`) találhatók.
2. **Bemeneti adatok validálása (Input Validation):** Mind az ESP32 (`isnan()` ellenőrzés és `ON`/`OFF`/`AUTO` fehérlistás parancsellenőrzés), mind a Node-RED (`typeof msg.payload.temperature === 'number'`) szűri a hibás vagy manipulált payloadokat.
3. **Galvanikus leválasztás:** Optocsatolós relé modul védi a mikrokontrollert a hardveres túlfeszültségtől.

## 4. Fennmaradó kockázatok
* Publikus MQTT brókeren az üzenetek titkosítatlanul utaznak (lehallgathatóság és parancsinjektálás kockázata).
* A Node-RED alapértelmezett Docker konfigurációjában nincs engedélyezve az `adminAuth` bejelentkezés.

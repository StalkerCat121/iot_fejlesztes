# Tesztjegyzőkönyv

**Tesztelt verzió:** `v1.0`  
**Tesztkörnyezet:** ESP32 DevKit V1, DHT12 szenzor, Node-RED v3.1.9 (Docker), `broker.hivemq.com`

| Azonosító | Teszteset megnevezése | Előfeltétel | Művelet | Elvárt eredmény | Tényleges eredmény | Állapot |
| :--- | :--- | :--- | :--- | :--- | :--- | :---: |
| **T-01** | Normál szenzoros adatküldés | ESP32 és Node-RED online | 10 mp várakozás normál szobahőmérsékleten (24 °C) | A mért hőmérséklet megjelenik a dashboard mérőóráján és grafikonján | Megfelelt | **PASS** |
| **T-02** | Automatikus hűtés bekapcsolása | `AUTO` üzemmód, alapállapot | Szenzor felmelegítése 28,0 °C fölé | Relé behúz, piros LED világít, dashboardon `AKTÍV` státusz jelenik meg | Megfelelt | **PASS** |
| **T-03** | Hiszterézis alapú kikapcsolás | Aktív hűtés (`> 28 °C`) | Szenzor lehűtése 26,0 °C alá | Relé elenged, zöld LED világít, 27 °C-on még nem kapcsol ki | Megfelelt | **PASS** |
| **T-04** | Távoli aktuátorvezérlés | Rendszer online, 24 °C | Dashboardon **Hűtés BE**, majd **AUTO** gomb megnyomása | Relé azonnal kapcsol (`MANUAL`), majd `AUTO`-ra visszatér alapállapotba | Megfelelt | **PASS** |
| **T-05** | Tartós túlmelegedés riasztás | Aktív hűtés (`> 28 °C`) | Hőmérséklet 28 °C felett tartása 15 percig | Node-RED szerver logban és dashboardon megjelenik a kritikus riasztás | Megfelelt | **PASS** |
| **T-06** | Hibás / hiányos MQTT üzenet | Node-RED fut | Érvénytelen JSON vagy nem numerikus `temperature` küldése | A function node eldobja az üzenetet, a dashboard nem omlik össze | Megfelelt | **PASS** |
| **T-07** | Szenzorhiba kezelése | ESP32 fut | DHT12 adatkábelének lehúzása (`NaN` érték) | Soros monitoron hibaüzenet jelenik meg, téves relékapcsolás nem történik | Megfelelt | **PASS** |
| **T-08** | Wi-Fi / MQTT kapcsolat megszakadása | Rendszer online | Wi-Fi hotspot kikapcsolása, szenzor felmelegítése 29 °C-ra | Az ESP32 lokálisan bekapcsolja a relét és puffereli a méréseket | Megfelelt | **PASS** |
| **T-09** | Kapcsolat helyreállítása és szinkron | Offline pufferben tárolt adatok | Wi-Fi hotspot visszakapcsolása | Az ESP32 újracsatlakozik és kiküldi a pufferelt adatokat (`buffered: true`) | Megfelelt | **PASS** |
| **T-10** | Jogosulatlan hozzáférés vizsgálata | Publikus HiveMQ bróker | Idegen kliensről üzenet küldése a topicra | A rendszer feldolgozza (ismert korlátozás: nincs TLS/hitelesítés) | Dokumentált korlátozás | **FAIL (Ismert)** |

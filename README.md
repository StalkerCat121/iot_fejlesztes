# ThermoGuard IoT – Intelligens Hőmérséklet-felügyelet és Szellőztetésvezérlés

## 1. A projekt rövid összefoglalása
Nyári kánikulában a zárt terek (például kutyaház, kisállat-tartó helyiség vagy garázs) hőmérséklete gyorsan veszélyes szintre emelkedhet. A ThermoGuard IoT egy ESP32 mikrokontrollerre és Node-RED felületre épülő környezetfelügyeleti rendszer, amely folyamatosan méri a hőmérsékletet, hiszterézis-szabályozással automatikusan vezérli a hűtőventilátort, és valós idejű távfelügyeletet biztosít kisállattartók és otthoni felhasználók számára.

## 2. Csapattagok adatai (Csapatnév: Szégyentelenek)

| Név | Neptun-kód | Fő felelősségi terület |
| Matyi József István | BF961Z | ESP32 firmware, edge logika, offline pufferelés |
| Tóth József Áron | DA9VAA | | Hardver összeállítás, szenzor- és relébekötés, tesztelés |
| Németh Máté | VE1TSQ | MQTT architektúra, Node-RED flow és dashboard, dokumentáció |


## 3. Funkcionális követelmények
 Szenzoros adatgyűjtés: Hőmérséklet mérése 5 másodpercenként DHT12 digitális szenzorral, 5 elemű mozgóátlag-szűréssel.
 Aktuátorvezérlés: 5V-os relé modulon keresztüli ventilátor-kapcsolás, valamint piros/zöld lokális állapotjelző LED-ek vezérlése.
 Megjelenítés: Valós idejű mérőóra (gauge), idősoros trendgrafikon és riasztási státusz megjelenítése Node-RED Dashboardon.
 Automatizált szabályok:
  1. Ha a szűrt hőmérséklet meghaladja a 28,0 °C-ot és nincs manuális felülbírálás, bekapcsol a relé és a piros LED.
  2. Aktív hűtés mellett, ha a hőmérséklet 26,0 °C alá esik, kikapcsol a relé és visszakapcsol a zöld LED.
  3. Ha a hőmérséklet aktív hűtés mellett is 15 percen keresztül 28,0 °C felett marad, a Node-RED szerver kritikus riasztási eseményt naplóz.
 Távoli vezérlés: A dashboardról küldött MQTT parancsokkal (`ON`, `OFF`, `AUTO`) azonnali kézi beavatkozás vagy visszatérés automata üzemmódba.
 Hibakezelés és offline működés: Nem blokkoló hálózatkezelés, `NaN` szenzorhiba-detektálás, valamint 50 elemű körkörös offline telemetria-puffer, amely a kapcsolat helyreállásakor automatikusan szinkronizál.

## 4. Rendszerarchitektúra

```mermaid
flowchart LR
    DHT[DHT12 Szenzor] -->|Digitális jel| ESP[ESP32 Edge Kontroller]
    ESP -->|GPIO 25,26,27| ACT[Relé + Ventilátor + LED-ek]
    ESP <-->|MQTT TCP 1883| BROKER((HiveMQ MQTT Broker))
    BROKER <-->|MQTT Subscribe/Publish| NR[Node-RED Szerver]
    NR --> DASH[Node-RED Dashboard]
```

 Adatút (Szenzor → Dashboard): `DHT12 → ESP32 (mozgóátlag szűrés + JSON csomagolás) → MQTT Broker (thermoguard/room1/temperature) → Node-RED → Dashboard`.
 Parancsút (Dashboard → Aktuátor): `Node-RED Dashboard gombok → MQTT Broker (thermoguard/room1/actuator) → ESP32 mqttCallback() → Relé és LED-ek`.
 Edge vs. Cloud szerepek: Az ESP32 (Edge) végzi a kritikus valós idejű hiszterézis-szabályozást és az offline adatok pufferelését; a Node-RED (Cloud/Szerver) a vizualizációért, a kézi felülbírálásért és a 15 perces tartós túlmelegedés naplózásáért felel.

## 5. Felhasznált technológiák
 Hardver: ESP32 DevKit V1, DHT12 hőmérséklet- és páratartalom-szenzor, 5V-os relé modul, 5V DC ventilátor, piros és zöld LED (220 Ω előtét-ellenállásokkal).
 Firmware környezet: Arduino Framework / PlatformIO (`WiFi.h`, `PubSubClient`, `Adafruit DHT sensor library`).
 Protokoll: MQTT v3.1.1 (JSON payload formátum, TCP 1883-as port).
 MQTT Broker: `broker.hivemq.com` (publikus tesztbróker) vagy helyi Mosquitto konténer.
 Szerver és Dashboard: Node-RED (`node-red-dashboard`), Docker & Docker Compose.

## 6. Telepítési és indítási útmutató

### Előfeltételek
 Docker és Docker Compose (vagy helyileg telepített Node.js v18+ és Node-RED)
 PlatformIO IDE (VS Code bővítmény) vagy Arduino IDE

### 1. Konfiguráció előkészítése
```bash
cp .env.example .env
cp firmware/src/secrets.example.h firmware/src/secrets.h
```
Nyisd meg a `firmware/src/secrets.h` fájlt, és add meg a saját Wi-Fi hálózatod nevét (`WIFI_SSID`) és jelszavát (`WIFI_PASSWORD`).

### 2. Node-RED indítása Dockerrel
```bash
cd docker
docker compose up -d
```
Nyisd meg a Node-RED szerkesztőt a `http://localhost:1880` címen, majd a jobb felső menüből (Import / `Ctrl+I`) importáld a `node-red/flows.json` fájlt, és kattints a Deploy gombra.

### 3. Firmware feltöltése az ESP32-re
```bash
cd firmware
pio run --target upload
pio device monitor
```
(Arduino IDE esetén nevezd át a `main.cpp` fájlt `firmware.ino`-ra, telepítsd a `PubSubClient` és `DHT sensor library` könyvtárakat, majd töltsd fel a kódot.)

### 4. Leállítás és újraindítás
```bash
cd docker
docker compose down      # Leállítás
docker compose restart   # Újraindítás
```

## 7. Gyors kipróbálási útvonal
1. Indítsd el a Node-RED konténert (`docker compose up -d`) és töltsd be a `node-red/flows.json` fájlt.
2. Nyisd meg a Dashboard felületet: `http://localhost:1880/ui`.
3. Csatlakoztasd az ESP32-t tápellátásra, és figyeld a soros monitort (115200 baud): 10 másodpercen belül megjelenik az `MQTT elkuldve: {"temperature": ...}` üzenet.
4. A Dashboardon ellenőrizd, hogy frissül a hőmérséklet mérőóra és a grafikon.
5. Kattints a Hűtés BE gombra a Dashboardon: az ESP32-n azonnal kigyullad a piros LED, kattan a relé, és az állapot szöveg `AKTÍV (Ventilátor BE) | Kézi felülbírálás`-ra vált.
6. Kattints az AUTO (Edge) gombra a visszatéréshez.

## 8. Ismert korlátozások és továbbfejlesztési lehetőségek
 Titkosítás hiánya: A publikus HiveMQ brókeren titkosítatlan TCP (1883) kapcsolat fut; éles környezetben TLS (8883) és felhasználónév/jelszó alapú hitelesítés szükséges.
 RAM-alapú offline puffer: Az offline mérési adatok az ESP32 memóriájában tárolódnak (max. 50 mérés), így áramszünet esetén a még el nem küldött puffer törlődik (továbbfejlesztés: SPIFFS/LittleFS flash alapú tárolás).
 Páratartalom feldolgozása: A DHT12 szenzor páratartalom-értéke jelenleg nincs publikálva a JSON üzenetben, a következő verzióban bővíthető a hőérzet (Heat Index) számításával.

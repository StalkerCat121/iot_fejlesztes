# Rendszerarchitektúra dokumentáció

## 1. Teljes rendszer blokkdiagram (Mermaid forrás)

```mermaid
flowchart TB
    subgraph Edge ["Edge Réteg (ESP32 DevKit V1)"]
        S[DHT12 Szenzor<br/>GPIO 4] --> F[Mozgóátlag szűrő<br/>5 minta]
        F --> L{Hiszterézis logika<br/>BE > 28°C / KI < 26°C}
        L --> R[5V Relé + Ventilátor<br/>GPIO 26]
        L --> LED[Zöld / Piros LED<br/>GPIO 25, 27]
        F --> BUF[Körkörös Offline Puffer<br/>max. 50 mérés]
    end

    subgraph Transport ["Kommunikációs Réteg"]
        MQTT((HiveMQ MQTT Broker<br/>TCP 1883))
    end

    subgraph Cloud ["Szerver és Vizualizáció (Node-RED)"]
        IN[MQTT In<br/>thermoguard/room1/temperature] --> UI1[Gauge & Trend Chart]
        IN --> ALM{15 perces riasztás<br/>> 28°C + hűtés aktív}
        ALM --> LOG[Szerver hibanapló + UI riasztás]
        BTN[Vezérlőgombok<br/>ON / OFF / AUTO] --> OUT[MQTT Out<br/>thermoguard/room1/actuator]
    end

    BUF <-->|JSON Telemetria| MQTT
    MQTT <--> IN
    OUT -->|Parancs| MQTT
    MQTT -->|Callback| L
```

## 2. Online, offline és helyreállítási működés
* **Online üzemmód:** Az ESP32 5 másodpercenként mér, lokálisan kiértékeli a hőmérsékletet, és 10 másodpercenként JSON formátumban publikálja a telemetriát az MQTT brókerre. A Node-RED azonnal megjeleníti az adatokat és figyeli a 15 perces tartós túlmelegedést.
* **Offline üzemmód (Wi-Fi vagy bróker kiesés):** A `handleNetwork()` nem blokkoló felépítése miatt a lokális mérés és a relévezérlés megszakítás nélkül folytatódik. A hálózat hiányában el nem küldhető mérési rekordok az ESP32 `offlineBuffer` körkörös tömbjébe kerülnek.
* **Helyreállítási (szinkronizációs) üzemmód:** Amint a Wi-Fi és az MQTT kapcsolat helyreáll, a `flushOfflineBuffer()` függvény sorrendben (FIFO) publikálja az elmentett méréseket `"buffered": true` jelzővel, majd a rendszer visszatér a normál ütemezett küldéshez.

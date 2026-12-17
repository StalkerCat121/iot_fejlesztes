# Kommunikációs interfészek (MQTT)

## 1. MQTT Topic hierarchia

| Topic | Irány | QoS | Retained | Tartalom |
| :--- | :--- | :---: | :---: | :--- |
| `thermoguard/room1/temperature` | ESP32 → Node-RED | 0 | `false` | Szűrt hőmérséklet, hűtési állapot és üzemmód |
| `thermoguard/room1/actuator` | Node-RED → ESP32 | 0 | `false` | Távoli vezérlési parancs (`ON`, `OFF`, `AUTO`) |

## 2. Üzenetformátumok (Payload példák)

### Telemetria üzenet (Normál online küldés)
**Topic:** `thermoguard/room1/temperature`
```json
{
  "temperature": 27.45,
  "cooling": false,
  "mode": "AUTO"
}
```

### Telemetria üzenet (Offline pufferből történő visszaszinkronizálás)
**Topic:** `thermoguard/room1/temperature`
```json
{
  "temperature": 28.60,
  "cooling": true,
  "mode": "AUTO",
  "buffered": true
}
```

### Aktuátor vezérlőparancs
**Topic:** `thermoguard/room1/actuator` (nyers szöveges payload)
* `"ON"` – Hűtés azonnali bekapcsolása (`MANUAL` módba váltás)
* `"OFF"` – Hűtés azonnali leállítása (`MANUAL` módba váltás)
* `"AUTO"` – Visszatérés a lokális 28 °C / 26 °C hiszterézis szabályozáshoz

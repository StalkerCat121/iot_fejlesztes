# Firmware – ESP32 Edge Kontroller

## Konfiguráció
1. Másold le a `src/secrets.example.h` fájlt `src/secrets.h` néven.
2. Írd be a Wi-Fi hálózat nevét (`WIFI_SSID`) és jelszavát (`WIFI_PASSWORD`).

## Függőségek
* `knolleary/PubSubClient` (^2.8)
* `adafruit/DHT sensor library` (^1.4.6)
* `adafruit/Adafruit Unified Sensor` (^1.1.14)

## Fordítás és feltöltés
* **PlatformIO:** `pio run --target upload`
* **Soros monitor:** `115200 baud`

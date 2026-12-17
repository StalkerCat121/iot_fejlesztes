# Hardverdokumentáció és BOM (Alkatrészjegyzék)

## 1. Alkatrészjegyzék (BOM)

| Alkatrész | Típus / Specifikáció | Mennyiség | Szerep a rendszerben |
| :--- | :--- | :---: | :--- |
| Fejlesztőpanel | ESP32 DevKit V1 (30 pines) | 1 db | Edge mikrokontroller, Wi-Fi kommunikáció |
| Szenzor | DHT12 digitális hőmérséklet- és páratartalom-szenzor | 1 db | Környezeti hőmérséklet mérése |
| Meghajtó modul | 1 csatornás 5V-os optocsatolós relé modul (Active LOW) | 1 db | Ventilátor galvanikusan leválasztott kapcsolása |
| Aktuátor | 5V DC axiális ventilátor | 1 db | Szellőztetés / hűtés fizikai megvalósítása |
| Visszajelző LED-ek | 5 mm-es piros és zöld LED + 2 db 220 Ω ellenállás | 2 db | Helyi vizuális állapotjelzés |
| Kábelezés és próbapanel | Breadboard + DuPont jumper kábelek | 1 szett | Prototípus összeállítása |

## 2. GPIO-kiosztás és bekötés

| ESP32 Pin | Komponens lába | Megjegyzés |
| :--- | :--- | :--- |
| `3V3` | DHT12 `VCC` | 3.3V tápellátás |
| `GND` | DHT12 `GND`, Relé `GND`, LED-ek katódja | Közös testpont |
| `GPIO 4` | DHT12 `DATA` | 4.7 kΩ – 10 kΩ felhúzó ellenállással |
| `VIN` (5V) | Relé `VCC` | 5V tápellátás USB-ről a relé tekercsének |
| `GPIO 26` | Relé `IN` | Vezérlőjel (`LOW` = relé behúz) |
| `GPIO 25` | Zöld LED anód (220 Ω-on keresztül) | Normál működés jelzése |
| `GPIO 27` | Piros LED anód (220 Ω-on keresztül) | Aktív hűtés / riasztás jelzése |

## 3. Tápellátás és érintésvédelmi megfontolások
* A teljes prototípus **5V-os törpefeszültségről** (USB tápegységről) üzemel, így nincs jelen életveszélyes 230V-os hálózati feszültség.
* Az optocsatolós relé modul galvanikusan elválasztja a ventilátor áramkörét az ESP32 GPIO kimenetétől, megvédve a mikrokontrollert az induktív visszarúgástól.

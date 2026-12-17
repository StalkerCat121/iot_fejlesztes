# Demonstrációs forgatókönyv (Élő bemutatóhoz)

## 1. Előkészítés (A bemutató előtt 5 perccel)
1. Node-RED indítása: `cd docker && docker compose up -d`.
2. Böngészőben két fül megnyitása: `http://localhost:1880` (Flow nézet) és `http://localhost:1880/ui` (Dashboard).
3. *(Opcionális tesztgyorsítás)*: A Node-RED flow-ban a 15 perces késleltetés node időzítésének átállítása `15 seconds`-ra, hogy élőben is bemutatható legyen a riasztási esemény.
4. ESP32 csatlakoztatása USB-n, Arduino/PlatformIO soros monitor megnyitása (`115200 baud`).

## 2. Bemutató menete (Lépésről lépésre)
1. Online mérés és vizualizáció: Megmutatjuk a soros monitoron a 5 mp-es szűrt mérést, és a Dashboardon a 10 mp-enként frissülő mérőórát és grafikont.
2. Automatizált edge döntés (Hiszterézis): Kézzel vagy hajszárítóval felmelegítjük a DHT12 szenzort 28 °C fölé → kattan a relé, kigyullad a piros LED, a Dashboardon az állapot `AKTÍV`-ra vált.
3. Tartós túlmelegedés riasztás: Megvárjuk a beállított időzítőt (15 mp tesztmódban) → a Dashboardon pirossal megjelenik a `KRITIKUS RIASZTÁS` üzenet, a Node-RED Debug ablakában pedig a szerver oldali hibanapló.
4. Távoli kézi vezérlés: A Dashboardon megnyomjuk a Hűtés KI, majd a Hűtés BE, végül az AUTO (Edge) gombot, bemutatva az azonnali visszacsatolást.
5. Offline működés és szinkronizálás: Kikapcsoljuk a Wi-Fi hotspotot → a soros monitoron látszik, hogy a relévezérlés továbbra is működik, az adatok pedig az `offlineBuffer`-be kerülnek. Visszakapcsolva a Wi-Fi-t, az ESP32 azonnal visszaszinkronizálja a tárolt méréseket.

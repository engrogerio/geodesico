# Centimeter-Precision Measurements on Large Areas

Summary of the conversation, in order, plus a final section on boards that work with an [ESP32](#6-glossary-of-abbreviations "Espressif microcontroller family with WiFi and Bluetooth").

> Hover over an abbreviation to see what it means, or click it to jump to the glossary.

---

## 1. What do I need to make cm-precision measurements on a big area?

### RTK GNSS (most common for open areas)
- A dual-frequency, multi-constellation receiver (u-blox [ZED-F9P](#6-glossary-of-abbreviations "u-blox multi-band GNSS receiver module") boards are the popular low-cost choice) and a decent survey-grade or ground-plane antenna. The antenna matters as much as the receiver.
- Corrections from a base station you set up yourself, or from an [NTRIP](#6-glossary-of-abbreviations "Networked Transport of RTCM via Internet Protocol") caster. In Brazil, the [IBGE](#6-glossary-of-abbreviations "Instituto Brasileiro de Geografia e Estatística") [RBMC](#6-glossary-of-abbreviations "Rede Brasileira de Monitoramento Contínuo") network offers real-time corrections, and some commercial networks exist too.
- Expect about 1-2 cm horizontal and 2-3 cm vertical, as long as the baseline to the base stays under roughly 10-20 km and you have a clear sky view.
- If you don't need real-time results, [PPK](#6-glossary-of-abbreviations "Post-Processed Kinematic") (post-processing) gives similar accuracy and is more forgiving of link dropouts.

### Total station
- Millimeter accuracy, but it needs line of sight and a prism. It works well for smaller areas or where [GNSS](#6-glossary-of-abbreviations "Global Navigation Satellite System") is blocked by trees or buildings.

### Drone mapping
- An [RTK](#6-glossary-of-abbreviations "Real-Time Kinematic")/PPK drone plus a few ground control points gives about 2-5 cm for surfaces and terrain. This is the efficient way to cover large areas, but it measures surfaces, not specific points.

### LiDAR (aerial or terrestrial scanner)
- About 2-5 cm for terrain and structure geometry, and it can see through gaps in vegetation, but it is the most expensive option.

### What to watch out for
- Multipath and canopy cover degrade [GNSS](#6-glossary-of-abbreviations "Global Navigation Satellite System") quickly, so under trees you'll often fall back to a total station or lower accuracy.
- Use one consistent reference frame ([SIRGAS 2000](#6-glossary-of-abbreviations "Sistema de Referência Geocêntrico para as Américas") in Brazil).
- Averaging time and a stable pole or tripod make a real difference at the cm level.
- [UWB](#6-glossary-of-abbreviations "Ultra-Wideband") and similar radio systems are usually 10-30 cm in practice, so they don't reliably reach cm accuracy over large areas.

---

## 2. Is it a good idea to build the devices myself with an ESP32 + a precision GPS board?

Yes, if you need several units or want to learn the system. If you only need one or two, a ready-made product is often the better deal.

### How the pieces fit together
- The [ESP32](#6-glossary-of-abbreviations "Espressif microcontroller family with WiFi and Bluetooth") doesn't do the positioning. The [GNSS](#6-glossary-of-abbreviations "Global Navigation Satellite System") module (u-blox [ZED-F9P](#6-glossary-of-abbreviations "u-blox multi-band GNSS receiver module"), or cheaper options like the Quectel LC29H or Unicore UM980) does all the cm-level work.
- The [ESP32](#6-glossary-of-abbreviations "Espressif microcontroller family with WiFi and Bluetooth") is the host. It handles the [NTRIP](#6-glossary-of-abbreviations "Networked Transport of RTCM via Internet Protocol") connection over WiFi or a cellular modem, passes the correction data ([RTCM](#6-glossary-of-abbreviations "Radio Technical Commission for Maritime Services (correction message standard)")) to the module, and logs or transmits the positions.
- Boards like the SparkFun [ZED-F9P](#6-glossary-of-abbreviations "u-blox multi-band GNSS receiver module") breakout or ArduSimple simpleRTK2B pair well with an [ESP32](#6-glossary-of-abbreviations "Espressif microcontroller family with WiFi and Bluetooth"). The SparkFun [RTK](#6-glossary-of-abbreviations "Real-Time Kinematic") Facet/Torch products are essentially this build, already finished.

### Why DIY makes sense
- A rover costs roughly US$200-400 in parts, versus several thousand for commercial survey gear. The savings add up with multiple units.
- It's very customizable: you control the logging, power, sensors and data transmission.
- The accuracy is the same as commercial gear, because it's the same chip class.

### Where it gets hard
- **Antenna:** a cheap patch antenna can cost you several cm. Use a proper multi-band antenna with a ground plane. This is the biggest factor.
- **Corrections:** you need a base station, an [NTRIP](#6-glossary-of-abbreviations "Networked Transport of RTCM via Internet Protocol") caster or the [RBMC](#6-glossary-of-abbreviations "Rede Brasileira de Monitoramento Contínuo") network, plus connectivity in the field. For remote areas, a [LoRa](#6-glossary-of-abbreviations "Long Range low-power radio") or [UHF](#6-glossary-of-abbreviations "Ultra High Frequency") radio link from your own base works well.
- **Power:** the F9P draws ~100 mA or more, so continuous operation needs a real battery or solar plan.
- **Enclosure and mounting:** weatherproofing and a rigid mount matter, since antenna movement shows up directly in your data.
- **Time and debugging:** configuring the [UBX](#6-glossary-of-abbreviations "u-blox binary protocol") settings, [RTCM](#6-glossary-of-abbreviations "Radio Technical Commission for Maritime Services (correction message standard)") flow and fix handling takes some effort. It's doable, but it's not plug-and-play.

### A useful fallback
Instead of real-time corrections, log raw [UBX](#6-glossary-of-abbreviations "u-blox binary protocol") data on each unit and post-process it ([PPK](#6-glossary-of-abbreviations "Post-Processed Kinematic")) with [RTKLIB](#6-glossary-of-abbreviations "RTK Library (open-source post-processing software)") against a base or [RBMC](#6-glossary-of-abbreviations "Rede Brasileira de Monitoramento Contínuo") data. This gets around the connectivity problem and often gives better results than flaky live corrections.

---

## 3. How does the measurement work? Do I need several devices at once?

### How the measurement works
- A [GNSS](#6-glossary-of-abbreviations "Global Navigation Satellite System") receiver measures distances to satellites using the signal's timing. Alone, it's accurate to about 1-3 m, because of atmospheric delays and satellite clock and orbit errors.
- Those errors are almost identical for two receivers that are close together. So a second receiver at a known position (the base) measures the errors, and the correction goes to the receiver you're moving (the rover).
- The rover also uses the carrier phase of the signal, which is much finer than the code timing. That's what gets you down to 1-2 cm.
- The base can be your own receiver on a fixed point, or a remote station reached over the internet ([NTRIP](#6-glossary-of-abbreviations "Networked Transport of RTCM via Internet Protocol")), such as the [IBGE](#6-glossary-of-abbreviations "Instituto Brasileiro de Geografia e Estatística") [RBMC](#6-glossary-of-abbreviations "Rede Brasileira de Monitoramento Contínuo") network.

### Can one device do it?
Yes, in two ways:
- **Live ([RTK](#6-glossary-of-abbreviations "Real-Time Kinematic") via [NTRIP](#6-glossary-of-abbreviations "Networked Transport of RTCM via Internet Protocol")):** one rover gets corrections over the internet from a remote base. You walk to each point, wait for a "fixed" status, average for a few seconds to a minute, and record. This needs cellular or WiFi in the field.
- **Post-processed ([PPK](#6-glossary-of-abbreviations "Post-Processed Kinematic")):** one device logs raw data at each point, with no connectivity needed. Later, you process it against [RBMC](#6-glossary-of-abbreviations "Rede Brasileira de Monitoramento Contínuo") data or another base's logs.

The catch is that the base station must be close enough, ideally under 10-20 km. If the nearest [RBMC](#6-glossary-of-abbreviations "Rede Brasileira de Monitoramento Contínuo") station is farther, accuracy degrades and fix times grow, and that's when a second device as your own base helps.

### When you need more than one
- **Your own base plus a rover:** two devices, when there's no nearby network station or no internet in the field.
- **Several rovers:** only when you need positions at the same moment, for example to see how multiple points move together over time (displacement monitoring). With one device, you can't tell whether differences between points are real or just changes that happened between visits.

### How many do you need?
1. **Static points (a survey, a map):** 1 rover, plus corrections (network or your own base).
2. **Points that move or change over time, measured separately:** 1 rover, revisiting each point. This works if the change is slow compared with your revisit interval.
3. **Simultaneous, continuous monitoring:** one permanent unit per point, plus a base (or network corrections).

---

## 4. How can the distance between two points vary over time?

Distance between two points changes when at least one of them moves relative to the other. There are two kinds of causes: real movement and measurement noise.

### Real movement
- **Wind and vibration:** a tree, tower, bridge or building sways back and forth, so the distance between a point on it and a fixed point changes in seconds (cm to tens of cm for a tree, mm for a stiff structure).
- **Ground deformation:** landslides, slope creep, soil settling or swelling after rain move points apart slowly (mm per day to cm per year).
- **Thermal expansion:** structures like bridges, dams and pipelines grow and shrink with temperature, usually by mm.
- **Loads:** water level in a reservoir, a heavy vehicle or stored material can deflect a structure.
- **Tectonics:** plates move mm to cm per year, which is why [GNSS](#6-glossary-of-abbreviations "Global Navigation Satellite System") reference frames are tied to a specific date.
- **Anything that's being pushed or pulled:** a leaning trunk, a retaining wall, a pile of soil.

### Apparent change (noise)
- [GNSS](#6-glossary-of-abbreviations "Global Navigation Satellite System") has an error of 1-2 cm even at its best, and it fluctuates from one reading to the next. Two readings of a stationary point can differ by that much.
- Changes in satellite geometry, multipath (signals bouncing off nearby surfaces), and atmospheric conditions can shift the solution slightly over minutes to hours.
- Moving the antenna slightly or not leveling the pole also looks like movement.

### Why this matters for simultaneity
If you visit point A, then point B, a few minutes later, and the distance between them is different from last time, you can't tell whether the points moved or whether the measurement conditions changed in between. Measuring both at the same moment cancels most of the shared error, so what's left is much closer to the real relative movement.

If the movement you care about is slow (days or weeks) and larger than the noise (several cm), one device visiting each point is enough. If it's fast (seconds to minutes, like sway) or small (mm), you need simultaneous units, and often a better setup than basic [GNSS](#6-glossary-of-abbreviations "Global Navigation Satellite System").

---

## 5. Measuring big land areas and drawing a map

For this use case, a single [RTK](#6-glossary-of-abbreviations "Real-Time Kinematic") rover is enough, since the points don't move and you can visit them one after another.

### Basic workflow
1. **Get corrections.** Use an [NTRIP](#6-glossary-of-abbreviations "Networked Transport of RTCM via Internet Protocol") service ([IBGE](#6-glossary-of-abbreviations "Instituto Brasileiro de Geografia e Estatística") [RBMC](#6-glossary-of-abbreviations "Rede Brasileira de Monitoramento Contínuo") if a station is within ~20 km, or a commercial network) if you have cellular coverage in the field. If not, log raw data and post-process ([PPK](#6-glossary-of-abbreviations "Post-Processed Kinematic")), or set up your own base.
2. **Walk the boundary or the features you want to map.** At each point, wait for a fixed [RTK](#6-glossary-of-abbreviations "Real-Time Kinematic") solution, then record the position. Corners and direction changes are the important points. For long straight edges, a point every few meters is enough.
3. **Continuous mode for boundaries or paths:** you can also log a track while walking at a steady pace, which gives you a point every second or so, and it's faster than stopping at each point.
4. **Export** the points as [CSV](#6-glossary-of-abbreviations "Comma-Separated Values"), [GPX](#6-glossary-of-abbreviations "GPS Exchange Format") or similar, and load them into [QGIS](#6-glossary-of-abbreviations "Quantum GIS (free mapping software)") (free), which draws the polygons, calculates area and perimeter, and lets you put them over satellite imagery.

### Practical tips
- Hold the antenna on a pole at constant height and keep it vertical (a bubble level helps). A tilted pole is a common source of several cm of error.
- Record only when the receiver reports an [RTK](#6-glossary-of-abbreviations "Real-Time Kinematic") fixed status. A "float" solution can be off by tens of cm.
- Use [SIRGAS 2000](#6-glossary-of-abbreviations "Sistema de Referência Geocêntrico para as Américas") and a projected system like [UTM](#6-glossary-of-abbreviations "Universal Transverse Mercator") zone 22S or 23S for your area, so distances and areas are correct in [QGIS](#6-glossary-of-abbreviations "Quantum GIS (free mapping software)").
- Mark a few control points you can re-measure later to check your accuracy.

### What a DIY unit needs for this
[ESP32](#6-glossary-of-abbreviations "Espressif microcontroller family with WiFi and Bluetooth"), [ZED-F9P](#6-glossary-of-abbreviations "u-blox multi-band GNSS receiver module") (or similar) board, a good multi-band antenna on a pole, a power bank, and a phone or the [ESP32](#6-glossary-of-abbreviations "Espressif microcontroller family with WiFi and Bluetooth") itself logging to an SD card. A cellular modem or phone hotspot provides the [NTRIP](#6-glossary-of-abbreviations "Networked Transport of RTCM via Internet Protocol") link.

### Alternative for really large areas
If the area is many hectares and walking it all would take too long, a drone with [RTK](#6-glossary-of-abbreviations "Real-Time Kinematic")/PPK and a few ground control points maps everything with 2-5 cm accuracy, producing an orthophoto and elevation model. You'd still use your [GNSS](#6-glossary-of-abbreviations "Global Navigation Satellite System") rover to survey the control points.

---

## 6. Glossary of abbreviations

### Positioning concepts

| Abbreviation | Meaning | What it's used for |
|---|---|---|
| **GNSS** | Global Navigation Satellite System | The general term for satellite positioning (GPS, GLONASS, Galileo, BeiDou). Multi-constellation receivers use all of them for better accuracy. |
| **GPS** | Global Positioning System | The US satellite system. People often use the word for GNSS in general. |
| **RTK** | Real-Time Kinematic | Gets cm accuracy live by using the signal's carrier phase plus corrections from a base. |
| **PPK** | Post-Processed Kinematic | The same idea as RTK, but the correction is applied after the survey from logged data. It needs no live connection. |
| **PPP** | Precise Point Positioning | Cm to dm accuracy from one receiver using precise satellite orbit data, with no base, but it needs long convergence times. |
| **Fixed / Float** | RTK solution states | *Fixed* is the cm-accurate result. *Float* is a less certain result (tens of cm) that you shouldn't record. |
| **Base / Rover** | Roles of the receivers | The base sits at a known point and produces corrections. The rover is the one you move to measure points. |

### Corrections and networks

| Abbreviation | Meaning | What it's used for |
|---|---|---|
| **NTRIP** | Networked Transport of RTCM via Internet Protocol | Sends correction data from a base station to your rover over the internet. |
| **Caster** | NTRIP caster | The server that distributes the corrections to many users. |
| **RTCM** | Radio Technical Commission for Maritime Services | The standard message format for correction data sent to the receiver. |
| **RBMC** | Rede Brasileira de Monitoramento Contínuo | Brazil's network of permanent GNSS base stations, which provides free corrections and data. |
| **IBGE** | Instituto Brasileiro de Geografia e Estatística | The Brazilian agency that runs RBMC and the national reference frame. |
| **CORS** | Continuously Operating Reference Station | The general term for permanent base stations like those in RBMC. |
| **RINEX** | Receiver Independent Exchange Format | The standard file format for raw GNSS observations, used in post-processing (PPK/PPP). |

### Coordinates and maps

| Abbreviation | Meaning | What it's used for |
|---|---|---|
| **SIRGAS 2000** | Sistema de Referência Geocêntrico para as Américas | The official reference frame in Brazil. Keeping everything in it avoids offset errors. |
| **UTM** | Universal Transverse Mercator | A projected coordinate system in meters, so distances and areas calculate correctly. Your area likely falls in zone 22S or 23S. |
| **WGS84** | World Geodetic System 1984 | The reference frame GPS uses natively. It's close to SIRGAS 2000 for most purposes. |
| **QGIS** | Quantum GIS | Free mapping software where you load points, draw polygons and measure areas. |
| **GIS** | Geographic Information System | Software and data for working with maps and spatial data. |
| **GCP** | Ground Control Point | A surveyed marker on the ground that ties drone or LiDAR data to real coordinates. |

### File formats and protocols

| Abbreviation | Meaning | What it's used for |
|---|---|---|
| **UBX** | u-blox binary protocol | The native data and configuration format of u-blox receivers like the ZED-F9P. |
| **NMEA** | National Marine Electronics Association (0183) | A standard text format for GNSS positions, readable by most software. |
| **CSV** | Comma-Separated Values | A simple table of points that opens in spreadsheets and QGIS. |
| **GPX** | GPS Exchange Format | A common file format for tracks and waypoints. |

### Hardware and radio

| Abbreviation | Meaning | What it's used for |
|---|---|---|
| **ESP32** | Espressif microcontroller family | The small board that connects to the internet, handles corrections and logs data. |
| **ZED-F9P** | u-blox GNSS module | The multi-band receiver chip that does the cm-level positioning. |
| **LoRa** | Long Range (radio) | A low-power, long-range radio link, good for sending corrections from your own base. |
| **UHF** | Ultra High Frequency | Radio band used by many commercial base-to-rover links. |
| **UWB** | Ultra-Wideband | Short-range radio positioning, typically 10-30 cm in practice. |
| **LiDAR** | Light Detection and Ranging | A laser scanner that measures distances and builds 3D models of terrain or structures. |

### Software

| Abbreviation | Meaning | What it's used for |
|---|---|---|
| **RTKLIB** | RTK Library | Free open-source software for post-processing (PPK) and RTK. |

---

## 7. Boards that work with an ESP32 for cm-level precision

The [ESP32](#6-glossary-of-abbreviations "Espressif microcontroller family with WiFi and Bluetooth") acts as the host (WiFi/cellular, [NTRIP](#6-glossary-of-abbreviations "Networked Transport of RTCM via Internet Protocol") client, logging), and the [GNSS](#6-glossary-of-abbreviations "Global Navigation Satellite System") board below provides the actual cm-level positioning. Most connect to the [ESP32](#6-glossary-of-abbreviations "Espressif microcontroller family with WiFi and Bluetooth") over [UART](#6-glossary-of-abbreviations "Universal Asynchronous Receiver-Transmitter (serial connection)") (serial) or [I2C](#6-glossary-of-abbreviations "Inter-Integrated Circuit (two-wire board connection)").

> Prices are rough estimates and change often, so check current prices before buying. Availability and exact models may also have changed.

### GNSS boards (the part that gives cm precision)

| Board / module | Chip | Notes | Rough price |
|---|---|---|---|
| **SparkFun GPS-RTK2 ([ZED-F9P](#6-glossary-of-abbreviations "u-blox multi-band GNSS receiver module"))** | u-blox [ZED-F9P](#6-glossary-of-abbreviations "u-blox multi-band GNSS receiver module") | The most popular choice. Qwiic/I2C and [UART](#6-glossary-of-abbreviations "Universal Asynchronous Receiver-Transmitter (serial connection)"), well documented, large community and many [ESP32](#6-glossary-of-abbreviations "Espressif microcontroller family with WiFi and Bluetooth") examples. | US$200-280 |
| **SparkFun GPS-RTK-SMA ([ZED-F9P](#6-glossary-of-abbreviations "u-blox multi-band GNSS receiver module"))** | u-blox [ZED-F9P](#6-glossary-of-abbreviations "u-blox multi-band GNSS receiver module") | Same chip, with an [SMA](#6-glossary-of-abbreviations "SubMiniature version A (antenna connector)") connector for a better external antenna. | US$250-300 |
| **ArduSimple simpleRTK2B (Budget / Lite)** | u-blox [ZED-F9P](#6-glossary-of-abbreviations "u-blox multi-band GNSS receiver module") | Good value, ships with options for antenna kits and radio links. Arduino-style headers. | US$150-250 |
| **ArduSimple simpleRTK2B Pro / Heading** | [ZED-F9P](#6-glossary-of-abbreviations "u-blox multi-band GNSS receiver module") (x2) | Two receivers for heading (direction) as well as position. Useful for vehicles and machines. | US$300+ |
| **u-blox C099-F9P** | [ZED-F9P](#6-glossary-of-abbreviations "u-blox multi-band GNSS receiver module") | The official u-blox application board. More expensive, but a solid reference design. | US$250-300 |
| **Quectel LC29H (DA / EA) boards** | Quectel LC29H | Cheaper dual-band [RTK](#6-glossary-of-abbreviations "Real-Time Kinematic"), cm-level in good conditions. Waveshare and other makers sell ready-to-use boards. Less documented than the F9P. | US$30-70 |
| **Unicore UM980 / UM982 boards** | Unicore | Multi-band, multi-constellation [RTK](#6-glossary-of-abbreviations "Real-Time Kinematic") at a lower price. The UM982 supports dual-antenna heading. Fewer [ESP32](#6-glossary-of-abbreviations "Espressif microcontroller family with WiFi and Bluetooth") examples. | US$80-200 |
| **u-blox ZED-F9R / ZED-X20P** | u-blox | The F9R adds dead reckoning for vehicles. The X20P is the newer all-band generation, and it costs more. | US$200+ |
| **Septentrio mosaic-X5 boards** | Septentrio | High-end performance and robustness, but a much higher price. | US$500+ |

### Finished ESP32-based RTK products (no assembly)

| Product | Notes |
|---|---|
| **SparkFun [RTK](#6-glossary-of-abbreviations "Real-Time Kinematic") Facet / Facet L-Band** | A ruggedized rover with an [ESP32](#6-glossary-of-abbreviations "Espressif microcontroller family with WiFi and Bluetooth") inside, built-in Bluetooth/WiFi and [NTRIP](#6-glossary-of-abbreviations "Networked Transport of RTCM via Internet Protocol") support. A ready-made version of the DIY build. |
| **SparkFun [RTK](#6-glossary-of-abbreviations "Real-Time Kinematic") Torch** | A compact pole-mounted rover with a tilt-compensating design. |
| **SparkFun [RTK](#6-glossary-of-abbreviations "Real-Time Kinematic") Postcard / Express** | A board with the [ESP32](#6-glossary-of-abbreviations "Espressif microcontroller family with WiFi and Bluetooth") and [ZED-F9P](#6-glossary-of-abbreviations "u-blox multi-band GNSS receiver module") already combined, for your own enclosure. |

### ESP32 boards to pair with them

| Board | Why it's useful |
|---|---|
| **[ESP32](#6-glossary-of-abbreviations "Espressif microcontroller family with WiFi and Bluetooth") DevKit (generic)** | The cheapest starting point. WiFi [NTRIP](#6-glossary-of-abbreviations "Networked Transport of RTCM via Internet Protocol") client, [UART](#6-glossary-of-abbreviations "Universal Asynchronous Receiver-Transmitter (serial connection)") to the [GNSS](#6-glossary-of-abbreviations "Global Navigation Satellite System") board, SD card logging. |
| **SparkFun [ESP32](#6-glossary-of-abbreviations "Espressif microcontroller family with WiFi and Bluetooth") Thing Plus** | Has a battery charger, Qwiic connector and a good fit with SparkFun [GNSS](#6-glossary-of-abbreviations "Global Navigation Satellite System") boards. |
| **LilyGO T-SIM7000G / T-A7670** | Has a built-in cellular modem, so [NTRIP](#6-glossary-of-abbreviations "Networked Transport of RTCM via Internet Protocol") works in the field without WiFi. |
| **Heltec WiFi [LoRa](#6-glossary-of-abbreviations "Long Range low-power radio") 32 (V3)** | Has a built-in [LoRa](#6-glossary-of-abbreviations "Long Range low-power radio") radio, so a base can send corrections to a rover over a long-range link. |
| **M5Stack (Core / Atom)** | Compact, with a screen and enclosure, good for quick field prototypes. |

### Antennas (as important as the board)

| Antenna | Notes |
|---|---|
| **u-blox ANN-MB (multi-band)** | A common, affordable choice for the F9P. Works best on a metal ground plane. |
| **ArduSimple survey-grade calibrated antennas** | Better phase-center stability, which matters at cm level. |
| **Tallysman multi-band antennas** | Higher quality, used in professional setups. |

### Suggested starting setups

- **Cheapest experiment:** [ESP32](#6-glossary-of-abbreviations "Espressif microcontroller family with WiFi and Bluetooth") DevKit + Quectel LC29H board + a multi-band antenna on a ground plane. Good for learning and for lower-stakes mapping.
- **Reliable DIY rover:** [ESP32](#6-glossary-of-abbreviations "Espressif microcontroller family with WiFi and Bluetooth") + SparkFun GPS-RTK2 or ArduSimple simpleRTK2B + ANN-MB antenna on a pole. The best-documented and best-supported route.
- **Field use without WiFi:** LilyGO T-SIM7000G (cellular) + [ZED-F9P](#6-glossary-of-abbreviations "u-blox multi-band GNSS receiver module") board, using [NTRIP](#6-glossary-of-abbreviations "Networked Transport of RTCM via Internet Protocol") from [RBMC](#6-glossary-of-abbreviations "Rede Brasileira de Monitoramento Contínuo") or a commercial network.
- **Your own base and rover:** two [ZED-F9P](#6-glossary-of-abbreviations "u-blox multi-band GNSS receiver module") boards, with Heltec [LoRa](#6-glossary-of-abbreviations "Long Range low-power radio") boards linking the base to the rover.
- **Just want it working:** a SparkFun [RTK](#6-glossary-of-abbreviations "Real-Time Kinematic") Facet or Torch, with no assembly.

### Tips before buying
- Buy a **dual-band** (L1/L2 or L1/L5) receiver. Single-band modules rarely reach reliable cm-level accuracy.
- Spend more on the **antenna and mounting** than on the [ESP32](#6-glossary-of-abbreviations "Espressif microcontroller family with WiFi and Bluetooth").
- Check that the board's [UART](#6-glossary-of-abbreviations "Universal Asynchronous Receiver-Transmitter (serial connection)") pins and voltage levels (3.3 V) are compatible with your [ESP32](#6-glossary-of-abbreviations "Espressif microcontroller family with WiFi and Bluetooth") before wiring.
- Confirm you can get corrections where you work ([RBMC](#6-glossary-of-abbreviations "Rede Brasileira de Monitoramento Contínuo") station distance, cellular signal) before choosing between live [RTK](#6-glossary-of-abbreviations "Real-Time Kinematic") and [PPK](#6-glossary-of-abbreviations "Post-Processed Kinematic").

## Links
  - https://rtklibexplorer.wordpress.com/2024/04/28/dual-frequency-rtk-for-less-than-60-with-the-quectel-lc29hea/
  - 
## Como Configurar o SW Maps no Celular

1. Ative o Roteador Wi-Fi no celular (com o nome e senha configurados no código) e ligue o ESP32.
2. Pareie o Bluetooth: Nas configurações de Bluetooth do Android, procure por Rover_RTK_LC29HEA e faça o pareamento (não pede senha).
3. Conecte no SW Maps:
	• Abra o aplicativo SW Maps e crie um novo projeto.
	• Toque no menu lateral (ou no ícone de antena) e selecione Bluetooth GNSS.
	• Escolha Rover_RTK_LC29HEA na lista.
	• Em Instrument Model, deixe selecionado Generic NMEA.
	• Informe a Instrument Height (altura do bastão até o centro da antena, ex.: 2.00 m) e toque em Connect.
4. Não ative o NTRIP dentro do SW Maps: Como o próprio ESP32 já está baixando as correções da RBMC-IP e injetando no LC29HEA, deixe a opção NTRIP Client do aplicativo desligada.
5. Confira o Status RTK: Abra a tela GNSS Status no SW Maps. Assim que a convergência terminar, o status mudará de Single → RTK Float → RTK Fixed, liberando a gravação dos vértices do perímetro com precisão centimétrica.
Para finalizar sua montagem de campo, me informe se precisa de ajuda com:
• A alimentação portátil ideal (ex.: uso de power bank ou baterias 18650 sem causar queda de tensão no ESP32)
• O passo a passo dentro do SW Maps para gravar o polígono do perímetro e exportar a área em KML/CSV

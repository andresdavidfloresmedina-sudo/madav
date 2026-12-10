# M.A.D.A.V. – App del detector anti-vapeo

**Módulo Avanzado Detector Anti-Vapeadores** · Equipo 11 · Grupo 5H · CBTis 122 (Chihuahua)

App web instalable (PWA) que se conecta por **Bluetooth** al ESP32 del M.A.D.A.V. y muestra en vivo:

| Dato | Unidad | Sensor |
|---|---|---|
| Polvo (partículas) | µg/m³ | Sharp GP2Y1010 |
| TVOC (químicos) | ppb | ENS160 |
| CO₂ equivalente | ppm | ENS160 |
| Calidad del aire | AQI 1–5 | ENS160 |
| Temperatura | °C | AHT21 |
| Humedad | % | AHT21 |

También trae un **croquis del plantel** para guardar lecturas por área y un **reporte** exportable a Excel.

## Instalar en el celular (Android)
1. Abre la página en **Google Chrome**.
2. Menú ⋮ → **Instalar app**.
3. Prende el M.A.D.A.V., activa Bluetooth y ubicación, y toca **Conectar**.

## Archivos
- `index.html` – la app completa
- `manifest.webmanifest`, `sw.js`, íconos – para que se pueda instalar y abra sin internet
- `madav_ble.h` – lo que se le agrega al programa del ESP32 para mandar los datos por Bluetooth

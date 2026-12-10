/*
  madav_ble.h  -  manda los datos del M.A.D.A.V. al celular por BLUETOOTH (BLE)
  M.A.D.A.V. - Equipo 11 - 5H - CBTis 122

  Por que Bluetooth y no WiFi:
    la app vive en GitHub Pages (https). Una pagina https NO puede leer
    http://192.168.4.1, pero SI puede hablar por Bluetooth (Web Bluetooth de Chrome).

  Como funciona:
    - El ESP32 se anuncia como "MADAV".
    - Cada segundo guarda en una "caracteristica" un texto JSON con todo lo que mide
      (el mismo formato que usaba la version WiFi).
    - La app (en Chrome de Android) se conecta con el boton "Conectar" y lo lee.

  No necesita librerias extra: BLEDevice.h ya viene con el ESP32.
  OJO: con Bluetooth el programa pesa mas. En Arduino IDE elige
       Tools -> Partition Scheme -> "Huge APP (3MB No OTA/1MB SPIFFS)".

  Se incluye JUSTO ANTES de setup() en MADAVFINAL.ino porque lee las variables globales.
*/
#pragma once
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLE2902.h>

// identificadores del servicio (la app usa estos mismos)
#define MADAV_SERVICIO "6d616461-7600-4a5f-8000-0000000000a1"
#define MADAV_DATOS    "6d616461-7600-4a5f-8000-0000000000a2"

BLECharacteristic* caracDatos = nullptr;
int celularesBLE = 0;
unsigned long ultimoBLE = 0;

class ConexionesBLE : public BLEServerCallbacks {
  void onConnect(BLEServer* s) {
    celularesBLE++;
    BLEDevice::startAdvertising();   // deja que otro celular tambien se conecte
  }
  void onDisconnect(BLEServer* s) {
    if (celularesBLE > 0) celularesBLE--;
    BLEDevice::startAdvertising();   // vuelve a anunciarse pa que se pueda reconectar
  }
};

// numero o null (JSON no acepta NaN)
void jsonNumero(String& s, const char* nombre, float valor, int decimales) {
  s += '"'; s += nombre; s += "\":";
  if (isnan(valor)) s += "null";
  else              s += String(valor, decimales);
  s += ',';
}
void jsonEntero(String& s, const char* nombre, long valor) {
  s += '"'; s += nombre; s += "\":"; s += valor; s += ',';
}

// todo lo que muestra la pantalla, en JSON
String armarDatos() {
  float avance = 1;
  int falta = 0;
  if (escena == ARRANQUE)        avance = tiempo / FIN_ARRANQUE;
  else if (escena == CALIBRANDO) { avance = (tiempo - FIN_ARRANQUE) / (FIN_CALIBRANDO - FIN_ARRANQUE);
                                   falta = max(1, (int)ceil(FIN_CALIBRANDO - tiempo)); }
  else if (escena == CALENTANDO) { avance = avanceCalentado;
                                   falta = max(0, (int)(180 - (tiempo - FIN_CALIBRANDO))); }

  String s;
  s.reserve(300);
  s += '{';
  jsonEntero(s, "e", (int)escena);            // 0 arranque, 1 calibrando, 2 calentando, 3 normal
  jsonEntero(s, "n", (int)nivel);             // 0 bajo, 1 medio, 2 alto
  jsonEntero(s, "v", vapeo ? 1 : 0);
  jsonEntero(s, "p", polvo);                  // ug/m3
  jsonEntero(s, "q", quimicos);               // ppb (TVOC)
  jsonEntero(s, "co2", eco2);                 // ppm
  jsonEntero(s, "aqi", aqi);                  // 1 a 5
  jsonNumero(s, "t", hayAHT ? temp : NAN, 1);
  jsonNumero(s, "h", hayAHT ? humedad : NAN, 0);
  jsonNumero(s, "a", aguja, 1);               // que tan lleno va el anillo (0-100)
  jsonEntero(s, "ens", estadoENS);
  jsonEntero(s, "aht", hayAHT ? 1 : 0);
  jsonEntero(s, "chido", hayChido() ? 1 : 0);
  jsonEntero(s, "listo", chidoListo() ? 1 : 0);
  jsonEntero(s, "min1", (hayChido() && estadoENS == 2) ? max(1, 60 - (int)(millis() / 60000)) : 0);
  jsonNumero(s, "pr", constrain(avance, 0.0f, 1.0f), 2);
  jsonEntero(s, "falta", falta);
  s += "\"up\":"; s += millis();
  s += '}';
  return s;
}

void iniciarBLE() {
  BLEDevice::init("MADAV");
  BLEServer* servidorBLE = BLEDevice::createServer();
  servidorBLE->setCallbacks(new ConexionesBLE());
  BLEService* servicio = servidorBLE->createService(MADAV_SERVICIO);
  caracDatos = servicio->createCharacteristic(MADAV_DATOS,
                 BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);
#if defined(CONFIG_BLUEDROID_ENABLED)
  caracDatos->addDescriptor(new BLE2902());   // pa que la app pueda recibir avisos
#endif
  servicio->start();
  BLEAdvertising* anuncio = BLEDevice::getAdvertising();
  anuncio->addServiceUUID(MADAV_SERVICIO);
  anuncio->setScanResponse(true);
  BLEDevice::startAdvertising();
  Serial.println("Bluetooth listo: busca \"MADAV\" desde la app (boton Conectar)");
}

// una vez por segundo actualiza los datos (la app los lee y le llega un aviso)
void atenderBLE() {
  if (!caracDatos || millis() - ultimoBLE < 1000) return;
  ultimoBLE = millis();
  String s = armarDatos();
  caracDatos->setValue((uint8_t*)s.c_str(), s.length());
  if (celularesBLE > 0) caracDatos->notify();   // "ya hay datos nuevos"
}

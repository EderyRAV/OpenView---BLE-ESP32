#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>
#include <BLEAdvertising.h>
#include <esp_gap_ble_api.h>

// =====================================================
// FIRMWARE v4 — BALIZAS OpenView (NAV_BLE_01, NAV_BLE_02, ... hasta NAV_BLE_65535)
// =====================================================
//
// MISMO archivo para todas las balizas. Lo único que cambias al subirlo es BEACON_ID.
// Para agregar una baliza nueva (8, 9, 500...) no hay que tocar nada más: la potencia
// sale sola de POTENCIA_POR_DEFECTO o de la lista EXCEPCIONES_TX (sección 3).
//
// Historial:
//   v3 (24-sep-2026) POTENCIA POR BALIZA. Las placas 01 y 03 (mismo fabricante, puente
//      USB CP210x) se oyen mucho más fuerte que 04/05/06 con la MISMA potencia configurada:
//      medido con el Redmi Note 14, la 03 da -67 dBm a 1 m frente a -80…-84 de las demás,
//      y -36 en contacto frente a -54…-57 (unos 15-19 dB más). No es la potencia (todas
//      leían nivel 7 = +9 dBm): es la antena/placa. Solución por software: a esas placas
//      se les baja la potencia. El nivel que viaja en los datos de fabricante es el REAL
//      aplicado, así la app sabe que la baliza está recortada y avisa si su calibración
//      es de otra potencia.
//   v4 (27-nov-2026) NÚMERO DE BALIZA GENÉRICO, del 1 al 65535:
//      - Ya no hay una fila de potencia por baliza: todas usan POTENCIA_POR_DEFECTO (+9 dBm)
//        salvo las de EXCEPCIONES_TX (01, 03 y 07 a -3 dBm).
//      - El número completo viaja en 2 bytes nuevos al final de los datos de fabricante
//        (ver "Datos de fabricante" en setup()). Compatible con la app actual.
//      - El LED muestra el número cifra por cifra (ver mostrarNumeroEnLed()).
//
// Pasos por cada ESP32:
//   1. Cambia BEACON_ID. NADA más.
//   2. Sube el código (Verificar -> Subir).
//   3. Monitor Serie a 115200 y comprueba la línea "TX REAL: ...":
//      01, 03 y 07 deben decir nivel 3 = -3 dBm; todas las demás nivel 7 = +9 dBm.
//   4. En la app: CALIBRA la baliza con el asistente.
//
// Cómo afinar la potencia de una placa (después de calibrar):
//   Objetivo: que todas den a 1 m lo mismo (±3 dB), unos -80 dBm.
//   - Si una baliza sale más fuerte que -77 dBm a 1 m, agrégala a EXCEPCIONES_TX con un
//     nivel menos (o baja el que ya tiene: 3 -> 2 = -6 dBm).
//   - Si sale más débil que -86 dBm a 1 m, súbele un nivel (3 -> 4 = 0 dBm).
//   Cada nivel son 3 dB.
//
// Niveles del ESP32: 0=-12, 1=-9, 2=-6, 3=-3, 4=0, 5=+3, 6=+6, 7=+9 dBm
//

// =====================================================
// 1) NÚMERO DE ESTA BALIZA
// =====================================================
#define BEACON_ID 8   // <-- cambia SOLO este número: del 1 al 65535 (8, 9, 500...)

#define BEACON_ID_MAX 65535   // el número viaja en 2 bytes
#if (BEACON_ID < 1) || (BEACON_ID > BEACON_ID_MAX)
  #error "BEACON_ID debe ser un numero entre 1 y 65535"
#endif

// =====================================================
// 2) PARÁMETROS COMUNES (iguales en todas)
// =====================================================
#define FW_VERSION    4
#define SERVICE_UUID  "12345678-1234-1234-1234-123456789001"   // igual que TARGET_SERVICE_UUID en la app
#define ADV_INTERVAL  80                 // 80 * 0.625 ms = 50 ms (~20 anuncios/s)

// Company ID de pruebas (0xFFFF = reservado para uso interno/desarrollo).
#define COMPANY_ID_LO 0xFF
#define COMPANY_ID_HI 0xFF

// =====================================================
// 3) POTENCIA
// =====================================================
// Todas las balizas usan esta potencia, salvo las de la lista de excepciones.
// Es la de las placas con puente CH340 (02, 04, 05 y 06).
#define POTENCIA_POR_DEFECTO ESP_PWR_LVL_P9   // nivel 7 = +9 dBm (la máxima)

// Excepciones: placas que con la potencia por defecto se oyen demasiado fuerte.
// Para agregar una, añade una línea { número, nivel } con un comentario de por qué.
struct ExcepcionTx {
  uint16_t id;
  esp_power_level_t nivel;
};
static const ExcepcionTx EXCEPCIONES_TX[] = {
  { 1, ESP_PWR_LVL_N3 },   // 01: CP210x, mismo fabricante que la 03 -> -3 dBm (sin medir aún: confirmar con el asistente)
  { 3, ESP_PWR_LVL_N3 },   // 03: CP210x, ~15 dB más fuerte medida -> -3 dBm (recorte de 12 dB)
  { 7, ESP_PWR_LVL_N3 },   // 07: CP210x, como 01 y 03 -> -3 dBm (sin medir aún: confirmar con el asistente)
};

#ifndef LED_BUILTIN
#define LED_BUILTIN 2
#endif

// Arduino-ESP32 3.x usa String; la 2.x usa std::string. Este alias funciona en ambas.
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  typedef String BleBytes;
#else
  typedef std::string BleBytes;
#endif

char beaconName[16];   // p.ej. "NAV_BLE_03" o "NAV_BLE_500"

static int txLevelToDbm(int level) {
  return -12 + 3 * level;
}

// Devuelve la potencia de una baliza y dice si salió de la lista de excepciones.
static esp_power_level_t potenciaDeBaliza(uint16_t id, bool *esExcepcion) {
  for (const ExcepcionTx &e : EXCEPCIONES_TX) {
    if (e.id == id) {
      *esExcepcion = true;
      return e.nivel;
    }
  }
  *esExcepcion = false;
  return POTENCIA_POR_DEFECTO;
}

static void imprimirHex(const char *titulo, const BleBytes &bytes) {
  Serial.printf("%s (%u bytes):", titulo, (unsigned)bytes.length());
  for (size_t i = 0; i < bytes.length(); i++) {
    Serial.printf(" %02X", (uint8_t)bytes[i]);
  }
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  delay(1500);

  snprintf(beaconName, sizeof(beaconName), "NAV_BLE_%02u", (unsigned)BEACON_ID);
  Serial.println();
  Serial.printf("Iniciando beacon v%d...\n", FW_VERSION);

  BLEDevice::init(beaconName);

  // Potencia: se fija para los dos tipos y luego se LEE de vuelta.
  bool esExcepcion = false;
  const esp_power_level_t pedida = potenciaDeBaliza(BEACON_ID, &esExcepcion);
  esp_ble_tx_power_set(ESP_BLE_PWR_TYPE_DEFAULT, pedida);
  esp_ble_tx_power_set(ESP_BLE_PWR_TYPE_ADV, pedida);
  esp_power_level_t realLvl = esp_ble_tx_power_get(ESP_BLE_PWR_TYPE_ADV);

  BLEAdvertising *advertising = BLEDevice::getAdvertising();

  // Datos de fabricante (7 bytes tras el company id):
  //   [0] número corto: BEACON_ID si es 1..99; 0 desde 100
  //   [1] FW_VERSION
  //   [2] nivel de potencia REAL aplicado
  //   [3] BEACON_ID, byte bajo
  //   [4] BEACON_ID, byte alto
  // La app actual lee solo [0], [1] y [2] y descarta números fuera de 1..99, así que
  // sigue funcionando con cualquier BEACON_ID (para 100 en adelante usa el nombre).
  // Además [0] nunca vale 0xC5, el marcador del protocolo para compartir rutas.
  BleBytes mfg;
  mfg += (char)COMPANY_ID_LO;
  mfg += (char)COMPANY_ID_HI;
  mfg += (char)(BEACON_ID <= 99 ? BEACON_ID : 0);
  mfg += (char)FW_VERSION;
  mfg += (char)realLvl;
  mfg += (char)(BEACON_ID & 0xFF);
  mfg += (char)((BEACON_ID >> 8) & 0xFF);

  // Anuncio principal: flags (3) + nombre (2 + largo del nombre) + datos de fabricante (2 + 7).
  // Con NAV_BLE_07 son 24 bytes; con NAV_BLE_65535, 27. El máximo de BLE es 31.
  BLEAdvertisementData advData;
  advData.setFlags(0x06);            // General Discoverable + BR/EDR no soportado
  advData.setName(beaconName);
  advData.setManufacturerData(mfg);
  advertising->setAdvertisementData(advData);

  // Respuesta de escaneo (18 bytes): UUID de servicio de 128 bits.
  BLEAdvertisementData scanResp;
  scanResp.setCompleteServices(BLEUUID(SERVICE_UUID));
  advertising->setScanResponseData(scanResp);
  advertising->setScanResponse(true);

  // Escaneable pero NO conectable. (NONCONN_IND no permitiría la respuesta de escaneo.)
  advertising->setAdvertisementType(ADV_TYPE_SCAN_IND);

  advertising->setMinInterval(ADV_INTERVAL);
  advertising->setMaxInterval(ADV_INTERVAL);
  BLEDevice::startAdvertising();

  pinMode(LED_BUILTIN, OUTPUT);

  // ---- Diagnóstico REAL ----
  Serial.println("=====================================");
  Serial.printf("Beacon BLE activo: %s | firmware v%d\n", beaconName, FW_VERSION);
  Serial.printf("chip %s rev %d | %d MHz | flash %u KB\n",
                ESP.getChipModel(), (int)ESP.getChipRevision(),
                (int)ESP.getCpuFreqMHz(), (unsigned)(ESP.getFlashChipSize() / 1024));
  Serial.printf("MAC %s\n", BLEDevice::getAddress().toString().c_str());
  Serial.printf("UUID de servicio: %s\n", SERVICE_UUID);
  Serial.printf("TX REAL: nivel %d = %+d dBm (pedida: nivel %d = %+d dBm, %s)\n",
                (int)realLvl, txLevelToDbm((int)realLvl), (int)pedida, txLevelToDbm((int)pedida),
                esExcepcion ? "excepcion" : "por defecto");
  if ((int)realLvl != (int)pedida) {
    Serial.println("!!! ATENCION: la potencia leida NO coincide con la pedida. Anota esta baliza.");
  }
  Serial.printf("Intervalo de anuncio: %.1f ms\n", ADV_INTERVAL * 0.625);
  imprimirHex("Anuncio", advData.getPayload());
  Serial.println("=====================================");
}

// Muestra el número en el LED cifra por cifra: cada cifra son tantos destellos cortos
// como su valor y un 0 es un destello largo. Pausa corta entre cifras y larga al final.
// Ej.: 7 -> 7 destellos (igual que en v3); 12 -> 1 · 2; 205 -> 2 · largo · 5.
static void mostrarNumeroEnLed(unsigned numero) {
  char cifras[6];
  snprintf(cifras, sizeof(cifras), "%u", numero);
  for (const char *c = cifras; *c; c++) {
    const int valor = *c - '0';
    if (valor == 0) {
      digitalWrite(LED_BUILTIN, HIGH);
      delay(900);
      digitalWrite(LED_BUILTIN, LOW);
      delay(250);
    } else {
      for (int i = 0; i < valor; i++) {
        digitalWrite(LED_BUILTIN, HIGH);
        delay(200);
        digitalWrite(LED_BUILTIN, LOW);
        delay(250);
      }
    }
    delay(700);   // pausa entre cifras
  }
  delay(1100);    // pausa final (con la anterior suman 1,8 s, como en v3)
}

void loop() {
  mostrarNumeroEnLed(BEACON_ID);

  // Latido en el Monitor Serie: confirma que sigue viva y con qué potencia.
  static unsigned long lastBeat = 0;
  if (millis() - lastBeat > 10000) {
    lastBeat = millis();
    int lvl = (int)esp_ble_tx_power_get(ESP_BLE_PWR_TYPE_ADV);
    Serial.printf("[%lus] %s viva | TX nivel %d = %+d dBm\n", millis() / 1000, beaconName, lvl, txLevelToDbm(lvl));
  }
}

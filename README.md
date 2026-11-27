# OpenView - BLE ESP32

Firmware de las balizas Bluetooth (BLE) de OpenView para placas ESP32, con la guía completa para instalarlo con Arduino IDE.

# Guía de instalación del firmware de las balizas BLE

**OpenView · placas ESP32 · Arduino IDE 2.3.10 · firmware v4**

Ejemplo real: baliza `NAV_BLE_08` en COM6 · núcleo esp32 3.3.12 de Espressif · 27 de noviembre de 2026

Esta guía recorre todo el camino del firmware de las balizas: desde clonar este repositorio hasta comprobar que la placa ya anuncia por Bluetooth. Las capturas son de instalaciones reales con placas conectadas por USB a COM6: los pasos 2 a 5 se hicieron con la baliza 7 y los pasos 6 a 8 con la baliza 8, la primera que se instaló con el firmware v4 cambiando solo su número. El procedimiento es el mismo para cualquier baliza (1, 2… 8, 9… 500…) y solo cambia el número del paso 6.

## Contenido

- [Qué necesitas](#qué-necesitas)
- [1. Clonar el repositorio](#1-clonar-el-repositorio)
- [2. Preparar Arduino IDE (solo la primera vez)](#2-preparar-arduino-ide-solo-la-primera-vez)
- [3. Conectar la baliza y reconocer su puerto](#3-conectar-la-baliza-y-reconocer-su-puerto)
- [4. Abrir el sketch](#4-abrir-el-sketch)
- [5. Elegir la placa y el puerto](#5-elegir-la-placa-y-el-puerto)
- [6. Poner el número de la baliza](#6-poner-el-número-de-la-baliza)
- [7. Compilar (Verificar) y subir](#7-compilar-verificar-y-subir)
- [8. Comprobar que quedó instalado](#8-comprobar-que-quedó-instalado)
- [Después de instalar](#después-de-instalar)
- [Problemas frecuentes](#problemas-frecuentes)

## Qué necesitas

- Una PC con Windows 10 u 11 y **Git** instalado (si `git --version` responde en la terminal, ya lo tienes).
- **Arduino IDE 2.x**, descargado de [arduino.cc/en/software](https://www.arduino.cc/en/software). Esta guía usa la versión 2.3.10 en español.
- La baliza (placa ESP32 DevKit, chip ESP32-D0WD-V3) y un **cable USB que transmita datos**. Los cables «solo carga» encienden la placa, pero Windows no ve ningún puerto.
- Conexión a internet la primera vez, para descargar el paquete de placas ESP32.

## 1. Clonar el repositorio

Abre una terminal (PowerShell o Git Bash) en la carpeta donde guardas tus proyectos y ejecuta:

```powershell
# por ejemplo, dentro de E:\Repositorios
git clone https://github.com/EderyRAV/OpenView---BLE-ESP32.git
```

La salida debe terminar sin errores, más o menos así (la cantidad de objetos cambia con cada versión del repositorio):

```text
Cloning into 'OpenView---BLE-ESP32'...
remote: Enumerating objects: 10, done.
remote: Counting objects: 100% (10/10), done.
remote: Compressing objects: 100% (7/7), done.
remote: Total 10 (delta 2), reused 10 (delta 2), pack-reused 0 (from 0)
Receiving objects: 100% (10/10), done.
Resolving deltas: 100% (2/2), done.
```

Contenido de la carpeta clonada:

```text
OpenView---BLE-ESP32\
├── README.md                    ← esta guía
├── capturas\                    ← imágenes de la guía
└── openview_beacon\
    └── openview_beacon.ino      ← firmware v4, sirve para cualquier baliza (1 a 65535)
```

> [!NOTE]
> **Si ya lo habías clonado antes**, no vuelvas a clonar: entra a la carpeta y ejecuta `git pull` para traer la última versión.
>
> **Si el `.ino` aparece suelto en la raíz** (versiones antiguas del repositorio), Arduino IDE te ofrecerá moverlo a una carpeta `openview_beacon` al abrirlo. Acepta: el IDE exige que el sketch esté dentro de una carpeta con su mismo nombre.

## 2. Preparar Arduino IDE (solo la primera vez)

### 2.1 Agregar la dirección del gestor de placas ESP32

Arduino IDE no trae soporte para ESP32. Ve a **Archivo › Preferencias** y, en el campo **URLs adicionales de gestor de placas**, pega esta dirección (si ya hay otras, ponla en una línea aparte con el botón de la derecha):

```text
https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
```

<p align="center"><img src="capturas/01_preferencias.png" width="600" alt="Ventana Preferencias de Arduino IDE con la URL del gestor de placas"></p>
<p align="center"><sub>Figura 1. Archivo › Preferencias, con la URL del gestor de placas al final.</sub></p>

<p align="center"><img src="capturas/02_url_gestor_placas.png" width="520" alt="Lista de URLs adicionales del gestor de placas"></p>
<p align="center"><sub>Figura 2. Lista completa de URLs (botón a la derecha del campo).</sub></p>

Pulsa **Aceptar** en las dos ventanas.

### 2.2 Instalar el paquete «esp32 de Espressif Systems»

Abre el **Gestor de placas** (segundo icono de la barra lateral izquierda), escribe `esp32` e instala el paquete **esp32 de Espressif Systems**. La primera instalación tarda varios minutos.

<p align="center"><img src="capturas/03_gestor_placas.png" width="560" alt="Gestor de placas con esp32 de Espressif Systems 3.3.12 instalado"></p>
<p align="center"><sub>Figura 3. Gestor de placas con «esp32 de Espressif Systems» 3.3.12 instalado.</sub></p>

> [!WARNING]
> **Cuidado con dos confusiones.** «Arduino ESP32 Boards» (de Arduino) es otro paquete, pensado para la Arduino Nano ESP32: no es el que necesitas. Además, esta guía se probó con la versión **3.3.12**. El IDE ya ofrece actualizar a la 4.0.0, pero es un salto de versión mayor: no actualices sin compilar y probar antes una baliza.

## 3. Conectar la baliza y reconocer su puerto

Conecta la baliza por USB. Despliega el selector de placa de la barra superior: debe aparecer un puerto nuevo. Aquí la placa apareció como **Desconocido · COM6**; COM1 es un puerto interno de la PC y no se usa. «Desconocido» es normal mientras no elijas la placa.

<p align="center">
  <img src="capturas/04_puertos_detectados.png" width="265" alt="Selector de placa con los puertos COM6 y COM1">
  &nbsp;&nbsp;
  <img src="capturas/05_info_placa.png" width="369" alt="Información de la placa: VID 0x10C4, PID 0xEA60">
</p>
<p align="center"><sub>Figura 4. Puertos detectados al conectar la baliza. · Figura 5. Herramientas › Obtener información de la placa.</sub></p>

Para confirmar qué chip USB tiene la placa, usa **Herramientas › Obtener información de la placa** (funciona cuando ya elegiste el puerto en el paso 5). `VID 0x10C4 / PID 0xEA60` corresponde al puente **Silicon Labs CP210x**; las placas con **CH340** muestran `VID 0x1A86`. Si no sabes cuál COM es, desconecta y vuelve a conectar la placa: el puerto que desaparece y reaparece es el suyo.

| Baliza | Puente USB | Puerto en la PC de pruebas |
|---|---|---|
| NAV_BLE_01, 03, 07 y 08 | Silicon Labs CP210x | COM6 |
| NAV_BLE_02, 04, 05 y 06 | USB-SERIAL CH340 | COM3 |

El número de COM depende de cada PC; lo que se mantiene es el tipo de puente. Si no aparece ningún puerto, prueba otro cable y, si sigue igual, instala el driver del puente (CP210x VCP de Silicon Labs o CH340 de WCH).

## 4. Abrir el sketch

En Arduino IDE ve a **Archivo › Abrir…** y elige `OpenView---BLE-ESP32\openview_beacon\openview_beacon.ino`. Se abre una ventana con la pestaña **openview_beacon.ino** (se ve en la figura 8). Es el mismo archivo para todas las balizas.

## 5. Elegir la placa y el puerto

En el selector de placa pulsa **Seleccione otra placa y puerto…**. En la columna PLACAS escribe `dev module` y elige **ESP32 Dev Module**. La lista es larga y el filtro no la acorta mucho: baja hasta las placas que empiezan con «E». En PUERTOS marca **COM6 Serial Port (USB)** y pulsa **Aceptar**.

<p align="center"><img src="capturas/06_placa_y_puerto.png" width="600" alt="Diálogo Seleccionar otra placa y puerto con ESP32 Dev Module y COM6"></p>
<p align="center"><sub>Figura 6. ESP32 Dev Module y COM6 marcados.</sub></p>

Comprueba en el menú **Herramientas** que diga **Placa: "ESP32 Dev Module"** y **Puerto: "COM6"**. Las demás opciones se dejan como vienen:

- Flash Size: 4MB (32Mb)
- Partition Scheme: Default 4MB with spiffs
- Upload Speed: 921600
- CPU Frequency: 240MHz (WiFi/BT)

La barra de estado, abajo a la derecha, también muestra *ESP32 Dev Module en COM6*. Desde aquí ya puedes usar **Obtener información de la placa** (figura 5).

<p align="center"><img src="capturas/07_menu_herramientas.png" width="480" alt="Menú Herramientas con Placa ESP32 Dev Module y Puerto COM6"></p>
<p align="center"><sub>Figura 7. Menú Herramientas con la placa y el puerto elegidos.</sub></p>

## 6. Poner el número de la baliza

En la sección «1) NÚMERO DE ESTA BALIZA» (línea 51) cambia **solo** el número de `BEACON_ID` por el de la placa que tienes conectada. Sirve cualquier número del 1 al 65535, así que para una baliza nueva (8, 9, 500…) no hay que tocar nada más del código. Para este ejemplo:

```cpp
#define BEACON_ID 8   // <-- cambia SOLO este número: del 1 al 65535 (8, 9, 500...)
```

<p align="center"><img src="capturas/08_beacon_id.png" alt="Editor con BEACON_ID en 8, la potencia por defecto y la lista de excepciones"></p>
<p align="center"><sub>Figura 8. BEACON_ID en 8, la potencia por defecto (línea 74) y la lista de excepciones EXCEPCIONES_TX (líneas 82 a 86).</sub></p>

Con ese número el firmware arma el nombre (`NAV_BLE_08`; desde la 100 queda `NAV_BLE_100`, `NAV_BLE_500`…) y elige la potencia:

- Todas las balizas usan `POTENCIA_POR_DEFECTO`: nivel 7 = +9 dBm, la de las placas con puente CH340.
- Las que aparecen en la lista `EXCEPCIONES_TX` usan su propio nivel. Hoy son la 01, la 03 y la 07 (placas CP210x que se oyen más fuerte).

| Baliza | Puente USB | Potencia que debe aplicar | De dónde sale |
|---|---|---|---|
| 01 | CP210x | nivel 3 = −3 dBm | excepción: misma placa que la 03 |
| 03 | CP210x | nivel 3 = −3 dBm | excepción: medida unos 15 dB más fuerte que las CH340 |
| 07 | CP210x | nivel 3 = −3 dBm | excepción: igual que 01 y 03; falta medirla con el asistente |
| 02, 04, 05, 06 | CH340 | nivel 7 = +9 dBm | por defecto |
| **08 y cualquier otra nueva** | **cualquiera** | **nivel 7 = +9 dBm** | **por defecto, hasta que la calibración diga otra cosa** |

Si al calibrar una baliza nueva resulta demasiado fuerte, agrégala a `EXCEPCIONES_TX` con una línea `{ número, nivel }` y vuelve a subir el firmware.

El LED de la placa muestra el número **cifra por cifra**: cada cifra son tantos destellos cortos como su valor, un 0 es un destello largo, y al final hay una pausa larga. La 8 hace 8 destellos; la 12 hace 1 y luego 2; la 205 hace 2, uno largo y 5.

## 7. Compilar (Verificar) y subir

### 7.1 Verificar

Pulsa el botón **✓ Verificar** (o `Ctrl+R`). Así compilas sin tocar la placa y detectas errores antes. La primera compilación del núcleo ESP32 tarda unos minutos (aquí fueron cerca de tres); las siguientes son mucho más rápidas. Al terminar, la consola **Salida** muestra el tamaño del programa:

<p align="center"><img src="capturas/09_compilacion.png" alt="Consola Salida: el sketch usa 1086623 bytes (82%)"></p>
<p align="center"><sub>Figura 9. Compilación correcta: 1 086 623 bytes (82 %) de un máximo de 1 310 720.</sub></p>

### 7.2 Subir

Pulsa **→ Subir** (o `Ctrl+U`). El IDE vuelve a compilar y llama a *esptool*, que se conecta a la placa por COM6 e identifica el chip:

<p align="center"><img src="capturas/10_subida_conexion.png" alt="Consola Salida: Connected to ESP32 on COM6, chip ESP32-D0WD-V3"></p>
<p align="center"><sub>Figura 10. Inicio de la subida: «Connected to ESP32 on COM6», chip ESP32-D0WD-V3.</sub></p>

Luego escribe la memoria flash con una barra de progreso (*Writing at 0x…*). La subida terminó bien cuando aparecen **Hash of data verified** y **Hard resetting via RTS pin...**:

<p align="center"><img src="capturas/11_subida_fin.png" alt="Consola Salida: Hash of data verified y Hard resetting via RTS pin"></p>
<p align="center"><sub>Figura 11. Fin de la subida: 1 089 536 bytes escritos en 11 s y verificados.</sub></p>

> [!TIP]
> **Si se queda en «Connecting......» y falla**, la placa no entró sola en modo de programación. Vuelve a pulsar Subir y, cuando aparezca «Connecting», mantén presionado el botón **BOOT** (a veces marcado IO0) hasta que empiece a avanzar la escritura. En estas instalaciones no hizo falta.

## 8. Comprobar que quedó instalado

Abre el **Monitor Serie** (icono de lupa arriba a la derecha, o **Herramientas › Monitor Serie**) y elige **115200 baudios** en el selector de la derecha. El firmware imprime un encabezado una sola vez, al arrancar. Si al abrir el monitor solo ves las líneas «viva», pulsa el botón **EN** (o RST) de la placa, o sube con el monitor ya abierto, como se hizo aquí:

<p align="center"><img src="capturas/12_monitor_serie.png" alt="Monitor Serie a 115200 baudios con el encabezado de NAV_BLE_08 y firmware v4"></p>
<p align="center"><sub>Figura 12. Monitor Serie a 115200 baudios: encabezado de arranque y latidos de NAV_BLE_08.</sub></p>

Revisa estos puntos. Si se cumplen todos, el firmware está instalado y la baliza ya está anunciando:

- [ ] `Beacon BLE activo: NAV_BLE_08 | firmware v4`: el nombre coincide con la placa que tienes en la mano.
- [ ] `TX REAL: nivel 7 = +9 dBm (pedida: nivel 7 = +9 dBm, por defecto)`: los dos niveles son iguales y coinciden con la tabla del paso 6. En la 01, la 03 y la 07 dice `nivel 3 = -3 dBm` y `excepcion`. Si no coinciden, el monitor muestra *!!! ATENCION*.
- [ ] `UUID de servicio: 12345678-1234-1234-1234-123456789001` e `Intervalo de anuncio: 50.0 ms`: son iguales en todas las balizas.
- [ ] `Anuncio (24 bytes): …`: son los bytes que transmite la baliza; casi al final aparecen su número corto, la versión 04, el nivel de potencia y el número completo (aquí `08 04 07 08 00`).
- [ ] Cada 10 a 15 segundos aparece `[NNs] NAV_BLE_08 viva | TX nivel 7 = +9 dBm`.
- [ ] El LED de la placa parpadea 8 veces y hace una pausa.
- [ ] Opcional: un escáner BLE en el celular (por ejemplo nRF Connect) lista un dispositivo llamado **NAV_BLE_08**.

> [!NOTE]
> **Resultado de esta instalación (27-nov-2026).** NAV_BLE_08 · firmware v4 · chip ESP32-D0WD-V3 rev 301 · 240 MHz · flash 4096 KB · MAC Bluetooth `20:50:0d:4d:d6:56` · TX nivel 7 = +9 dBm (por defecto) · puente CP210x en COM6.
>
> La MAC que muestra esptool al subir (`20:50:0d:4d:d6:54`) es la MAC base del chip; la de Bluetooth, que es la que ven los celulares, es la del Monitor Serie.

## Después de instalar

- **Etiqueta la placa** con su número; con varias placas iguales es fácil confundirlas.
- **Anota** su puerto y su MAC en el registro de balizas del proyecto, junto a las demás.
- **Calíbrala en la app** con el asistente (Administración › Balizas › Calibrar a 1 metro). Una baliza nueva arranca con la potencia por defecto (+9 dBm). Si a 1 m se oye más fuerte que unos −77 dBm, agrégala a `EXCEPCIONES_TX` con un nivel menor y vuelve a subir el firmware.
- **En la app**, la lista inicial de balizas llega hasta la 06; las demás aparecen en Administración › Balizas cuando las usas en un nodo de una ruta. Desde la baliza 100, algunas pantallas de la app muestran solo las dos últimas cifras del nombre (la 100 se ve como «00»).

## Problemas frecuentes

| Lo que ves | Qué significa y qué hacer |
|---|---|
| `Missing FQBN (Fully Qualified Board Name)` | No hay placa elegida. Haz el paso 5. |
| `#error "BEACON_ID debe ser un numero entre 1 y 65535"` | El número del paso 6 es 0, negativo o mayor que 65535. |
| `#error ... entre 1 y 6` (o 7) | Tu copia es anterior a la v4. Ejecuta `git pull` en la carpeta del repositorio. |
| No aparece ningún puerto COM nuevo | Cable solo de carga o falta el driver del puente USB (paso 3). |
| Se queda en `Connecting......` y termina en `Failed to connect to ESP32` | Mantén presionado BOOT al empezar la subida (paso 7.2). |
| `Access is denied` o puerto ocupado | Otro programa tiene abierto el COM, por ejemplo otra ventana del IDE con el Monitor Serie. Ciérralo y vuelve a subir. |
| Caracteres raros en el Monitor Serie | La velocidad no es 115200 baudios. |
| El monitor solo muestra líneas «viva» | El encabezado salió antes de abrir el monitor. Pulsa EN/RST en la placa. |
| `!!! ATENCION: la potencia leida NO coincide con la pedida` | La placa no aceptó la potencia pedida. Anota el número de la baliza y avisa antes de usarla en pruebas. |

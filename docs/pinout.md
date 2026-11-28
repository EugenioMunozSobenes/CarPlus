# Especificación de conexiones de pines — CarPlus

## 1. Alcance

Este documento describe las conexiones de pines identificadas en el código fuente del proyecto **CarPlus** (panel de información para apoyo en conducción 4x4 / off-road). La información se extrajo de:

- `platformio.ini`
- `src/main.cpp`
- `src/CorU8G2/CorU8G2.h`, `src/CorU8G2/CorU8G2.cpp`
- `src/CorMPU6050/CorMPU6050.h`, `src/CorMPU6050/CorMPU6050.cpp`
- `src/CorDS3231/CorDS3231.h`
- `src/CorMeteorology/CorMeteorology.h`
- `src/CorDYPLAYER/CorDYPLAYER.h`, `src/CorDYPLAYER/CorDYPLAYER.cpp`

> **Nota:** Donde el código no fija explícitamente un pin (por ejemplo, UART2 por defecto), se indica como *valor por defecto de plataforma* y debe validarse contra el hardware real.

## 2. Controlador principal

| Parámetro | Valor |
|---|---|
| Placa PlatformIO | `esp32doit-devkit-v1` |
| Plataforma | `espressif32` |
| Framework | Arduino |
| MCU | ESP32-WROOM-32 (DOIT DevKit V1) |
| Velocidad monitor serie | 115200 baudios |

## 3. Resumen de asignación de pines

| GPIO ESP32 | Etiqueta código | Dirección / Tipo | Función | Módulo / Señal | Notas |
|---:|---|---|---|---|---|
| 2 | `_RED_LED` / `D2` | Salida digital | LED indicador de modo configuración | LED rojo | `pinMode(_RED_LED, OUTPUT)`; `HIGH` en modo config. |
| 4 | `_SCL` / `D4` | I2C SCL | Bus I2C A - reloj | MPU6050, BMP280, AM2320 | `Wire.begin(15, 4)`. |
| 5 | `cs=D5` | SPI CS (SW) | Selección de chip display | ST7565 NHD C12864 | U8g2 4W SW SPI. |
| 12 | `buttonMenuConfigure` / `D12` | Entrada digital | Botón configurar | Pulsador | `ezButton(12)`, pulsación larga activa config. |
| 13 | `buttonMenuMinus` / `D13` | Entrada digital | Botón menos | Pulsador | `ezButton(13)`. |
| 15 | `_SDA` / `D15` | I2C SDA | Bus I2C A - datos | MPU6050, BMP280, AM2320 | `Wire.begin(15, 4)`. |
| 16 | RX2 (por defecto) | UART RX | Recepción serie audio | DYPlayer | `HardwareSerial(2)` sin remapeo explícito. |
| 17 | TX2 (por defecto) | UART TX | Transmisión serie audio | DYPlayer | `HardwareSerial(2)` sin remapeo explícito. |
| 18 | `scl=D18` | SPI CLK (SW) | Reloj SPI software display | ST7565 NHD C12864 | U8g2 4W SW SPI. |
| 19 | `rse=D19` | SPI RST (SW) | Reset display | ST7565 NHD C12864 | U8g2 4W SW SPI. |
| 21 | `rs=D21` | SPI DC/RS (SW) | Data/Command display | ST7565 NHD C12864 | U8g2 4W SW SPI. |
| 23 | `si=D23` | SPI MOSI/DATA (SW) | Datos SPI software display | ST7565 NHD C12864 | U8g2 4W SW SPI. |
| 26 | SDA WireI2C_B / `D26` | I2C SDA | Bus I2C B - datos | DS3231 RTC | `WireI2C_B.begin(26, 27, 400000)`. |
| 27 | SCL WireI2C_B / `D27` | I2C SCL | Bus I2C B - reloj | DS3231 RTC | `WireI2C_B.begin(26, 27, 400000)`. |
| 32 | `buttonMenuPlus` / `D32` | Entrada digital | Botón más | Pulsador | `ezButton(32)`. |
| 33 | `buttonMenuSpeech` / `D33` | Entrada digital | Botón voz/reporte | Pulsador | `ezButton(33)`. |

## 4. Detalle por bus/interfaz

### 4.1 I2C Bus A — Sensores (Wire)

Configuración en código: `Wire.begin(_SDA, _SCL);` con `_SDA=15`, `_SCL=4`.

| Dispositivo | Dirección I2C | SDA | SCL | Alimentación (típica) | Referencia código |
|---|---:|---:|---:|---|---|
| MPU6050 | `0x68` | GPIO15 | GPIO4 | 3.3V | `CorMPU6050.h`: `_MPU6050_I2C_ADDRESS 0x68`; `mpu.begin(..., &Wire, 0)` |
| BMP280 | `0x76` | GPIO15 | GPIO4 | 3.3V | `CorMeteorology.h`: `_BMP_I2C_ADDRESS 0x76` |
| AM2320 | `0x5C` (por defecto librería) | GPIO15 | GPIO4 | 3.3V | `CorMeteorology.h`: `#include <AM2320.h>`; usa bus Wire por defecto |

**Notas:**
- Verificar resistencias pull-up en SDA/SCL (muchos módulos las incluyen; evitar duplicarlas en exceso).
- Todos los dispositivos del bus A comparten SDA/SCL y GND común con el ESP32.

### 4.2 I2C Bus B — RTC (Wire1)

Configuración en código: `WireI2C_B.begin(26, 27, 400000);` con SDA=D26, SCL=D27, 400 kHz.

| Dispositivo | Dirección I2C | SDA | SCL | Alimentación (típica) | Referencia código |
|---|---:|---:|---:|---|---|
| DS3231 | `0x68` (por defecto RTClib) | GPIO26 | GPIO27 | 3.3V/5V según módulo; adaptar niveles | `main.cpp`: `_Clock.begin(&WireI2C_B)` |

**Nota:** El DS3231 suele tener dirección `0x68`, igual que el MPU6050; por eso se separan en buses I2C distintos.

### 4.3 SPI Software — Display ST7565

Configuración en código:

```cpp
U8G2_ST7565_NHD_C12864_F_4W_SW_SPI u8g2(
  U8G2_R0,
  /* scl=D18 */ 18,
  /* si=D23  */ 23,
  /* cs=D5   */ 5,
  /* rs=D21  */ 21,
  /* rse=D19 */ 19
);
```

| Señal display (ST7565) | GPIO ESP32 | Función |
|---|---:|---|
| SCL / CLK | 18 | Reloj SPI software |
| SI / SDA / MOSI | 23 | Datos |
| CS | 5 | Chip Select |
| RS / DC / A0 | 21 | Selección dato/comando |
| RSE / RST | 19 | Reset |
| VCC | 3.3V/5V según módulo | Alimentación |
| GND | GND | Referencia común |

**Nota:** Confirmar el pinout exacto del módulo NHD C12864/ST7565 utilizado (algunos módulos requieren V0/contraste, backlight A/K, etc.). Estos pines no están modelados en el código.

### 4.4 UART — Módulo de audio DYPlayer

Configuración en código:

```cpp
#define _HW_SERIAL 2
HardwareSerial HwSerial(_HW_SERIAL);
player = DY::Player(&HwSerial);
player.begin();
player.setVolume(30);
```

| Señal DYPlayer | ESP32 | Notas |
|---|---|---|
| TX del módulo | GPIO16 (RX2, por defecto) | ESP32 recibe audio/estado. No remapeado en código. |
| RX del módulo | GPIO17 (TX2, por defecto) | ESP32 transmite comandos. No remapeado en código. |
| VCC | 5V/3.3V según módulo | Validar requisito del módulo DY-SV5W/DY-SV8F. |
| GND | GND | Referencia común. |
| SPK+/SPK- | Altavoz | Salida de audio del módulo, no va al ESP32. |

**Advertencia:** Si el módulo DYPlayer opera a 5V en UART, usar adecuación de nivel lógico en RX del módulo o confirmar tolerancia.

### 4.5 Entradas digitales — Botones

Configuración en código: `ezButton` con debounce de 50 ms.

| Botón | GPIO | Función corta | Función larga / config |
|---|---:|---|---|
| Menu Minus | 13 | Navegar anterior / disminuir valor | Disminuye límite/ajuste en modo config. |
| Menu Plus | 32 | Navegar siguiente / aumentar valor | Aumenta límite/ajuste en modo config. |
| Menu Speech | 33 | Reproduce reporte por voz | Selecciona atributo en modo config. |
| Menu Configure | 12 | — | Pulsación larga (>1000 ms) entra/sale de modo configuración. |

**Notas eléctricas:**
- `ezButton` usa por defecto `INPUT_PULLUP`; el pulsador debe conectar el GPIO a **GND** al presionarse.
- GPIO12 es un pin de strapping en ESP32; verificar que el nivel durante boot no afecte el arranque.

### 4.6 Salida digital — LED

| Señal | GPIO | Estado activo | Función |
|---|---:|---|---|
| LED rojo | 2 | `HIGH` | Indicador de modo configuración activo. |

**Nota:** GPIO2 suele estar conectado al LED integrado en muchas placas DevKit; confirmar si se usa LED externo o integrado.

## 5. Esquema de conexión (bloques)

```text
                                    +-----------------------------+
                                    |   ESP32 DOIT DEVKIT V1      |
                                    |        (ESP32-WROOM)        |
                                    |                             |
  Pulsador MENU -  o---GND          | GPIO13  <--- Menu Minus     |
  Pulsador MENU +  o---GND          | GPIO32  <--- Menu Plus      |
  Pulsador VOZ     o---GND          | GPIO33  <--- Menu Speech    |
  Pulsador CONFIG  o---GND          | GPIO12  <--- Menu Configure |
                                    |                             |
  LED Rojo (+R)    o---[R]----------| GPIO2   ---> LED rojo       |
                     GND o----------| GND                         |
                                    |                             |
                                    |         I2C BUS A (Wire)    |
                                    | GPIO15  <--> SDA            |---- SDA ----+----+----+
                                    | GPIO4   ---> SCL            |---- SCL ---+|---+|---+|
                                    |                             |            ||   ||   ||
                                    |         I2C BUS B (Wire1)   |         +--v---v+ +v---v--+ +--v---v+
                                    | GPIO26  <--> SDA            |---- SDA | MPU6050| | BMP280 | | AM2320 |
                                    | GPIO27  ---> SCL            |---- SCL | 0x68   | | 0x76   | | 0x5C   |
                                    |                             |         +--------+ +--------+ +--------+
                                    |                             |            ^          ^          ^
                                    |                             |            +----3V3---+----3V3---+
                                    |                             |            +----GND---+----GND---+
                                    |                             |
                                    |                             |         +--------+
                                    | GPIO26  <--> SDA (Bus B)    |---- SDA | DS3231 |
                                    | GPIO27  ---> SCL (Bus B)    |---- SCL |  RTC   |
                                    |                             |         +--------+
                                    |                             |
                                    |      SPI SW (ST7565)        |         +----------------------+
                                    | GPIO18  ---> CLK/SCL        |----CLK->| ST7565 NHD C12864    |
                                    | GPIO23  ---> SI/MOSI        |----SI-->| 128x64 LCD           |
                                    | GPIO5   ---> CS             |----CS-->|                      |
                                    | GPIO21  ---> RS/DC          |----DC-->| RST, DC, CS, CLK, SI |
                                    | GPIO19  ---> RSE/RST        |----RST->| VCC, GND             |
                                    |                             |         +----------------------+
                                    |                             |
                                    |      UART2 (por defecto)    |         +----------------------+
                                    | GPIO16  <--- RX2            |<---TX---| DYPlayer audio       |
                                    | GPIO17  ---> TX2            |----RX-->| módulo reproductor   |
                                    |                             |         | SPK+/- -> Altavoz    |
                                    +-----------------------------+         +----------------------+
```

## 6. Diagrama de cableado simplificado (referencia)

```text
ESP32 DEVKIT V1
┌──────────────────────────────────────────┐
│ 3V3  o                             o VIN │
│ GND  o                             o GND │
│ D15  o── SDA ──┬── MPU6050 SDA           │
│ D2   o──[220R]─┤── BMP280 SDA            │
│ D4   o── SCL ──┤── AM2320 SDA            │
│ RX2  o         ├── MPU6050 SCL           │
│ TX2  o         ├── BMP280 SCL            │
│ D5   o── CS    └── AM2320 SCL            │
│ D18  o── CLK                             │
│ D19  o── RST      D26 o── SDA ── DS3231  │
│ D21  o── DC       D27 o── SCL ── DS3231  │
│ RX0  o                                   │
│ TX0  o            D32 o── BTN +          │
│ D22  o            D33 o── BTN VOZ        │
│ D23  o── SI       D25 o                  │
│ ...               D26 o (I2C B SDA)      │
│                   D27 o (I2C B SCL)      │
│ D13  o── BTN -    D14 o                  │
│ D12  o── BTN CFG  D12 o (strapping)      │
└──────────────────────────────────────────┘

Botones: GPIO ---[Pulsador]--- GND  (ezButton usa INPUT_PULLUP)
LED:     GPIO2 ---[330R]--- LED --- GND
DYPlayer: ESP32 RX2(GPIO16) <-> DY TX, ESP32 TX2(GPIO17) <-> DY RX
```

> El diagrama simplificado es orientativo para ubicación funcional; usar el pinout físico real de la placa DOIT DevKit V1 al cablear.

## 7. Observaciones y pendientes de validación

1. **GPIO12 (strapping):** usado como `buttonMenuConfigure`. Validar que no altere el voltaje de boot (MTDI). Si hay problemas de arranque, mover a otro GPIO.
2. **DYPlayer UART por defecto:** `HardwareSerial(2)` se inicializa sin `begin(baud, config, rx, tx)` explícito. Confirmar en hardware que los pines RX2/TX2 del DevKit coinciden con GPIO16/GPIO17.
3. **Niveles lógicos:** ESP32 es 3.3V. Confirmar si display ST7565, DYPlayer y DS3231 están alimentados/adaptados a 3.3V o si requieren conversión de nivel.
4. **Pull-ups I2C:** verificar resistencias pull-up externas/integradas en ambos buses, especialmente con cableado largo en vehículo.
5. **Definiciones no usadas:** `CorU8G2.h` define `_SDA 32` y `_SCL 35`, pero el display actual usa SPI software y el bus I2C activo se define en `main.cpp` como GPIO15/GPIO4. Limpiar o documentar estas macros para evitar confusión.
6. **Alimentación y masa:** no definida en código. Asegurar GND común entre ESP32, sensores, display, DYPlayer y fuente del vehículo (con regulación adecuada).
7. **Pines de contraste/backlight del ST7565:** no controlados por GPIO en el código; dependen del módulo físico.

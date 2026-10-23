# Biblioteca LCD (controlador ST7066U / HD44780, bus de 4 bits)

El controlador original de estos displays es el **HD44780 de Hitachi**, que ya no se fabrica.
Los módulos actuales traen chips compatibles, como el **Sitronix ST7066U** (uno de los más usados),
el Samsung KS0066U / S6A0069, el Sunplus SPLC780D, el Novatek NT3881D, el Aiptek AIP31066 o el
Epson SED1278. Como usa sólo el set de instrucciones común, esta biblioteca sirve para cualquiera de ellos (más detalles en `driver/ST7066U.h`).

La aplicación sólo incluye `#include <LCD.h>`.

## Archivos para el usuario (raíz)

| Capa | Archivo | Responsabilidad |
|------|---------|-----------------|
| 2 - API | `LCD.h` / `LCD.c` | Texto, cursor, desplazamientos, display on/off, caracteres de usuario (CGRAM) |
| 0 - Hardware | `LCD_Hardware.h` | **Configuración y portabilidad**: pines, demoras, modo de espera. Único archivo que usa funciones de Arduino |

## Archivos internos (`driver/`) — no hace falta tocarlos

| Capa | Archivo | Responsabilidad |
|------|---------|-----------------|
| 1 - Controlador | `driver/ST7066U.h` / `driver/ST7066U.c` | Set de instrucciones, inicialización, envío en nibbles, tiempos / busy flag |

Las constantes que recibe `LCD_Init` (`LCD_2LINE`, `LCD_CURSOROFF`, `LCD_5x8DOTS`, ...) están
definidas en `driver/ST7066U.h`, pero llegan a la aplicación a través de `LCD.h`.

Cada capa sólo usa la inmediatamente inferior:

```
main.cpp ──> LCD.h ──> driver/ST7066U.h ──> LCD_Hardware.h ──> Arduino.h
```

## Modo de espera

Se elige con `LCD_MODO_ESPERA` en `LCD_Hardware.h`, o desde `platformio.ini`:

```ini
build_flags = -D LCD_MODO_ESPERA=1
```

| Valor | Modo | Conexión de RW |
|-------|------|----------------|
| `LCD_ESPERA_DEMORA` (0, por defecto) | Demora fija mayor al máximo del datasheet | A GND (comentar `LCD_RW_PIN`) o a un pin |
| `LCD_ESPERA_BUSY_FLAG` (1) | Lee el busy flag hasta que el LCD se libera | A un pin (`LCD_RW_PIN`), obligatorio |

## Portar a avr-gcc sin Arduino

Reescribir sólo las macros de `LCD_Hardware.h` (el contrato de cada una está documentado ahí),
por ejemplo con `PORTx`/`DDRx`/`PINx` y `_delay_us`/`_delay_ms` de `<util/delay.h>` (requieren `F_CPU`).
El driver y la API no cambian. Las demoras se llaman siempre con constantes, como exige `<util/delay.h>`.

La documentación de cada función está en su `.h`.

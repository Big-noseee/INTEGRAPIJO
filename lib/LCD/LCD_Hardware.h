/**********************************************************************************************************
*                                               LCD
*                   CAPA 0 - Hardware: pines, demoras y configuración de la placa
*
*						<Copyright>
*
*						<Copyright or distribution terms>
*
*
*********************************************************************************************************/

/*********************************************************************************************************
*                                               <File description>
*
* Filename	: LCD_Hardware.h
* Version	: 1.2.0
* Programmer(s) : NEF
* Refactor(s)   : AMW + Claude (Anthropic), "vibe refactored" en la versión 1.2.0 (octubre 2026)
**********************************************************************************************************
*  Note(s):
*
*   QUÉ HACE ESTE ARCHIVO
*   ---------------------
*   Es la capa más baja de la biblioteca: la única que "toca" el hardware del
*   microcontrolador. Dice a qué pin está conectada cada señal del display y cómo se
*   escribe, se lee y se espera. Es también el ÚNICO archivo que depende de Arduino.
*
*   Las capas de arriba (driver/ST7066U y LCD) nunca llaman a digitalWrite(), pinMode()
*   ni delay(): sólo usan las macros que se definen acá. Por eso, si cambia el
*   conexionado o se quiere dejar de usar Arduino, se modifica este archivo y nada más.
*   A esta idea se la llama "capa de abstracción de hardware" (HAL, Hardware
*   Abstraction Layer).
*
*   SEÑALES DEL DISPLAY
*   -------------------
*   El display se maneja en "modo 4 bits": de las 8 líneas de datos (D0..D7) sólo se
*   conectan D4..D7, y cada byte se manda en dos mitades de 4 bits llamadas nibbles
*   (primero el nibble alto, después el bajo). Así se ahorran 4 pines del micro.
*
*       Señal   Pin Arduino   Pin ATmega328P   Función
*       RS      D8            PB0              Register Select: 0 = instrucción, 1 = dato
*       RW      D7 (o GND)    PD7              Read/Write: 0 = el micro escribe, 1 = el micro lee
*       E       D6            PD6              Enable: el display toma el nibble en el flanco
*                                              descendente (cuando E pasa de 1 a 0)
*       D4      D9            PB1              Bus de datos, bit 4
*       D5      D10           PB2              Bus de datos, bit 5
*       D6      D11           PB3              Bus de datos, bit 6
*       D7      D12           PB4              Bus de datos, bit 7 (al leer, es el busy flag)
*
*   PORTAR A AVR-GCC (SIN ARDUINO)
*   ------------------------------
*   Hay que reescribir cada macro usando los registros del puerto correspondiente:
*       DDRx    registro de dirección: bit en 1 = pin de salida, bit en 0 = pin de entrada
*       PORTx   registro de salida: bit en 1 = pin en alto, bit en 0 = pin en bajo
*       PINx    registro de entrada: refleja el nivel actual de cada pin
*   y las demoras con _delay_us() / _delay_ms() de <util/delay.h>. Esas funciones
*   necesitan que F_CPU (frecuencia del reloj, 16 MHz en el Nano) esté definido y que
*   el argumento sea una constante; la biblioteca siempre las llama con constantes.
*
*   Lo que tiene que hacer cada macro (su "contrato"):
*       LCD_RS(x) LCD_RW(x) LCD_E(x)        Pone la señal en 0 si x == 0, o en 1 si x != 0
*       LCD_D4(x) .. LCD_D7(x)              Ídem para las líneas de datos
*       LCD_LEER_D7()                       Devuelve 0 si D7 está en bajo, distinto de 0 si está en alto
*       LCD_BUS_SALIDA()                    Configura D4..D7 como salidas
*       LCD_BUS_ENTRADA()                   Configura D4..D7 como entradas (sólo modo busy flag)
*       LCD_PINES_INIT()                    Configura todas las señales como salida y en 0
*       LCD_DELAY_US(us)                    Espera al menos "us" microsegundos
*       LCD_DELAY_MS(ms)                    Espera al menos "ms" milisegundos
*
*********************************************************************************************************/

/*********************************************************************************************************
 *
 * \file		LCD_Hardware.h
 * \brief		Capa 0: acceso a los pines del display, demoras y modo de espera
 * \date		14 de octubre del 2020
 * \author		Nicolas Ferragamo nferragamo@est.frba.utn.edu.ar
 * \version     1.2.0
*********************************************************************************************************/

/*********************************************************************************************************
 *** MODULO
*********************************************************************************************************/

#ifndef LCD_HARDWARE_H
#define LCD_HARDWARE_H

/*********************************************************************************************************
 *** INCLUDES GLOBALES
*********************************************************************************************************/

// Va fuera del bloque extern "C" porque, cuando se compila como C++, Arduino.h
// incluye código C++ que no puede quedar dentro de ese bloque
#include <Arduino.h>

#ifdef __cplusplus
extern "C" {
#endif

/*********************************************************************************************************
 *** DEFINES GLOBALES
*********************************************************************************************************/

// Modo de espera
// ---------------------------------------------------------------------------
// El controlador del display es lento comparado con el micro: cada instrucción tarda
// entre 37 us y 1,52 ms en ejecutarse, y mientras tanto no acepta otra. Hay dos formas
// de esperar a que termine:
//
// LCD_ESPERA_DEMORA     Se espera un tiempo fijo, un poco mayor al máximo que indica la
//                       hoja de datos (datasheet). Nunca se lee el display, así que RW
//                       puede ir directo a GND. Es la forma más usada.
// LCD_ESPERA_BUSY_FLAG  Se lee el busy flag ("bandera de ocupado", que sale por D7)
//                       hasta que vale 0. Se espera sólo lo justo, pero hace falta un
//                       pin más para RW (LCD_RW_PIN).
//
// Se elige acá, o desde platformio.ini sin tocar este archivo:
//     build_flags = -D LCD_MODO_ESPERA=1
#define     LCD_ESPERA_DEMORA       0
#define     LCD_ESPERA_BUSY_FLAG    1

#ifndef     LCD_MODO_ESPERA
#define     LCD_MODO_ESPERA         LCD_ESPERA_DEMORA
#endif

// Pines del Arduino a los que está conectada cada señal del display
// ---------------------------------------------------------------------------
#define     LCD_RS_PIN      4         //!< RS: 0 = instrucción, 1 = dato
#define     LCD_E_PIN       5         //!< E: habilita la transferencia
#define     LCD_D4_PIN      6         //!< Bus de datos, bit 4
#define     LCD_D5_PIN      7         //!< Bus de datos, bit 5
#define     LCD_D6_PIN      8         //!< Bus de datos, bit 6
#define     LCD_D7_PIN      9         //!< Bus de datos, bit 7 (al leer, es el busy flag)

// RW: 0 = escritura, 1 = lectura.
// En modo LCD_ESPERA_DEMORA el micro nunca lee, así que RW puede cablearse a GND
// (escritura fija). En ese caso comentar este define: el pin queda libre para otro uso.
// Si está definido, el pin se mantiene en 0 y sólo pasa a 1 al leer el busy flag.
#define     LCD_RW_PIN      7

// Error de compilación si se pide leer el busy flag pero RW no está conectado a un pin
#if (LCD_MODO_ESPERA == LCD_ESPERA_BUSY_FLAG) && !defined(LCD_RW_PIN)
#error "LCD_ESPERA_BUSY_FLAG necesita RW conectado a un pin: defina LCD_RW_PIN"
#endif

/*********************************************************************************************************
 *** MACROS GLOBALES
*********************************************************************************************************/

// Nota sobre las macros
// ---------------------------------------------------------------------------
// Una macro no es una función: el preprocesador reemplaza el texto antes de compilar.
// Por ejemplo, LCD_E(1) se convierte en digitalWrite(6, (1)).
// Las macros de varias instrucciones se escriben dentro de do { ... } while (0) para
// que se comporten como una sola instrucción, por ejemplo dentro de un if sin llaves.

// Escritura de cada señal (x = 0 / 1)
// ---------------------------------------------------------------------------
#define     LCD_RS(x)           digitalWrite(LCD_RS_PIN, (x))
#define     LCD_E(x)            digitalWrite(LCD_E_PIN,  (x))
#define     LCD_D4(x)           digitalWrite(LCD_D4_PIN, (x))
#define     LCD_D5(x)           digitalWrite(LCD_D5_PIN, (x))
#define     LCD_D6(x)           digitalWrite(LCD_D6_PIN, (x))
#define     LCD_D7(x)           digitalWrite(LCD_D7_PIN, (x))

#ifdef LCD_RW_PIN
#define     LCD_RW(x)           digitalWrite(LCD_RW_PIN, (x))
#define     LCD_RW_INIT()       do { pinMode(LCD_RW_PIN, OUTPUT); LCD_RW(LOW); } while (0)
#else
#define     LCD_RW_INIT()       do { } while (0)    // RW cableado a GND: no hay nada que configurar
#endif

// Lectura de D7 (busy flag). Sólo tiene sentido con el bus como entrada y RW = 1
// ---------------------------------------------------------------------------
#define     LCD_LEER_D7()       digitalRead(LCD_D7_PIN)

// Dirección del bus de datos D4..D7
// ---------------------------------------------------------------------------
// Normalmente el micro escribe, así que el bus es de salida. Para leer el busy flag
// el bus tiene que pasar a entrada: si el micro y el display manejaran la misma línea
// a la vez (uno en 1 y el otro en 0) habría un cortocircuito entre ambas salidas.
#define     LCD_BUS_SALIDA()    do {                                \
                                    pinMode(LCD_D4_PIN, OUTPUT);    \
                                    pinMode(LCD_D5_PIN, OUTPUT);    \
                                    pinMode(LCD_D6_PIN, OUTPUT);    \
                                    pinMode(LCD_D7_PIN, OUTPUT);    \
                                } while (0)

#define     LCD_BUS_ENTRADA()   do {                                \
                                    pinMode(LCD_D4_PIN, INPUT);     \
                                    pinMode(LCD_D5_PIN, INPUT);     \
                                    pinMode(LCD_D6_PIN, INPUT);     \
                                    pinMode(LCD_D7_PIN, INPUT);     \
                                } while (0)

// Configuración inicial: todas las señales como salida y en 0
// ---------------------------------------------------------------------------
#define     LCD_PINES_INIT()    do {                                \
                                    pinMode(LCD_RS_PIN, OUTPUT);    \
                                    pinMode(LCD_E_PIN,  OUTPUT);    \
                                    LCD_BUS_SALIDA();               \
                                    LCD_RS(LOW);                    \
                                    LCD_E(LOW);                     \
                                    LCD_D4(LOW);                    \
                                    LCD_D5(LOW);                    \
                                    LCD_D6(LOW);                    \
                                    LCD_D7(LOW);                    \
                                    LCD_RW_INIT();                  \
                                } while (0)

// Demoras
// ---------------------------------------------------------------------------
// Son demoras "bloqueantes": el micro no hace otra cosa mientras espera.
// delay() usa el Timer0 que configura Arduino, por eso necesita las interrupciones
// habilitadas (en setup() y loop() ya lo están).
#define     LCD_DELAY_US(us)    _delay_us(us)
#define     LCD_DELAY_MS(ms)    _delay_ms(ms)

#ifdef __cplusplus
}
#endif

#endif /* LCD_HARDWARE_H */

/*********************************************************************************************************
*                                               LCD
*                       CAPA 1 - Driver del controlador ST7066U (compatible HD44780)
*
*                                   <Copyright>
*
*						<Copyright or distribution terms>
*
*
*********************************************************************************************************/

/*********************************************************************************************************
*                                               <File description>
*
* Filename	: ST7066U.c
* Version	: 1.2.0
* Programmer(s) : NEF
* Refactor(s)   : AMW + Claude (Anthropic), "vibe refactored" en la versión 1.2.0 (octubre 2026)
**********************************************************************************************************
*  Note(s): La documentación de las funciones públicas está en ST7066U.h.
*   Los tiempos salen del datasheet del ST7066U (con el oscilador interno de 270 kHz).
*
*********************************************************************************************************/

/*********************************************************************************************************
 *
 * \file		ST7066U.c
 * \brief		Capa 1: implementación del driver del controlador ST7066U
 * \date		14 de octubre del 2020
 * \author		Nicolas Ferragamo nferragamo@est.frba.utn.edu.ar
 * \version     1.2.0
*********************************************************************************************************/

/*********************************************************************************************************
 *** INCLUDES
*********************************************************************************************************/

#include "ST7066U.h"

/*********************************************************************************************************
 *** DEFINES PRIVADOS AL MODULO
*********************************************************************************************************/

#define     LCD_TRUE        0x1
#define     LCD_FALSE       0x0

// Tiempos de espera: el mínimo que pide el datasheet más un margen de seguridad.
// Son constantes porque así lo requieren _delay_us / _delay_ms (ver LCD_Hardware.h).
#define     LCD_T_ENCENDIDO_MS      50      //!< Arranque interno del display (mín. 40 ms)
#define     LCD_T_INIT_PRIMERO_MS   5       //!< Tras el 1er nibble 0x3 de la inicialización (mín. 4,1 ms)
#define     LCD_T_INIT_US           150     //!< Tras los demás nibbles de la inicialización (mín. 100 us)
#define     LCD_T_LENTO_MS          2       //!< Clear display y Return home (tardan hasta 1,52 ms)
#define     LCD_T_RAPIDO_US         50      //!< Las demás instrucciones y los datos (hasta 37 us)
#define     LCD_T_PULSO_US          1       //!< Ancho del pulso de E (mín. 460 ns) y espera hasta
                                            //!< que el dato leído sea válido (máx. 360 ns)

#define     LCD_NIBBLE_INIT_8BITS   0x03    //!< Nibble alto de "function set, bus de 8 bits"
#define     LCD_NIBBLE_INIT_4BITS   0x02    //!< Nibble alto de "function set, bus de 4 bits"

/*********************************************************************************************************
 *** MACROS PRIVADAS AL MODULO
*********************************************************************************************************/

/*********************************************************************************************************
 *** TIPOS DE DATOS PRIVADOS AL MODULO
*********************************************************************************************************/

/*********************************************************************************************************
 *** TABLAS PRIVADAS AL MODULO
*********************************************************************************************************/

/*********************************************************************************************************
 *** VARIABLES GLOBALES PUBLICAS
*********************************************************************************************************/

/*********************************************************************************************************
 *** VARIABLES GLOBALES PRIVADAS AL MODULO
*********************************************************************************************************/

/*********************************************************************************************************
 *** PROTOTIPO DE FUNCIONES PRIVADAS AL MODULO
*********************************************************************************************************/

static void LCD_WriteNibble (uint8_t nibble);
static void LCD_Write (uint8_t dato);
static void LCD_WaitReady (uint8_t comando_lento);

/*********************************************************************************************************
 *** FUNCIONES PRIVADAS AL MODULO
*********************************************************************************************************/

/**
 *	\fn         static void LCD_WriteNibble(uint8_t nibble)
 *	\brief      Pone los 4 bits bajos de "nibble" en D4..D7 y genera un pulso en E
 *  \details    Primero se ponen los datos en el bus y después se hace el pulso: el
 *              display lee el bus en el flanco descendente de E (cuando pasa de 1 a 0),
 *              así que en ese momento los datos tienen que estar estables.
 *
 *                  D4..D7  ====X======= dato válido =======X====
 *                  E       ________/‾‾‾‾‾‾‾‾‾‾‾‾\_______________
 *                                               ^ acá lee el display
 *
 *  \param      [in] nibble  valor a enviar (sólo se usan los bits 0 a 3)
 */
static void LCD_WriteNibble (uint8_t nibble)
{
    LCD_D4((nibble     ) & 0x01);       // se aísla cada bit con desplazamiento (>>) y máscara (& 0x01)
    LCD_D5((nibble >> 1) & 0x01);
    LCD_D6((nibble >> 2) & 0x01);
    LCD_D7((nibble >> 3) & 0x01);

    LCD_E(LCD_TRUE);
    LCD_DELAY_US(LCD_T_PULSO_US);       // E tiene que estar en 1 un tiempo mínimo
    LCD_E(LCD_FALSE);                   // flanco descendente: el display toma el nibble
    LCD_DELAY_US(LCD_T_PULSO_US);       // tiempo mínimo antes del próximo pulso
}

/**
 *	\fn         static void LCD_Write(uint8_t dato)
 *	\brief      Envía un byte por el bus de 4 bits: primero el nibble alto y después el bajo
 *  \details    No toca RS: eso lo hacen LCD_WriteCMD y LCD_WriteData antes de llamarla.
 *  \param      [in] dato  byte a enviar
 */
static void LCD_Write (uint8_t dato)
{
    LCD_WriteNibble(dato >> 4);         // nibble alto: bits 7..4 pasan a la posición 3..0
    LCD_WriteNibble(dato & 0x0F);       // nibble bajo: bits 3..0
}

/**
 *	\fn         static void LCD_WaitReady(uint8_t comando_lento)
 *	\brief      Espera a que el controlador termine la operación que se le mandó
 *  \details    Según LCD_MODO_ESPERA (ver LCD_Hardware.h):
 *              - LCD_ESPERA_DEMORA: espera un tiempo fijo, largo o corto según la operación.
 *              - LCD_ESPERA_BUSY_FLAG: lee el busy flag (BF) hasta que vale 0.
 *                Con RS = 0 y RW = 1 el display pone en el bus BF (en D7) y la dirección
 *                actual. En modo 4 bits la lectura también son dos nibbles: el primero
 *                trae BF y el segundo se lee sólo para completar el byte, y se descarta.
 *                Si el display no está conectado o no responde, se queda esperando.
 *  \param      [in] comando_lento  distinto de 0 si la operación fue Clear display o Return home
 */
static void LCD_WaitReady (uint8_t comando_lento)
{
#if LCD_MODO_ESPERA == LCD_ESPERA_BUSY_FLAG
    uint8_t ocupado;

    (void) comando_lento;               // en este modo no se usa: se evita el warning de "no usado"

    LCD_BUS_ENTRADA();                  // primero el micro suelta el bus...
    LCD_RS(LCD_FALSE);
    LCD_RW(LCD_TRUE);                   // ...y recién después el display empieza a manejarlo
    do
    {
        LCD_E(LCD_TRUE);
        LCD_DELAY_US(LCD_T_PULSO_US);   // espera a que el dato sea válido
        ocupado = (LCD_LEER_D7() != 0); // primer nibble: BF está en D7
        LCD_E(LCD_FALSE);
        LCD_DELAY_US(LCD_T_PULSO_US);

        LCD_E(LCD_TRUE);                // segundo nibble: se descarta
        LCD_DELAY_US(LCD_T_PULSO_US);
        LCD_E(LCD_FALSE);
        LCD_DELAY_US(LCD_T_PULSO_US);
    } while (ocupado);
    LCD_RW(LCD_FALSE);                  // el display deja de manejar el bus...
    LCD_BUS_SALIDA();                   // ...y el micro lo vuelve a tomar

#else /* LCD_ESPERA_DEMORA */
    if (comando_lento)
    {
        LCD_DELAY_MS(LCD_T_LENTO_MS);
    }
    else
    {
        LCD_DELAY_US(LCD_T_RAPIDO_US);
    }
#endif
}

/*********************************************************************************************************
 *** FUNCIONES GLOBALES AL MODULO
*********************************************************************************************************/

void LCD_InitController (uint8_t function_set)
{
    LCD_PINES_INIT();
    LCD_DELAY_MS(LCD_T_ENCENDIDO_MS);

    // Al encender, el display arranca en modo 8 bits, pero si el micro se reseteó sin
    // cortar la alimentación puede seguir en modo 4 bits, incluso a mitad de un byte.
    // Mandar 0x3 (function set, 8 bits) tres veces lo lleva a modo 8 bits desde
    // cualquiera de esos estados. En modo 8 bits sólo importa el nibble alto (D0..D3 no
    // están conectados), por eso se mandan nibbles sueltos. Mientras tanto el busy flag
    // todavía no se puede leer, así que se usan demoras fijas en ambos modos.
    LCD_RS(LCD_FALSE);
    LCD_WriteNibble(LCD_NIBBLE_INIT_8BITS);
    LCD_DELAY_MS(LCD_T_INIT_PRIMERO_MS);
    LCD_WriteNibble(LCD_NIBBLE_INIT_8BITS);
    LCD_DELAY_US(LCD_T_INIT_US);
    LCD_WriteNibble(LCD_NIBBLE_INIT_8BITS);
    LCD_DELAY_US(LCD_T_INIT_US);
    LCD_WriteNibble(LCD_NIBBLE_INIT_4BITS);    // a partir de acá el bus es de 4 bits
    LCD_DELAY_US(LCD_T_INIT_US);

    // Ya en modo 4 bits, se configura con instrucciones completas
    LCD_WriteCMD(LCD_FUNCTIONSET | LCD_4BITMODE | function_set);
    LCD_WriteCMD(LCD_DISPLAYCONTROL | LCD_DISPLAYOFF);
    LCD_WriteCMD(LCD_CLEARDISPLAY);
    LCD_WriteCMD(LCD_ENTRYMODESET | LCD_ENTRYINCREMENT);    // el cursor avanza, el display queda quieto
}


void LCD_WriteCMD (uint8_t comando)
{
    // Clear display (0x01) y Return home (0x02 o 0x03) son las únicas instrucciones lentas.
    // (comando & 0xFE) borra el bit 0, así 0x02 y 0x03 dan lo mismo.
    uint8_t lento = (comando == LCD_CLEARDISPLAY) || ((comando & 0xFE) == LCD_RETURNHOME);

    LCD_RS(LCD_FALSE);                  // RS = 0: lo que sigue es una instrucción
    LCD_Write(comando);
    LCD_WaitReady(lento);
}


void LCD_WriteData (uint8_t dato)
{
    LCD_RS(LCD_TRUE);                   // RS = 1: lo que sigue es un dato
    LCD_Write(dato);
    LCD_WaitReady(LCD_FALSE);
}

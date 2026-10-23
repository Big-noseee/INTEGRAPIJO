/*********************************************************************************************************
*                                               LCD
*                       CAPA 2 - API de alto nivel del display LCD
*
*                                   <Copyright>
*
*                               <Copyright or distribution terms>
*
*
*********************************************************************************************************/

/*********************************************************************************************************
*                                               <File description>
*
* Filename	: LCD.c
* Version	: 1.2.0
* Programmer(s) : NEF
* Refactor(s)   : AMW + Claude (Anthropic), "vibe refactored" en la versión 1.2.0 (octubre 2026)
**********************************************************************************************************
*  Note(s): La documentación de cada función pública está en LCD.h. Acá sólo se
*   comenta cómo está hecha cada una.
*
*   Todas las funciones de esta capa se arman con dos funciones del driver:
*       LCD_WriteCMD(instrucción)   para dar órdenes al display (borrar, mover el cursor, ...)
*       LCD_WriteData(dato)         para escribir un carácter en la posición del cursor
*
*********************************************************************************************************/

/*********************************************************************************************************
 *
 * \file		LCD.c
 * \brief		Capa 2: implementación de las funciones de alto nivel del display LCD
 * \date		14 de octubre del 2020
 * \author		Nicolas Ferragamo nferragamo@est.frba.utn.edu.ar
 * \version     1.2.0
*********************************************************************************************************/

/*********************************************************************************************************
 *** INCLUDES
*********************************************************************************************************/

#include "LCD.h"

/*********************************************************************************************************
 *** DEFINES PRIVADOS AL MODULO
*********************************************************************************************************/

#define     LCD_DIR_LINEA_1     0x00    //!< Dirección de DDRAM donde empieza la fila 1
#define     LCD_DIR_LINEA_2     0x40    //!< Dirección de DDRAM donde empieza la fila 2

/*********************************************************************************************************
 *** MACROS PRIVADAS AL MODULO
*********************************************************************************************************/

/*********************************************************************************************************
 *** TIPOS DE DATOS PRIVADOS AL MODULO
*********************************************************************************************************/

/*********************************************************************************************************
 *** TABLAS PRIVADAS AL MODULO
*********************************************************************************************************/

/***
* \var		LCD_CharactersCGRAM[ ]
* \brief    Dibujos de los 8 caracteres de usuario que LCD_InitCGRAM() carga en la CGRAM
* \details  Cada carácter es una matriz de 5 columnas x 8 filas de puntos y ocupa 8 bytes,
*           uno por fila, de arriba hacia abajo. En cada byte sólo se usan los 5 bits
*           menos significativos: el bit 4 es la columna de la izquierda y el bit 0 la de
*           la derecha. Un bit en 1 es un punto encendido.
*
*           Ejemplo, el carácter 0x05 (flecha a la derecha):
*
*               byte    bits 4..0   dibujo
*               0x00    0 0 0 0 0   . . . . .
*               0x04    0 0 1 0 0   . . # . .
*               0x02    0 0 0 1 0   . . . # .
*               0x1F    1 1 1 1 1   # # # # #
*               0x02    0 0 0 1 0   . . . # .
*               0x04    0 0 1 0 0   . . # . .
*               0x00    0 0 0 0 0   . . . . .
*               0x00    0 0 0 0 0   . . . . .   <- fila 8: es la del cursor, conviene dejarla en 0
*
*           Para crear caracteres propios, cambiar los valores de esta tabla.
*/

static const uint8_t LCD_CharactersCGRAM[ ] = {
    0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x00,  //!< carácter 0x00 '|     ' una barra
    0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x00,  //!< carácter 0x01 '||    ' dos barras
    0x1C, 0x1C, 0x1C, 0x1C, 0x1C, 0x1C, 0x1C, 0x00,  //!< carácter 0x02 '|||   ' tres barras
    0x1E, 0x1E, 0x1E, 0x1E, 0x1E, 0x1E, 0x1E, 0x00,  //!< carácter 0x03 '||||  ' cuatro barras
    0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x00,  //!< carácter 0x04 '||||| ' cinco barras
    0x00, 0x04, 0x02, 0x1F, 0x02, 0x04, 0x00, 0x00,  //!< carácter 0x05 '->    ' flecha a la derecha
    0x00, 0x04, 0x08, 0x1F, 0x18, 0x14, 0x10, 0x00,  //!< carácter 0x06 '<-    ' flecha a la izquierda
    0x0E, 0x0E, 0x0F, 0x1F, 0x04, 0x0A, 0x11, 0x00   //!< carácter 0x07 '      ' muñequito

};

/*********************************************************************************************************
 *** VARIABLES GLOBALES PUBLICAS
*********************************************************************************************************/

/*********************************************************************************************************
 *** VARIABLES GLOBALES PRIVADAS AL MODULO
*********************************************************************************************************/

/**
* \var      LCD_EstadoDisplay
* \brief    Copia de los bits D (display), C (cursor) y B (blink) del display
* \details  Los tres bits se envían juntos en una misma instrucción (Display Control),
*           así que para cambiar uno hay que volver a mandar los otros dos como estaban.
*           Como el controlador no permite leerlos, se guarda acá una copia.
*           Es "static": sólo se puede usar desde este archivo.
*/
static uint8_t LCD_EstadoDisplay = LCD_DISPLAYOFF | LCD_CURSOROFF | LCD_BLINKOFF;

/*********************************************************************************************************
 *** PROTOTIPO DE FUNCIONES PRIVADAS AL MODULO
*********************************************************************************************************/

static void LCD_SetEstadoDisplay (uint8_t estado);

/*********************************************************************************************************
 *** FUNCIONES PRIVADAS AL MODULO
*********************************************************************************************************/

/**
 *	\fn         static void LCD_SetEstadoDisplay(uint8_t estado)
 *	\brief      Guarda el nuevo estado de los bits D, C y B y lo envía al display
 *  \details    La máscara (el AND con los tres flags) descarta cualquier otro bit que
 *              venga en "estado", para no mandar una instrucción distinta por error.
 *  \param      [in] estado  combinación de LCD_DISPLAYON/OFF, LCD_CURSORON/OFF, LCD_BLINKON/OFF
 */
static void LCD_SetEstadoDisplay (uint8_t estado)
{
    LCD_EstadoDisplay = estado & (LCD_DISPLAYON | LCD_CURSORON | LCD_BLINKON);
    LCD_WriteCMD(LCD_DISPLAYCONTROL | LCD_EstadoDisplay);
}

/*********************************************************************************************************
 *** FUNCIONES GLOBALES AL MODULO
*********************************************************************************************************/

/* ---------------------------- Inicialización ---------------------------------- */

void LCD_Init (uint8_t lines, uint8_t cursor, uint8_t dot_format)
{
    LCD_InitController(lines | dot_format);         // el driver lo deja apagado y borrado
    LCD_SetEstadoDisplay(LCD_DISPLAYON | cursor);   // se enciende con el cursor pedido
}


void LCD_InitCGRAM (void)
{
    uint8_t i;

    // Al apuntar a la CGRAM, los datos que siguen se guardan ahí y no en la DDRAM.
    // La dirección avanza sola después de cada byte, igual que el cursor.
    LCD_WriteCMD(LCD_SETCGRAMADDR);                 // dirección 0 de la CGRAM

    for (i = 0; i < sizeof(LCD_CharactersCGRAM); i++)  // los 64 bytes de la tabla, en orden
    {
        LCD_WriteData(LCD_CharactersCGRAM[i]);
    }

    // Hay que volver a apuntar a la DDRAM: si no, el próximo texto se escribiría en la CGRAM
    LCD_WriteCMD(LCD_SETDDRAMADDR | LCD_DIR_LINEA_1);  // fila 1, posición 0
}

/* ---------------------------- Escritura de texto ------------------------------ */

void LCD_Char2LCD (uint8_t caracter)
{
    LCD_WriteData(caracter);
}


void LCD_Msg2LCD (const char* msg)
{
    while (*msg != 0)           // hasta el '\0' que marca el fin del string
    {
        LCD_WriteData(*msg);
        msg++;                  // el puntero pasa al carácter siguiente
    }
}

/* ---------------------------- Borrado y posición ------------------------------ */

void LCD_Clear (void)
{
    LCD_WriteCMD(LCD_CLEARDISPLAY);
}


void LCD_RetHome (void)
{
    LCD_WriteCMD(LCD_RETURNHOME);
}


uint8_t LCD_SetCursor (uint8_t line, uint8_t pos)
{
    uint8_t direccion;

    // Primero se validan los parámetros: si algo está mal, no se envía nada
    if (pos >= LCD_POSICIONES_LINEA)
    {
        return LCD_ERROR;
    }

    // La fila 2 no empieza a continuación de la fila 1, sino en la dirección 0x40
    if (line == 1)
    {
        direccion = LCD_DIR_LINEA_1 + pos;
    }
    else if (line == 2)
    {
        direccion = LCD_DIR_LINEA_2 + pos;
    }
    else
    {
        return LCD_ERROR;
    }

    LCD_WriteCMD(LCD_SETDDRAMADDR | direccion);     // mover el cursor = cambiar la dirección de DDRAM
    return LCD_OK;
}

/* ---------------------------- Desplazamientos --------------------------------- */

void LCD_Desp2Izq (uint8_t cant)
{
    while (cant)                // una instrucción por cada posición
    {
        LCD_WriteCMD(LCD_CURSORSHIFT | LCD_DISPLAYMOVE | LCD_MOVELEFT);
        cant--;
    }
}


void LCD_Desp2Der (uint8_t cant)
{
    while (cant)
    {
        LCD_WriteCMD(LCD_CURSORSHIFT | LCD_DISPLAYMOVE | LCD_MOVERIGHT);
        cant--;
    }
}


void LCD_MoveCursorRight(void)
{
    LCD_WriteCMD(LCD_CURSORSHIFT | LCD_CURSORMOVE | LCD_MOVERIGHT);
}


void LCD_MoveCursorLeft(void)
{
    LCD_WriteCMD(LCD_CURSORSHIFT | LCD_CURSORMOVE | LCD_MOVELEFT);
}

/* ---------------------------- Display / cursor / blink ------------------------ */
/* Para encender un bit se usa OR (|) con su flag; para apagarlo, AND (&) con el   */
/* flag negado (~). Los demás bits quedan como estaban.                            */

void LCD_DisplayOff (void)
{
    LCD_SetEstadoDisplay(LCD_EstadoDisplay & ~LCD_DISPLAYON);
}


void LCD_DisplayOn (void)
{
    LCD_SetEstadoDisplay(LCD_EstadoDisplay | LCD_DISPLAYON);
}


void LCD_CursorOn (void)
{
    LCD_SetEstadoDisplay(LCD_EstadoDisplay | LCD_CURSORON);
}


void LCD_CursorOff (void)
{
    LCD_SetEstadoDisplay(LCD_EstadoDisplay & ~LCD_CURSORON);
}


void LCD_BlinkOn (void)
{
    LCD_SetEstadoDisplay(LCD_EstadoDisplay | LCD_BLINKON);
}


void LCD_BlinkOff (void)
{
    LCD_SetEstadoDisplay(LCD_EstadoDisplay & ~LCD_BLINKON);
}

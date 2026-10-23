/**********************************************************************************************************
*                                               LCD
*                       CAPA 1 - Driver del controlador ST7066U (compatible HD44780)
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
* Filename	: ST7066U.h
* Version	: 1.2.0
* Programmer(s) : NEF
* Refactor(s)   : AMW + Claude (Anthropic), "vibe refactored" en la versión 1.2.0 (octubre 2026)
**********************************************************************************************************
*  Note(s):
*
*   QUÉ HACE ESTE ARCHIVO
*   ---------------------
*   El display no se maneja punto por punto: tiene adentro un controlador (un chip
*   ST7066U, compatible con el clásico HD44780 de Hitachi) que recibe órdenes y se
*   encarga de dibujar. Este driver conoce el "idioma" de ese controlador:
*       - el set de instrucciones (los códigos de cada orden, definidos abajo)
*       - la secuencia de inicialización
*       - cómo mandar un byte en dos nibbles por el bus de 4 bits
*       - cuánto tarda cada instrucción, para esperar lo necesario
*   Para mover las señales y esperar usa las macros de LCD_Hardware.h, así que no
*   depende de Arduino.
*
*   EL CHIP CONTROLADOR
*   -------------------
*   El controlador original de estos displays fue el HD44780 de Hitachi. Se volvió un
*   estándar de hecho, y por eso a estos displays se los suele llamar "displays HD44780".
*   Hitachi lo dejó de fabricar, y hoy los módulos traen chips compatibles de otros
*   fabricantes, que respetan el mismo set de instrucciones y las mismas señales. El
*   ST7066U de Sitronix es uno de los más usados (por eso el nombre de este driver).
*   Otros compatibles conocidos:
*
*       Samsung     KS0066, KS0066U, S6A0069
*       Sunplus     SPLC780D (discontinuado)
*       Novatek     NT3881D
*       Aiptek      AIP31066 (común en módulos económicos)
*       Epson       SED1278
*
*   En módulos económicos el chip suele estar montado directamente sobre la placa y
*   tapado con una gota de resina negra ("chip on board"), así que no se puede leer
*   cuál es: hay que buscarlo en la hoja de datos del módulo.
*   Entre un compatible y otro, algunos tiempos cambian un poco; por eso este driver
*   espera siempre con margen sobre el peor caso.
*
*   INSTRUCCIONES
*   -------------
*   Cada instrucción es un byte. El bit en 1 más alto indica qué instrucción es, y los
*   bits de abajo son sus opciones ("flags"). Por ejemplo, Display Control es 0x08
*   (bit 3) y sus opciones son los bits 2, 1 y 0 (display, cursor, blink):
*
*       LCD_DISPLAYCONTROL | LCD_DISPLAYON | LCD_CURSORON  =  0x08 | 0x04 | 0x02  =  0x0E
*
*   Los flags que valen 0x00 (por ejemplo LCD_CURSOROFF) no cambian el valor: se usan
*   para que el código diga explícitamente qué opción se eligió.
*
*********************************************************************************************************/

/*********************************************************************************************************
 *
 * \file		ST7066U.h
 * \brief		Capa 1: driver de bajo nivel del controlador ST7066U
 * \date		14 de octubre del 2020
 * \author		Nicolas Ferragamo nferragamo@est.frba.utn.edu.ar
 * \version     1.2.0
*********************************************************************************************************/

/*********************************************************************************************************
 *** MODULO
*********************************************************************************************************/

#ifndef ST7066U_H
#define ST7066U_H

/*********************************************************************************************************
 *** INCLUDES GLOBALES
*********************************************************************************************************/

#include <stdint.h>                 // tipos de tamaño fijo: uint8_t = entero sin signo de 8 bits
#include "../LCD_Hardware.h"

#ifdef __cplusplus
extern "C" {
#endif

/*********************************************************************************************************
 *** DEFINES GLOBALES
*********************************************************************************************************/

// Instrucciones del controlador
// ---------------------------------------------------------------------------
#define LCD_CLEARDISPLAY        0x01    //!< Borra la DDRAM y lleva el cursor a 0
#define LCD_RETURNHOME          0x02    //!< Lleva el cursor a 0 y deshace los desplazamientos
#define LCD_ENTRYMODESET        0x04    //!< Qué pasa después de escribir un carácter
#define LCD_DISPLAYCONTROL      0x08    //!< Display, cursor y blink encendidos / apagados
#define LCD_CURSORSHIFT         0x10    //!< Mueve el cursor o desplaza el display
#define LCD_FUNCTIONSET         0x20    //!< Ancho del bus, cantidad de filas, tamaño de carácter
#define LCD_SETCGRAMADDR        0x40    //!< Apunta a una dirección de la CGRAM (+ dirección en bits 5..0)
#define LCD_SETDDRAMADDR        0x80    //!< Apunta a una dirección de la DDRAM (+ dirección en bits 6..0)

// Flags para LCD_ENTRYMODESET
// ---------------------------------------------------------------------------
#define LCD_ENTRYDECREMENT      0x00    //!< El cursor retrocede después de cada carácter
#define LCD_ENTRYINCREMENT      0x02    //!< El cursor avanza después de cada carácter
#define LCD_ENTRYSHIFTINCREMENT 0x01    //!< Además se desplaza el display con cada carácter
#define LCD_ENTRYSHIFTDECREMENT 0x00    //!< El display queda quieto

// Flags para LCD_DISPLAYCONTROL
// ---------------------------------------------------------------------------
#define LCD_DISPLAYON           0x04    //!< Bit D: muestra los caracteres
#define LCD_DISPLAYOFF          0x00
#define LCD_CURSORON            0x02    //!< Bit C: muestra el cursor (guion bajo)
#define LCD_CURSOROFF           0x00
#define LCD_BLINKON             0x01    //!< Bit B: parpadea la posición del cursor
#define LCD_BLINKOFF            0x00

// Flags para LCD_CURSORSHIFT
// ---------------------------------------------------------------------------
#define LCD_DISPLAYMOVE         0x08    //!< Desplaza todo el display
#define LCD_CURSORMOVE          0x00    //!< Mueve sólo el cursor
#define LCD_MOVERIGHT           0x04    //!< Hacia la derecha
#define LCD_MOVELEFT            0x00    //!< Hacia la izquierda

// Flags para LCD_FUNCTIONSET
// ---------------------------------------------------------------------------
#define LCD_8BITMODE            0x10    //!< Bus de 8 bits (D0..D7)
#define LCD_4BITMODE            0x00    //!< Bus de 4 bits (D4..D7): el que usa esta biblioteca
#define LCD_2LINE               0x08    //!< Dos filas
#define LCD_1LINE               0x00    //!< Una fila
#define LCD_5x10DOTS            0x04    //!< Caracteres de 5x10 puntos (sólo con una fila)
#define LCD_5x8DOTS             0x00    //!< Caracteres de 5x8 puntos

/*********************************************************************************************************
 *** MACROS GLOBALES
*********************************************************************************************************/

/*********************************************************************************************************
 *** TIPO DE DATOS GLOBALES
*********************************************************************************************************/

/*********************************************************************************************************
 *** VARIABLES GLOBALES
*********************************************************************************************************/

/*********************************************************************************************************
 *** PROTOTIPOS DE FUNCIONES GLOBALES
**********************************************************************************************************/

/**
 *	\fn         void LCD_InitController(uint8_t function_set)
 *	\brief      Configura los pines e inicializa el controlador en modo 4 bits
 *  \details    Sigue la "inicialización por instrucciones" del datasheet, que funciona
 *              en cualquier estado en que haya quedado el display (por ejemplo, si se
 *              resetea el micro sin cortar la alimentación del display):
 *                  1. espera más de 40 ms desde el encendido
 *                  2. nibble 0x3 tres veces: el display queda seguro en modo 8 bits
 *                  3. nibble 0x2: pasa a modo 4 bits
 *                  4. function set, display apagado, borrado y entry mode (el cursor avanza)
 *              El display queda APAGADO: lo enciende la capa de arriba (LCD_Init).
 *  \param      [in] function_set  LCD_1LINE o LCD_2LINE, combinado con | con
 *                                 LCD_5x8DOTS o LCD_5x10DOTS
 */
void LCD_InitController (uint8_t function_set);

/**
 *	\fn         void LCD_WriteCMD(uint8_t comando)
 *	\brief      Envía una instrucción al display (RS = 0) y espera a que termine de ejecutarla
 *  \param      [in] comando  instrucción a enviar, armada con los defines LCD_xxx
 */
void LCD_WriteCMD (uint8_t comando);

/**
 *	\fn         void LCD_WriteData(uint8_t dato)
 *	\brief      Envía un dato al display (RS = 1) y espera a que termine de guardarlo
 *  \details    El dato se guarda en la dirección actual de la DDRAM (un carácter a mostrar)
 *              o de la CGRAM (una fila de un carácter de usuario), según a cuál se haya
 *              apuntado por última vez.
 *  \param      [in] dato  byte a enviar
 */
void LCD_WriteData (uint8_t dato);

#ifdef __cplusplus
}
#endif

#endif /* ST7066U_H */

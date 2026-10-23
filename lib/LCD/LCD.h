/**********************************************************************************************************
*                                               LCD
*                       CAPA 2 - API de alto nivel del display LCD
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
* Filename	: LCD.h
* Version	: 1.2.0
* Programmer(s) : NEF
* Refactor(s)   : AMW + Claude (Anthropic), "vibe refactored" en la versión 1.2.0 (octubre 2026)
**********************************************************************************************************
*  Note(s):
*
*   QUÉ HACE ESTE ARCHIVO
*   ---------------------
*   Es la API (Application Programming Interface) de la biblioteca: el conjunto de
*   funciones que usa la aplicación. Es el único header que hay que incluir:
*
*       #include <LCD.h>
*
*   La biblioteca está organizada en capas; cada una usa sólo la de abajo:
*
*       LCD.h / LCD.c                   Capa 2 - API: texto, cursor, desplazamientos
*       driver/ST7066U.h / .c           Capa 1 - Driver: protocolo del controlador del display
*       LCD_Hardware.h                  Capa 0 - Hardware: pines y demoras
*
*   Las funciones de esta capa no se ocupan de los tiempos: cada una vuelve recién
*   cuando el display terminó de ejecutar la orden.
*
*   EJEMPLO DE USO
*   --------------
*       LCD_Init(LCD_2LINE, LCD_CURSOROFF, LCD_5x8DOTS);    // una vez, en setup()
*       LCD_Msg2LCD("Hola");                                // fila 1, desde la posición 0
*       LCD_SetCursor(2, 3);                                // fila 2, posición 3
*       LCD_Msg2LCD("mundo");
*
*   CONCEPTOS
*   ---------
*   DDRAM   (Display Data RAM) Memoria donde el display guarda los códigos de los
*           caracteres que muestra. Tiene 40 posiciones por fila, aunque un display
*           de 16x2 muestra sólo 16 por vez: lo visible es una "ventana" sobre la DDRAM.
*
*                       posición:  0      1     ...   15   |  16    ...   39
*               fila 1, dirección: 0x00   0x01  ...   0x0F |  0x10  ...   0x27
*               fila 2, dirección: 0x40   0x41  ...   0x4F |  0x50  ...   0x67
*                                  \_____ visibles _____/     \__ no visibles __/
*
*   CGROM   (Character Generator ROM) Tabla fija con el dibujo de cada carácter. Entre
*           0x20 y 0x7D coincide con ASCII (letras, números y signos), salvo algunos
*           casos según el modelo: por ejemplo, en muchos displays 0x5C es '¥' y no '\'.
*   CGRAM   (Character Generator RAM) Lugar para 8 caracteres dibujados por el
*           usuario, que se muestran con los códigos 0x00 a 0x07. Ver LCD_InitCGRAM().
*   Cursor  Posición de la DDRAM donde se escribe el próximo carácter. Después de cada
*           escritura avanza solo una posición a la derecha. Puede estar invisible
*           (lo normal) o verse como un guion bajo y/o un bloque que parpadea.
*
*********************************************************************************************************/

/*********************************************************************************************************
 *
 * \file		LCD.h
 * \brief		Capa 2: funciones de alto nivel para manejar el display LCD
 * \date		14 de octubre del 2020
 * \author		Nicolas Ferragamo nferragamo@est.frba.utn.edu.ar
 * \version     1.2.0
*********************************************************************************************************/

/*********************************************************************************************************
 *** MODULO
*********************************************************************************************************/

#ifndef LCD_H
#define LCD_H

/*********************************************************************************************************
 *** INCLUDES GLOBALES
*********************************************************************************************************/

#include "driver/ST7066U.h"     // trae las constantes LCD_xxx que reciben estas funciones

#ifdef __cplusplus
extern "C" {
#endif

/*********************************************************************************************************
 *** DEFINES GLOBALES
*********************************************************************************************************/

// Valores de retorno
#define     LCD_OK                  0       //!< La operación se realizó
#define     LCD_ERROR               1       //!< Algún parámetro era inválido: no se hizo nada

#define     LCD_POSICIONES_LINEA    40      //!< Posiciones de DDRAM por fila (visibles o no)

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

/* ---------------------------- Inicialización ---------------------------------- */

/**
 *	\fn         void LCD_Init(uint8_t lines, uint8_t cursor, uint8_t dot_format)
 *	\brief      Configura los pines y el display. Lo deja encendido, borrado y con el
 *              cursor en la fila 1, posición 0
 *  \details    Hay que llamarla una vez, antes que cualquier otra función de la biblioteca.
 *              Tarda unos 60 ms, porque espera a que el display termine su arranque interno.
 *              Los parámetros son constantes que se combinan con el operador | (OR bit a bit).
 *	\author     Nicolás Ferragamo
 *	\date       14 de octubre del 2020
 *  \param      [in] lines       cantidad de filas: LCD_1LINE o LCD_2LINE
 *  \param      [in] cursor      cómo se ve el cursor:
 *                                   LCD_CURSOROFF                  invisible
 *                                   LCD_CURSORON                   guion bajo
 *                                   LCD_BLINKON                    bloque que parpadea
 *                                   LCD_CURSORON | LCD_BLINKON     ambos
 *  \param      [in] dot_format  tamaño de cada carácter en puntos (píxeles): LCD_5x8DOTS o
 *                               LCD_5x10DOTS. El de 5x10 sólo se puede usar con LCD_1LINE
 */
void LCD_Init (uint8_t lines, uint8_t cursor, uint8_t dot_format);

/**
 *	\fn         void LCD_InitCGRAM(void)
 *	\brief      Carga en la CGRAM los 8 caracteres dibujados por el usuario
 *  \details    Copia la tabla LCD_CharactersCGRAM[ ] (en LCD.c, donde se explica cómo
 *              dibujar un carácter) a la CGRAM del display. Después, cada carácter se
 *              muestra con su código, de 0x00 a 0x07, por ejemplo LCD_Char2LCD(0x05).
 *              Deja el cursor en la fila 1, posición 0. Llamar después de LCD_Init().
 *	\author     Nicolás Ferragamo
 *	\date       14 de octubre del 2020
 */
void LCD_InitCGRAM (void);

/* ---------------------------- Escritura de texto ------------------------------ */

/**
 *	\fn         void LCD_Char2LCD(uint8_t caracter)
 *	\brief      Escribe un carácter en la posición del cursor y avanza el cursor una posición
 *	\author     Esteban Lemos
 *  \param      [in] caracter  código del carácter: 'A', '7', etc., o 0x00..0x07 para los
 *                             caracteres de la CGRAM
 */
void LCD_Char2LCD (uint8_t caracter);

/**
 *	\fn         void LCD_Msg2LCD(const char* msg)
 *	\brief      Escribe un string a partir de la posición del cursor
 *  \details    Escribe carácter por carácter hasta encontrar el '\0' que marca el fin
 *              del string. Ojo:
 *              - Al pasar la última columna visible NO salta sola a la fila siguiente:
 *                sigue escribiendo en las posiciones no visibles de la DDRAM. Para
 *                cambiar de fila usar LCD_SetCursor().
 *              - El carácter de usuario 0x00 no puede ir dentro de un string, porque se
 *                confunde con el '\0'. Para mostrarlo usar LCD_Char2LCD(0).
 *	\author     Esteban Lemos
 *  \param      [in] msg  string a mostrar, por ejemplo "Hola"
 */
void LCD_Msg2LCD (const char* msg);

/* ---------------------------- Borrado y posición ------------------------------ */

/**
 *	\fn         void LCD_Clear(void)
 *	\brief      Borra todo el display (lo llena de espacios) y lleva el cursor a la fila 1, posición 0
 *  \details    Es la instrucción más lenta del display: tarda alrededor de 1,5 ms.
 *	\author     Nicolás Ferragamo
 *	\date 		14 de octubre del 2020
 */
void LCD_Clear (void);

/**
 *	\fn         void LCD_RetHome(void)
 *	\brief      Lleva el cursor a la fila 1, posición 0, sin borrar el contenido
 *  \details    También deshace los desplazamientos hechos con LCD_Desp2Izq() / LCD_Desp2Der().
 *	\author     Nicolás Ferragamo
 *	\date 		14 de octubre del 2020
 */
void LCD_RetHome (void);

/**
 *	\fn         uint8_t LCD_SetCursor(uint8_t line, uint8_t pos)
 *	\brief      Ubica el cursor en una fila y posición
 *  \details    El próximo carácter se va a escribir ahí. Si algún parámetro está fuera
 *              de rango, el cursor no se mueve y la función devuelve LCD_ERROR.
 *	\author     Nicolás Ferragamo
 *	\date 		14 de octubre del 2020
 *  \param      [in] line  fila: 1 (arriba) o 2 (abajo). Se cuenta desde 1
 *  \param      [in] pos   posición dentro de la fila: 0 a 39. Se cuenta desde 0.
 *                         En un display de 16x2 se ven las posiciones 0 a 15
 *  \return     LCD_OK si se movió el cursor, LCD_ERROR si los parámetros eran inválidos
 */
uint8_t LCD_SetCursor (uint8_t line, uint8_t pos);

/* ---------------------------- Desplazamientos --------------------------------- */
/* Hay dos tipos de desplazamiento:                                                 */
/*  - del display (Desp2Izq / Desp2Der): corre todo el texto visible, las dos filas */
/*    juntas. La DDRAM no cambia: lo que se mueve es la "ventana" que se ve.        */
/*  - del cursor (MoveCursorLeft / MoveCursorRight): cambia sólo dónde se va a      */
/*    escribir el próximo carácter. El texto no se mueve.                           */

/**
 *	\fn         void LCD_Desp2Izq(uint8_t cant)
 *	\brief      Corre todo el texto visible hacia la izquierda
 *  \details    Llamándola repetidamente, con una demora entre llamadas, se logra un texto
 *              que se desplaza (marquesina). LCD_RetHome() vuelve a la posición original.
 *	\author     Nicolás Ferragamo
 *	\date 		14 de octubre del 2020
 *	\param 		[in] cant  cantidad de posiciones a desplazar
 */
void LCD_Desp2Izq (uint8_t cant);

/**
 *	\fn         void LCD_Desp2Der(uint8_t cant)
 *	\brief      Corre todo el texto visible hacia la derecha
 *  \details    LCD_RetHome() vuelve a la posición original.
 *	\author     Nicolás Ferragamo
 *	\date 		14 de octubre del 2020
 *	\param 		[in] cant  cantidad de posiciones a desplazar
 */
void LCD_Desp2Der (uint8_t cant);

/**
 *	\fn         void LCD_MoveCursorRight(void)
 *	\brief      Mueve el cursor una posición a la derecha, sin escribir nada
 *	\author     Nicolás Ferragamo
 *	\date 		14 de octubre del 2020
 */
void LCD_MoveCursorRight(void);

/**
 *	\fn         void LCD_MoveCursorLeft(void)
 *	\brief      Mueve el cursor una posición a la izquierda, sin borrar nada
 *	\author     Nicolás Ferragamo
 *	\date 		14 de octubre del 2020
 */
void LCD_MoveCursorLeft(void);

/* ---------------------------- Display / cursor / blink ------------------------ */
/* Cada función cambia sólo lo que dice su nombre: por ejemplo, LCD_CursorOn() no  */
/* modifica si el display está encendido ni si el cursor parpadea.                 */

/**
 *	\fn         void LCD_DisplayOff(void)
 *	\brief      Apaga el display: deja de mostrar los caracteres
 *  \details    El contenido no se pierde: queda guardado en la DDRAM y vuelve a verse
 *              con LCD_DisplayOn(). La luz de fondo (backlight) no se apaga, porque no la
 *              maneja el controlador.
 *	\author     Nicolás Ferragamo
 *	\date 		14 de octubre del 2020
 */
void LCD_DisplayOff (void);

/**
 *	\fn         void LCD_DisplayOn(void)
 *	\brief      Enciende el display: vuelve a mostrar el contenido de la DDRAM
 *	\author     Nicolás Ferragamo
 *	\date 		14 de octubre del 2020
 */
void LCD_DisplayOn (void);

/**
 *	\fn         void LCD_CursorOn(void)
 *	\brief      Muestra el cursor como un guion bajo en la posición donde se va a escribir
 *	\author     Nicolás Ferragamo
 *	\date 		14 de octubre del 2020
 */
void LCD_CursorOn (void);

/**
 *	\fn         void LCD_CursorOff(void)
 *	\brief      Oculta el guion bajo del cursor
 *	\author     Nicolás Ferragamo
 *	\date 		14 de octubre del 2020
 */
void LCD_CursorOff (void);

/**
 *	\fn         void LCD_BlinkOn(void)
 *	\brief      Hace parpadear un bloque lleno en la posición del cursor
 *	\author     Nicolás Ferragamo
 *	\date 		14 de octubre del 2020
 */
void LCD_BlinkOn (void);

/**
 *	\fn         void LCD_BlinkOff(void)
 *	\brief      Apaga el parpadeo de la posición del cursor
 *	\author     Nicolás Ferragamo
 *	\date 		14 de octubre del 2020
 */
void LCD_BlinkOff (void);

#ifdef __cplusplus
}
#endif

#endif /* LCD_H */

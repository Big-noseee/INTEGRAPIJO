/*
 * Ejemplo de uso de la biblioteca LCD
 *
 * Muestra en la fila 1 los nombres de 4 pulsadores (P1 a P4) y en la fila 2, debajo
 * de cada uno, si está apretado ("on") o suelto ("off").
 *
 * Conexión de los pulsadores: entre el pin y GND. Se usa la resistencia de pull-up
 * interna del micro (INPUT_PULLUP), así que el pin lee 1 con el pulsador suelto y
 * 0 con el pulsador apretado (lógica invertida o "activo en bajo").
 *
 * Conexión del display: ver lib/LCD/LCD_Hardware.h
 */

#include <Arduino.h>
#include <avr/io.h>
#include <avr/interrupt.h>
#include <LCD.h>


#define		BOT1		2		// pines de los pulsadores
#define		BOT2		3
#define		BOT3		4
#define		BOT4		5

void setup() {
	pinMode(BOT1,INPUT_PULLUP);
	pinMode(BOT2,INPUT_PULLUP);
	pinMode(BOT3,INPUT_PULLUP);
	pinMode(BOT4,INPUT_PULLUP);


	_delay_ms(1000);
	LCD_Init(LCD_2LINE,LCD_CURSOROFF, LCD_5x8DOTS);		// 2 filas, sin cursor, caracteres de 5x8
	LCD_InitCGRAM (); 									// inicializa la memoria de caracteres definidos por el usuario (CGRAM)


	LCD_Msg2LCD("Ingrese algo pf:");						// fila 1 (después de LCD_Init el cursor está ahí)
	LCD_SetCursor(2,0);									// fila 2, posición 0
	LCD_Msg2LCD(" off off off off");
}

void loop() {
	// Para cada pulsador se ubica el cursor debajo de su nombre y se escribe el state.
	// "on " lleva un espacio al final para tapar la tercera letra de "off".

	if(!digitalRead(BOT1))		// 0 = apretado (ver INPUT_PULLUP arriba)
	{
		LCD_SetCursor(2,1);
		LCD_Msg2LCD("on ");
	}
	else
	{
		LCD_SetCursor(2,1);
		LCD_Msg2LCD("off");
	}

	if(!digitalRead(BOT2))
	{
		LCD_SetCursor(2,5);
		LCD_Msg2LCD("on ");
	}
	else
	{
		LCD_SetCursor(2,5);
		LCD_Msg2LCD("off");
	}

	if(!digitalRead(BOT3))
	{
		LCD_SetCursor(2,9);
		LCD_Msg2LCD("on ");
	}
	else
	{
		LCD_SetCursor(2,9);
		LCD_Msg2LCD("off");
	}

	if(!digitalRead(BOT4))
	{
		LCD_SetCursor(2,13);
		LCD_Msg2LCD("on ");
	}
	else
	{
		LCD_SetCursor(2,13);
		LCD_Msg2LCD("off");
	} 
	
}



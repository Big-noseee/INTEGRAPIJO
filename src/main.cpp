#include <Arduino.h>
#include <avr/io.h>
#include <avr/interrupt.h>
#include <LCD.h>
#include <pertica.h>

#define BOT1 2 // pines de los pulsadores
#define BOT2 3
#define BOT3 4
#define BOT4 5

/*
comandos para configurar git:

git config --global user.name bignose
git config --global user.email perticasantiago@gmail.com

*/

#define TIEMPO_MUX_DISP 2
volatile uint16_t valorAdc;
volatile uint8_t bandera_nuevo_adc_val;
volatile uint32_t cnt_time = 0;
volatile uint16_t cnt_display = 0;
volatile uint16_t Valor_max_display = 1200;
volatile uint8_t bot_tout = 0;
uint8_t memo_cnt = 0;
uint16_t tension = 0;
// static uint32_t timestamp = 0;
// static uint32_t timestamp_est = 0;
uint16_t registro_botton = 0b1111111111111111;
uint8_t subiendo = 0;
uint8_t flanco = 0;

int main()
{
	config_IO();
	config_TIMER0();
	initADC0();
	sei();
	ADCSRA |= (1 << ADSC);

	pinMode(BOT1, INPUT_PULLUP);
	pinMode(BOT2, INPUT_PULLUP);
	pinMode(BOT3, INPUT_PULLUP);
	pinMode(BOT4, INPUT_PULLUP);

	_delay_ms(1000);
	LCD_Init(LCD_2LINE, LCD_CURSOROFF, LCD_5x8DOTS); // 2 filas, sin cursor, caracteres de 5x8
	LCD_InitCGRAM();								 // inicializa la memoria de caracteres definidos por el usuario (CGRAM)

	LCD_Clear();

	/*char reg_one[16];
	snprintf(reg_one, sizeof(reg_one), "valor %d", valorAdc);
	LCD_SetCursor(1, 1);  // fila 2, posición 0
	LCD_Msg2LCD(reg_one); // fila 1 (después de LCD_Init el cursor está ahí)

	*/
	while (1)
	{
		if (bandera_nuevo_adc_val != 0)
		{
			bandera_nuevo_adc_val = 0;
			tension = (uint32_t)valorAdc * 5000 / 1023; // casteamos adc en 32 bits
			char texto[17];
			memset(texto, ' ', 17);
			snprintf(texto, 17, "tension %d mV", tension);
			LCD_SetCursor(1, 0);
			LCD_Msg2LCD(texto);
			
			char texto2[17];
			LCD_SetCursor(2, 0);
			memset(texto2, ' ', 17);

			uint16_t Calculo = 0;
			uint16_t Enteros = 0;
			uint16_t No_enteros = 0;
			uint8_t i;

			Calculo = (uint32_t)valorAdc * 70 / 1023; // casteamos adc en 32 bits
			Enteros = Calculo / 5;
			No_enteros = Calculo % 5;
			for (i = 0; i < Enteros; i++)
			{
				texto2[i + 1] = 4;
			}
			if (No_enteros!=0)
			{
				texto2[i + 1] = No_enteros-1;
			}
			
			texto2[0]=5;
			LCD_SetCursor(2, 0);
			LCD_Msg2LCD(texto2);

			texto2[0]=6;
			LCD_SetCursor(2, 15);
			LCD_Msg2LCD(texto2);
						
		}
	}
}

/* La funcion bargraph debe recibir un entero con el numero de barras
 * a dibujar. Se calcula con el valor del AD (entre 0 y 1023) dividido por 3
 */

/*void bargraph(unsigned int percent) {
	//' ** Declaro Variables **
	int Bars; // Number of full ||| bars to draw.
	int Balance; //   Balance left after all |||s are drawn.
	int i; // counting variable

	Bars = percent / 3;    // cuantas barras completas (de |||) escribo?)
	Balance = percent % 3; // se necesitan barras parciales?
	set_CURSOR(0x40);      //   me ubico en la 2da linea primera posicion

	for (i = 0; i < Bars; i++)
		 char2LCD(0x02);
	switch (Balance) {
		case 0: char2LCD(0x20); // caso 0: manda un espacio para borrar el arrastre
			break;
		case 1: char2LCD(0x00); // caso 1: escribe el caracter de una barra
			break;
		case 2: char2LCD(0x01); // caso 2: escribe el caracter de 2 barras
			break;
	}

} // cierre de la funcion bargraph (faltaba en el original)
*/

ISR(TIMER0_COMPA_vect)
{
	cnt_time++;
	// if (cnt_time >= 10)
	// {
	//     registro_botton <<= 1;
	//     if (PINC & (1 << PC5))
	//     {
	//         registro_botton |= 0b0000000000000001;
	//     }
	//     else
	//     {
	//         registro_botton &= 0b1111111111111110;
	//     }
	//     cnt_time = 0;
	// }
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
//--------------------------------------------------------------------------------------------------------------------------------------------------
ISR(ADC_vect)
{
	static uint8_t cnt = 0;
	static uint32_t acumulador = 0;

	cnt++;
	acumulador += ADC;
	if ((cnt >= 10))
	{
		valorAdc = acumulador / 10;
		acumulador = 0;
		cnt = 0;
		bandera_nuevo_adc_val = 1;
	}

	// aca levanto flag indicando que hay una nueva medicion del adc.
	// bandera_nuevo_adc_val = 1;

	// valorAdc = ADC;
}
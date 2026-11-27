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
static uint32_t timestamp = 0;
static uint32_t timestamp_est = 0;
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

	while (1)
	{

		// LCD_Msg2LCD(" off off off off");
		
		char reg_one[16];
		snprintf(reg_one, sizeof(reg_one), "valor %d", valorAdc);
		LCD_SetCursor(1, 1);  // fila 2, posición 0
		LCD_Msg2LCD(reg_one); // fila 1 (después de LCD_Init el cursor está ahí)
	}

	/*
	while (1)
	{

		uint16_t bot_temp;
		bot_temp = Adc_botones(valorAdc);

		if (bot_temp == 0001)
		{
			LCD_SetCursor(2, 1);
			LCD_Msg2LCD("on ");
		}

		else
		{
			LCD_SetCursor(2, 1);
			LCD_Msg2LCD("off ");
		}

		if (bot_temp == 0010)
		{
			LCD_SetCursor(2, 5);
			LCD_Msg2LCD("on ");
		}

		else
		{
			LCD_SetCursor(2, 5);
			LCD_Msg2LCD("off ");
		}

		if (bot_temp == 0100)
		{
			LCD_SetCursor(2, 9);
			LCD_Msg2LCD("on ");
		}

		else
		{
			LCD_SetCursor(2, 9);
			LCD_Msg2LCD("off ");
		}

		if (bot_temp == 1000)
		{
			LCD_SetCursor(2, 13);
			LCD_Msg2LCD("on ");
		}

		else
		{
			LCD_SetCursor(2, 13);
			LCD_Msg2LCD("off ");
		}
	}*/
}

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
	if ((cnt >= 200))
	{
		valorAdc = acumulador / 200;
		acumulador = 0;
		cnt = 0;
		bandera_nuevo_adc_val = 1;
	}

	if (bot_tout)
		bot_tout--;

	// aca levanto flag indicando que hay una nueva medicion del adc.
	// bandera_nuevo_adc_val = 1;

	// valorAdc = ADC;
}
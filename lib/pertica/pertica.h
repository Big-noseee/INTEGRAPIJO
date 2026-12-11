#include <arduino.h>

#ifndef Pertica_H
#define Pertica_H

#define bit_1(SFR, BIT) SFR |= (1 << BIT)
#define bit_0(SFR, BIT) SFR &= ~(1 << BIT)
//=========================================================================================
#define TIME_DELAY 500
//=========================================================================================
#define boton (registro_botton & 0b1111100000011111)
#define boton_presionado 0b1111100000000000
//=========================================================================================
#define bot1 ((PINC >> PC5) & 0b00000001)
#define apretado 0
/*=================================================================================================*/
#define ADC_RANGE  10
#define BOT_IDLE 0
#define BOT_4 187
#define BOT_3 319
#define BOT_3_4 410
#define BOT_2 514
#define BOT_2_4 563
#define BOT_2_3 608
#define BOT_2_3_4 641
#define BOT_1 236
#define BOT_1_4 348
#define BOT_1_3 440
#define BOT_1_3_4 504
#define BOT_1_2 581
#define BOT_1_2_4 618
#define BOT_1_2_3 653
#define BOT_1_2_3_4 680
/*=================================================================================================*/
uint8_t Adc_botones(uint16_t valeu);
void config_IO(void);
void config_TIMER0(void);
void mostrar_display(uint8_t valor);
void mux(uint16_t entrada);
void fin(void);
int16_t encoder(int16_t Valor_tiempo_encoder);
// void actualiza_historia_boton( uint16_t* historia, uint16_t val_adc );
//===================================================================================================
static inline void initADC0(void)
{
  /* usamos como referencia el valor de AVCC */
  ADMUX |= (1 << REFS0) | (1 << MUX0);
  /* ADC clock prescaler 16MHz/128 = 125KHz */
  ADCSRA |= (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);
  /* Habilito las interrupciones del conversor AD con ADIE y fijo el modo freerunning con ADATE*/
  ADCSRA |= (1 << ADIE) | (1 << ADATE);
  /* Habillitamos el ADC */
  ADCSRA |= (1 << ADEN);
}

  #endif //Pertica_H
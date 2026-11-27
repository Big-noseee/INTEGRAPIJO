#include <pertica.h>

typedef enum
{
    ST_DISPLAY_UNI,
    ST_DISPLAY_DEC,
    ST_DISPLAY_CEN,
    ST_DISPLAY_MIL
} estado_mux_t;
/*==================================================================================================*/

const uint8_t tabla_conversion[] = {
    // dcba gfe
    0b11110011, // 0
    0b01100000, // 1
    0b10110101, // 2
    0b11110100, // 3
    0b01100110, // 4
    0b11010110, // 5
    0b11010111, // 6
    0b01110000, // 7
    0b11110111, // 8
    0b01110110  // 9
};
//--------------------------------------------------------------------------------------------------------------------------------------------------
//--------------------------------------------------------------------------------------------------------------------------------------------------
void config_IO()
{
    // CATODOS
    bit_1(DDRD, PD2); // MILES
    bit_1(DDRD, PD3); // CENTENAS
    bit_1(DDRB, PB4); // DECIMAS
    bit_1(DDRB, PB5); // UNIDADES
    //---------------------------
    bit_1(DDRB, PB0); // E
    bit_1(DDRB, PB1); // F
    bit_1(DDRB, PB2); // G

    bit_1(DDRD, PD4); // A
    bit_1(DDRD, PD5); // B
    bit_1(DDRD, PD6); // C
    bit_1(DDRD, PD7); // D

    
    bit_0(DDRC, PC2); // A logica
    bit_0(DDRC, PC3); // B logica
    bit_1(DDRC, PC4);
    bit_0(DDRC, PC5); // SW de encoder
}
//--------------------------------------------------------------------------------------------------------------------------------------------------
//--------------------------------------------------------------------------------------------------------------------------------------------------

void config_TIMER0(void)
{
    TCCR0A = (1 << WGM01);
    OCR0A = 62;
    TCCR0B = (1 << CS02);
    TIMSK0 = (1 << OCIE0A);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------

void mostrar_display(uint8_t valor)
{

    PORTD = (PORTD & 0b00001111) | (~tabla_conversion[valor % 10] & 0b11110000);
    PORTB = (PORTB & 0b11110000) | (~tabla_conversion[valor % 10] & 0b00000111);
}

void mux(uint16_t entrada)
{
    /*
    CAT_MIL = PD1
    CAT_CEN = PD2
    CAT_DEC = PB4
    CAT_UNI = PB3
    */

    static estado_mux_t muxvar = ST_DISPLAY_UNI;

    // apago todos los digitos

    switch (muxvar)
    {
    case ST_DISPLAY_UNI:
        bit_0(PORTB, PB4);
        bit_0(PORTD, PD3);
        bit_0(PORTD, PD2);
        mostrar_display((entrada % 60) % 10);
        bit_1(PORTB, PB5);
        // prendo unidades
        muxvar = ST_DISPLAY_DEC;

        break;

    case ST_DISPLAY_DEC:
        bit_0(PORTB, PB5);
        bit_0(PORTD, PD3);
        bit_0(PORTD, PD2);
        mostrar_display((entrada % 60) / 10);
        bit_1(PORTB, PB4);
        muxvar = ST_DISPLAY_CEN;

        break;

    case ST_DISPLAY_CEN:
        bit_0(PORTB, PB5);
        bit_0(PORTB, PB4);
        bit_0(PORTD, PD2);
        mostrar_display((entrada / 60) % 10);
        bit_1(PORTD, PD3);
        muxvar = ST_DISPLAY_MIL;

        break;

    case ST_DISPLAY_MIL:
        bit_0(PORTB, PB5);
        bit_0(PORTB, PB4);
        bit_0(PORTD, PD3);
        mostrar_display((entrada / 60) / 10);
        bit_1(PORTD, PD2);
        muxvar = ST_DISPLAY_UNI;

    default:
        break;
    }
}

void fin(void)
{
    static uint8_t i = 0;

    if (i)
    {
        i=0;
        mostrar_display(8);
        bit_1(PORTB, PB5);
        bit_1(PORTB, PB4);
        bit_1(PORTD, PD3);
        bit_1(PORTD, PD2);
    }
    else
    {
        i=1;
        bit_0(PORTB, PB5);
        bit_0(PORTB, PB4);
        bit_0(PORTD, PD3);
        bit_0(PORTD, PD2);
    }
}

//==================================================================================================================================================

uint8_t Adc_botones(uint16_t valeu)
{

    if ((valeu >= BOT_4 - ADC_RANGE) && (valeu <= BOT_4 + ADC_RANGE))
    {
        // se apreto solo el boton 4
        return 0b0001;
    }
    if ((valeu >= BOT_3 - ADC_RANGE) && (valeu <= BOT_3 + ADC_RANGE))
    {
        // se apreto solo el boton 4
        return 0b0010;
    }
    if ((valeu >= BOT_3_4 - ADC_RANGE) && (valeu <= BOT_3_4 + ADC_RANGE))
    {
        // se apreto solo el boton 4
        return 0b0011;
    }
    if ((valeu >= BOT_2 - ADC_RANGE) && (valeu <= BOT_2 + ADC_RANGE))
    {
        // se apreto solo el boton 4
        return 0b0100;
    }
    if ((valeu >= BOT_2_4 - ADC_RANGE) && (valeu <= BOT_2_4 + ADC_RANGE))
    {
        // se apreto solo el boton 4
        return 0b0101;
    }
    if ((valeu >= BOT_2_3 - ADC_RANGE) && (valeu <= BOT_2_3 + ADC_RANGE))
    {
        // se apreto solo el boton 4
        return 0b0110;
    }
    if ((valeu >= BOT_2_3_4 - ADC_RANGE) && (valeu <= BOT_2_3_4 + ADC_RANGE))
    {
        // se apreto solo el boton 4
        return 0b0111;
    }
    if ((valeu >= BOT_1 - ADC_RANGE) && (valeu <= BOT_1 + ADC_RANGE))
    {
        // se apreto solo el boton 4
        return 0b1000;
    }
    if ((valeu >= BOT_1_4 - ADC_RANGE) && (valeu <= BOT_1_4 + ADC_RANGE))
    {
        // se apreto solo el boton 4
        return 0b1001;
    }
    if ((valeu >= BOT_1_3 - ADC_RANGE) && (valeu <= BOT_1_3 + ADC_RANGE))
    {
        // se apreto solo el boton 4
        return 0b1010;
    }
    if ((valeu >= BOT_1_3_4 - ADC_RANGE) && (valeu <= BOT_1_3_4 + ADC_RANGE))
    {
        // se apreto solo el boton 4
        return 0b1011;
    }
    if ((valeu >= BOT_1_2 - ADC_RANGE) && (valeu <= BOT_1_2 + ADC_RANGE))
    {
        // se apreto solo el boton 4
        return 0b1100;
    }
    if ((valeu >= BOT_1_2_4 - ADC_RANGE) && (valeu <= BOT_1_2_4 + ADC_RANGE))
    {
        // se apreto solo el boton 4
        return 0b1101;
    }
    if ((valeu >= BOT_1_2_3 - ADC_RANGE) && (valeu <= BOT_1_2_3 + ADC_RANGE))
    {
        // se apreto solo el boton 4
        return 0b1110;
    }
    if ((valeu >= BOT_1_2_3_4 - ADC_RANGE) && (valeu <= BOT_1_2_3_4 + ADC_RANGE))
    {
        // se apreto solo el boton 4
        return 0b1111;
    }
    return 0b0000;
}

//==================================================================================================================================================

// void encoder(){
   
//     NewEnc = ((PINC & 0x0c)>>2);
//     if (NewEnc ^ OldEnc) { // Encoder value changed???
//         switch(NewEnc) {
//           case ENCODER_POS1 : // 01
//             if (OldEnc == ENCODER_POS0) // 00
//                 angle--;
//             else 
//                 angle++;
//           break;
//           case ENCODER_POS3 : // 11
//             if (OldEnc == ENCODER_POS1) // 01
//                 angle--;
//             else
//                 angle++;
//           break;
//           case ENCODER_POS2 : // 10
//             if (OldEnc == ENCODER_POS3) // 11
//                 angle--;
//             else 
//                 angle++;
//           break; // 00
//           case ENCODER_POS0 : // 00
//             if (OldEnc == ENCODER_POS2)
//                 angle--;
//             else
//                 angle++;
//           break;
//         };
//         OldEnc = NewEnc;
//     }
// }
/*
Iago Lucini da Silva     281244
Maria Clara Martinez    281315
*/

#include "pwm.h"
#include <avr/io.h>
#include <avr/interrupt.h>

// Ponteiros de registradores: timer0
// timer0 (8 bits)
volatile unsigned char *p_DDRB   = (unsigned char *) 0x24; // Pino 11 = PB3
volatile unsigned char *p_DDRD   = (unsigned char *) 0x2A; // Pino 3  = PD3
volatile unsigned char *p_TCCR2A = (unsigned char *) 0xB0;
volatile unsigned char *p_TCCR2B = (unsigned char *) 0xB1;
volatile unsigned char *p_OCR2A  = (unsigned char *) 0xB3; // Duty Cycle Pino 11
volatile unsigned char *p_OCR2B  = (unsigned char *) 0xB4; // Duty Cycle Pino 3

// 
void inicializar_pwm(void)
{
      
}

// Defini o pwm em X% (X = porcentagem)
void set_DutyCycle(int porcentagem) 
{

}
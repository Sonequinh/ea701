/*
Iago Lucini da Silva    281244
Maria Clara Martinez    281315
*/

#include "pwm.h"
#include <avr/io.h>
#include <avr/interrupt.h>

// Ponteiros de registradores: timer2
// timer2 (8 bits)
static volatile unsigned char *p_DDRB   = (unsigned char *) 0x24; // Pino 11 = PB3
static volatile unsigned char *p_DDRD   = (unsigned char *) 0x2A; // Pino 3  = PD3
static volatile unsigned char *p_TCCR2A = (unsigned char *) 0xB0;
static volatile unsigned char *p_TCCR2B = (unsigned char *) 0xB1;
static volatile unsigned char *p_OCR2A  = (unsigned char *) 0xB3; // Duty Cycle Pino 11
static volatile unsigned char *p_OCR2B  = (unsigned char *) 0xB4; // Duty Cycle Pino 3

// 
void inicializar_pwm(void)
{
      // Definindo como saída os terminais 11 e 3
      *p_DDRB |= (1 << 3);
      *p_DDRD |= (1 << 3);

      // Fast-PWM, presacler = 8 (f_pwm = ~7,8 kHz)
      *p_TCCR2A = (1 << 7) | (1 << 5) | (1 << 1) | (1 << 0); // 0b10100011
      *p_TCCR2B = (1 << 1);   // 0b00000010

      // Motores iniciam parados
      *p_OCR2A = 0;
      *p_OCR2B = 0;
}

// Defini o pwm em X% (X = porcentagem)
void pwm_SetDutyCycle(uint8_t porcentagem) 
{
      // Verificação se é um valor positivo e menor que 100% do duty cycle
      if (porcentagem <= 100) 
      {
            uint8_t temp = (uint8_t)((porcentagem * 255) / 100);
            // Motor direito (teorico)
            *p_OCR2A = temp;
            // Motor esquerdo (teorico)
            *p_OCR2B = temp;
      }
}
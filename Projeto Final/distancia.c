/*
Iago Lucini da Silva     281244
Maria Clara Martinez    281315
*/

#include "distancia.h"
#include <avr/io.h>
#include <avr/interrupt.h>

// TRIG = Terminal 9 (PB1) -> Saída
// ECHO = Terminal 8 (PB0 / ICP1) -> Entrada (Input Capture do Timer1)
static volatile unsigned char  *p_DDRB   = (unsigned char *)  0x24;
static volatile unsigned char  *p_PORTB  = (unsigned char *)  0x25;

// Ponteiros de registradores: Timer1 (16 bits)
static volatile unsigned char  *p_TCCR1A = (unsigned char *)  0x80;
static volatile unsigned char  *p_TCCR1B = (unsigned char *)  0x81;
static volatile unsigned short *p_TCNT1  = (unsigned short *) 0x84;     // 2 bytes
static volatile unsigned short *p_ICR1   = (unsigned short *) 0x86;     // 2 bytes
static volatile unsigned short *p_OCR1A  = (unsigned short *) 0x88;     // 2 bytes
static volatile unsigned char  *p_TIMSK1 = (unsigned char *)  0x6F;
static volatile unsigned char  *p_TIFR1  = (unsigned char *)  0x36;

// Variáveis Globais
static volatile uint16_t pulso_inicio= 0;
static volatile uint16_t distancia = 0;
static volatile uint8_t medindo = 0;
static volatile uint8_t  contador = 0;

// timer 1

void inicializar_distancia(void)
{
      // PB1: saída; PB0:entrada
      *p_DDRB |=  (1 << 1);
      *p_DDRB &= ~(1 << 0);
      *p_PORTB &= ~(1 << 1); // TRIG em nivel baixo

      // Timer1: Modo normal, prescaler = 8 (0,5us / tick)
      *p_TCCR1A = 0x00;
      *p_TCCR1B = (1 << 1);

      // Estabelece uma base de 25ms 
      *p_OCR1A = *p_TCNT1 + 50000;

      // Habilita interrupções: Input Capture (ICIE1: bit 5) e Compare A Match (OCIE1A: bit 1)
      *p_TIMSK1 = (1 << 1);

}

// Devolve a distancia até o obstaculo
uint16_t distancia_DistaciaObstaculo(void)
{
      return distancia;
}

// Interrupcao externa: detecta borda de descida e subida
ISR (INT0_vect)
{
      if (*p_PIND & (1 << 2))
      {
            // Borda de subida e salva o inicio do pulso
            pulso_inicio = *p_TCNT1;
            medindo = 1;
      }
      else if (medindo)
      {
            // Borda de descida: calcula a duração do pulso
      }
}

// Comparacao de tempo
ISR (TIMER1_COMPA_vect)
{
      if (*p_PORTB & (1 << 1))
      {
            *p_PORTB &= ~(1 << 1);

            *p_OCR1A = *p_TCNT1 + 50000;
            return;
      }

      // 1 tick = 25 ms
      contador++;
      if (contador > 8) // 8 * 25 = 200 ms
      {
            contador = 0;
            *p_TCCR1B |= (1 << 6); // Borda de subida
            *p_TIFR1  |= (1 << 5):  // Limpa a flag

            *p_PORTB |= (1 << 1);
            *p_OCR1A = *p_TCNT1 + 20;
      }
}

/*
Iago Lucini da Silva     281244
Maria Clara Martinez    281315
*/

#include "distancia.h"
#include <avr/io.h>
#include <avr/interrupt.h>

// Ponteiros de registradores: portas C, D e Interrupcao externa
// TRIG = A0 (PC0) -> Porta C
static volatile unsigned char  *p_DDRC   = (unsigned char *)  0x27;
static volatile unsigned char  *p_PORTC  = (unsigned char *)  0x28;
// ECHO = Pino 2 (PD2 / INT0) -> Porta D e Interrupção Externa INT0
static volatile unsigned char  *p_PIND   = (unsigned char *)  0x29;
static volatile unsigned char  *p_DDRD   = (unsigned char *)  0x2A;
static volatile unsigned char  *p_EICRA  = (unsigned char *)  0x69;
static volatile unsigned char  *p_EIMSK  = (unsigned char *)  0x3D;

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
      // TRIG (PC0/A0) como saída em nível baixo
      *p_DDRC  |=  (1 << 0);
      *p_PORTC &= ~(1 << 0);

      // ECHO (PD2/Terminal 2) como entrada
      *p_DDRD &= ~(1 << 2);

      // Configura INT0 para disparar em QUALQUER mudança lógica (ISC01 = 0, ISC00 = 1)
      *p_EICRA &= ~(1 << 1);
      *p_EICRA |=  (1 << 0);
      *p_EIMSK |=  (1 << 0); // Habilita interrupção externa INT0

      // Timer1: Modo normal, prescaler = 8 (0,5us / tick)
      *p_TCCR1A = 0x00;
      *p_TCCR1B = (1 << 1); 

      // Estabelece uma base inicial de 25ms 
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
            // Borda de descida: calcula a duração do pulso em um tick de 0,5us
            uint16_t duracao_ticks = *p_TCNT1 - pulso_inicio;
            /*
            distancia = (v_som * T) / 2
            v_som = 343 m/s -> v_som = 0,0343 cm/us
            distancia =(v_som / 2) * T(us) = 0,01715 * T(us)
            T(us) = 1cm (= distacia) /  0,1715 = 58,31 us/cm
            Então a distancia por duracao de tick é:

            */
            distancia = duracao_ticks / 117;
            medindo = 0;
      }
}

// Comparacao de tempo
ISR (TIMER1_COMPA_vect)
{
      //
      if (*p_PORTC & (1 << 1))
      {
            *p_PORTC &= ~(1 << 1);

            *p_OCR1A = *p_TCNT1 + 50000;
            return;
      }

      // 1 tick = 25 ms
      contador++;
      if (contador > 8) // 8 * 25 = 200 ms
      {
            contador = 0;
            // Caso do obstaculo fora do alcance
            if(medindo) 
            {
                  medindo = 0;
                  distancia = 400;
            }

            // Dispara o TRIG em A0 por  12us
            // Recomendado min de 10us por segurança mais 2us
            *p_PORTC |= (1 << 0);
            *p_OCR1A = *p_TCNT1 + 24;
      } 
      else 
      {
            *p_OCR1A += 50000;
      }
}

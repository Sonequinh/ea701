/*
Iago Lucini da Silva     281244
Maria Clara Martinez    281315
*/

#include "motores.h"
#include <avr/io.h>
#include <avr/interrupt.h>

// Ponteiros de registradores: porta C
static volatile unsigned char *p_DDRC = (unsigned char *) 0x27;
static volatile unsigned char *p_PORTC = (unsigned char *) 0x28;

// Ponteiros de registradores: Timer0 (8 bits - Base de tempo 1 ms)
static volatile unsigned char *p_TCCR0A = (unsigned char *) 0x44;
static volatile unsigned char *p_TCCR0B = (unsigned char *) 0x45;
static volatile unsigned char *p_TCNT0  = (unsigned char *) 0x46;
static volatile unsigned char *p_OCR0A  = (unsigned char *) 0x47;
static volatile unsigned char *p_TIMSK0 = (unsigned char *) 0x6E;

// Variaveis globais
static volatile uint8_t  contador_giro = 0;
static volatile uint16_t contador_1s = 0;
static volatile uint8_t  flag_1s = 0;
static volatile uint8_t flag_1ms = 0;

void inicializar_motores(void)
{
      // Definindo os bits de 1 a 4 como saída
      *p_DDRC |= (1 << 1) | (1 << 2) | (1 << 3) | (1 << 4);

      // Configuracao do timer0: Modo CTC
      *p_TCCR0A = (1 << 1);

      // Defini o prescaler = 64
      *p_TCCR0B = (1 << 1) | (1 << 0);

      // 1ms para prescaler = 64
      // OCRnA = ((f_cpu *  T_desejado) / prescaler) - 1
      *p_OCR0A = 249;   

      // Ativa a interrupação com Compare Match A
      *p_TIMSK0 = (1 << 1);
}

// A1 = PC1, A2 = PC2,A3 = PC3, A4 = PC4
void motores_Comando (uint8_t a1, uint8_t a2, uint8_t a3, uint8_t a4) 
{
      // Garante que são 0 ou 1
      a1 = (a1 != 0);
      a2 = (a2 != 0);
      a3 = (a3 != 0);
      a4 = (a4 != 0);

      // Aplica a mascara 0b00011110 para limpar os bits 1, 2, 3, 4
      *p_PORTC &= ~((1 << 1) | (1 << 2) | (1 << 3) | (1 << 4));

      // Aplica a mascara para o novo comando
      *p_PORTC |= (a1 << 1) | (a2 << 2) | (a3 << 3) | (a4 << 4);
}

void motores_Girar(uint8_t a1, uint8_t a2, uint8_t a3, uint8_t a4)
{
      // Chama motores_Comando para ativar os terminais
      motores_Comando(a1, a2, a3, a4);
      contador_giro = 50;  // Inicia a contagem de 50ms
}


uint8_t motores_Tick1ms(void)
{
      if (flag_1ms)
      {
            flag_1ms = 0;
            return 1;
      }
      return 0;
}

uint8_t motores_TimerFLag (void)
{
      return flag_1s;
}

void motores_TimerReset(void)
{
      contador_1s = 0;
      flag_1s = 0;
}

ISR(TIMER0_COMPA_vect)
{
      // A cada tick/chamada a flag é marcada
      flag_1ms = 1;

      // Controle do giro de 1ms
      if (contador_giro > 0)
      {
            contador_giro--;
            if (contador_giro == 0) 
            {
                  *p_TCCR0B = 0x00; // Para o timer0
                  motores_Comando(0, 0, 0, 0);   // Para o motor
            }
      }

      // Controle do envio de mensagem a cada 1s
      contador_1s++;
      if (contador_1s >= 100)
      {
            contador_1s = 0;  // Zera o contador
            flag_1s = 1;      // Flag avisando que passou de 1s
      }


}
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

void inicializar_motores(void)
{
      // Definindo os bits de 1 a 4 como saída
      *p_DDRC |= (1 << 1) | (1 << 2) | (1 << 3) | (1 << 4);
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


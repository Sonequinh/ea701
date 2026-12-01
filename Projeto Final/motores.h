/*
Iago Lucini da Silva     281244
Maria Clara Martinez    281315
*/

#ifndef MOTORES_H
#define MOTORES_H

#include <stdint.h>

// Inicializa os terminais A1..A4 (PC1..PC4) e o Timer0 (base de tempo de 1 ms em modo CTC)
void inicializar_motores(void);

// Define o estado lógico dos terminais de direção A1, A2, A3 e A4 (0 ou 1)
void motores_Comando(uint8_t a1, uint8_t a2, uint8_t a3, uint8_t a4);

// Aciona o giro por 50 ms e para automaticamente
void motores_Girar(uint8_t a1, uint8_t a2, uint8_t a3, uint8_t a4);

// Controle de chamadas a cada 1ms
uint8_t motores_Tick1ms(void);

// Retorna 1 se o período de 1 segundo foi atingido, 0 caso contrário
uint8_t motores_TimerFLag(void);

// Zera o contador e a flag de 1 segundo
void motores_TimerReset(void);

#endif // MOTORES_H
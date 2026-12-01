#ifndef MOTORES_H
#define MOTORES_H

#include <stdint.h>

// Inicializa os terminais A1..A4 (PC1..PC4) como saída
void inicializar_motores(void);

// Define o estado lógico dos terminais de direção A1, A2, A3 e A4 (0 ou 1)
void motores_Comando(uint8_t a1, uint8_t a2, uint8_t a3, uint8_t a4);

#endif // MOTORES_H
/*
Iago Lucini da Silva     281244
Maria Clara Martinez    281315
*/

#ifndef DISTANCIA_H
#define DISTANCIA_H

#include <stdint.h>

// Inicializa o sensor ultrassônico HC-SR04 e o Timer1 (medições automáticas a cada 200 ms)
void inicializar_distancia(void);

// Retorna a última distância medida até o obstáculo em centímetros
uint16_t distancia_DistaciaObstaculo(void);

#endif // DISTANCIA_H
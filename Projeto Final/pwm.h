/*
Iago Lucini da Silva    281244
Maria Clara Martinez    281315
*/

#ifndef PWM_H
#define PWM_H

#include <stdint.h>

// Inicializa o Timer2 no modo Fast PWM (Modo 3), prescaler 8 (~7,81 kHz),
// configurando os pinos 11 (OC2A) e 3 (OC2B) como saída com duty cycle 0%
void inicializar_pwm(void);

// Define o duty cycle (0 a 100%) simultaneamente para os dois motores
void pwm_SetDutyCycle(uint8_t porcentagem);

#endif // PWM_H
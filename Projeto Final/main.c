/*
Iago Lucini da Silva     281244
Maria Clara Martinez    281315
*/

#define F_CPU 16000000UL

#include <avr/io.h>
#include <avr/interrupt.h>
#include "uart.h"
#include "motores.h"
#include "pwm.h"
#include "distancia.h"

// Ponteiros de registradores: LED
// motores.c usa a porta c tambem 
static volatile unsigned char *p_DDRC_led  = (unsigned char *) 0x27;
static volatile unsigned char *p_PORTC_led = (unsigned char *) 0x28;

// Variaveis globais
uint16_t contador_led = 0;
char comando_atual = 'q';
const char *mensagem_atual = "PARADO\n"; // Começa parado
char digitos[4];

void inicializar_led(void)
{
      *p_DDRC_led  |=  (1 << 5); // A5 (PC5): saída
      *p_PORTC_led &= ~(1 << 5); // Começa apagado
}

void inicializar(void)
{
      cli();
      inicializar_uart();
      inicializar_led();
      inicializar_pwm();
      inicializar_motores();
      sei();
}

void num2ascii(unsigned int valor) 
{
      if (valor > 999) 
      {
            valor = 999; // Limita a 3 dígitos
      }

	unsigned char unidade;
	unsigned char dezena;
	unsigned char centena;
	unidade = (valor % 10) + 48;
	dezena = ((valor / 10) % 10) + 48;
	centena = ((valor / 100) % 10) + 48;
	digitos[0] = centena;
	digitos[1] = dezena;
	digitos[2] = unidade;
      digitos[3] = '\0'; // termina a string
}

void atualizar_led(uint16_t distancia)
{
      /*
      f(Hz) = 125 / d
      */
      // Para visualização foi definido o piso de 10cm e o teto 250cm de distancia
      if (distancia < 10) 
      {
            distancia = 10;
      }
      if (distancia > 250)
      {
            distancia = 250;
      }

      uint16_t intervalo_ms = distancia * 4;

      contador_led++;
      if (contador_led >=  intervalo_ms)
      {
            contador_led = 0;
            *p_PORTC_led ^= (1 << 5); // XOR: Inverte o estado do LED
      }
      
}

void comandos(void)
{
      char comando = uart_LerPrimeiroChar();

      switch (comando)
      {

            case 'w':   // (A1, A2, A3, A4) = (0, 0, 1, 1)
                  
                  if (distancia_DistaciaObstaculo() <= 25) 
                  {
                        motores_Comando(0, 0, 0, 0);
                        comando_atual = 'q';
                        mensagem_atual = "OBSTACULO!\n";
                        uart_EnviarMensagem("OBSTACULO!\n");
                  } else
                  {
                        motores_Comando(0, 0, 1, 1);
                        comando_atual = 'w';
                        mensagem_atual = "FRENTE\n"
                        uart_EnviarMensagem("FRENTE\n");
                  }
                  motores_TimerReset();
                  break;

            case 's':   // (A1, A2, A3, A4) = (1, 1, 0, 0)
                  
                  motores_Comando(1, 1, 0 , 0);
                  comando_atual = 's';
                  mensagem_atual = "TRAS\n";
                  uart_EnviarMensagem("TRAS\n");
                  motores_TimerReset();
                  break;

            case 'a':   // (A1, A2, A3, A4) = (0, 1, 0, 1)
                  
                  motores_Girar(0, 1, 0, 1);
                  comando_atual = 'a';
                  mensagem_atual = "ANTI-HORARIO\n";
                  uart_EnviarMensagem("ANTI-HORARIO\n");    // Esquerda
                  motores_TimerReset();
                  break;

            case 'd':   // (A1, A2, A3, A4) = (1, 0, 1, 0)
                  
                  motores_Girar(1, 0, 1, 0);
                  comando_atual = 'd';
                  mensagem_atual = "HORARIO\n";
                  uart_EnviarMensagem("HORARIO\n");   // Direita
                  motores_TimerReset();
                  break;

            case 'q':   // (A1, A2, A3, A4) = (0, 0, 0, 0)
                  
                  motores_Comando(0, 0, 0, 0);
                  comando_atual = 'q';
                  mensagem_atual = "PARADO\n";
                  uart_EnviarMensagem("PARADO\n");
                  motores_TimerReset();
                  break;

            case 'e':   // Retorna a distancia até a parede em cm 
                  
                  num2ascii(distancia_DistaciaObstaculo());
                  uart_EnviarMensagem(digitos);
                  uart_EnviarMensagem("cm\n");     
                  break;

            case '7':   // Duty Cycle de 70%
                  
                  pwm_SetDutyCycle(70);
                  uart_EnviarMensagem("Velocidade 70%\n");
                  break;

            case '8': // Duty Cycle de 80%
                  
                  pwm_SetDutyCycle(80);
                  uart_EnviarMensagem("Velocidade 80%\n");
                  break;

            case '0': // Duty Cycle de 100%
                  
                  pwm_SetDutyCycle(100);
                  uart_EnviarMensagem("Velocidade 100%\n");
                  break;
            
            default:

                  uart_EnviarMensagem("Comando invalido\n");
                  break;
      }
}

int main () 
{
      inicializar();

      while (1) 
      {
            uint16_t dist = distancia_DistaciaObstaculo();

            // 1. Protecao contra colisao: se estiver indo pra frende
            if (comando_atual == 'w' && dist <= 25)
            {
                  motores_Comando(0, 0, 0, 0);
                  comando_atual = 'q';
                  mensagem_atual = "OBSTACULO!\n";
                  uart_EnviarMensagem("OBSTACULO!\n");
                  motores_TimerReset();
            }

            // 2. Atualizando o led
            if (motores_Tick1ms())
            {
                  atualizar_led(dist);
            }

            // 3. Comandos para a UART
            if (uart_TemMensagemNova())
            {
                  comandos();
                  uart_LimparRecepcao();
            }

            // 4.Reenvio das mensagens a cada 1s
            if (motores_TimerFLag())
            {
                  motores_TimerReset();
                  uart_EnviarMensagem(mensagem_atual);
            }
      }
}
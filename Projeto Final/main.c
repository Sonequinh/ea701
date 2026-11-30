/*
Iago Lucini da Silva     281244
Maria Clara Martinez    281315
*/

#define F_CPU 16000000UL

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include "uart.h"
#include "motores.h"
#include "pwm.h"
#include "distancia.h"

// Variaveis globais
char digitos[4];

void inicializar_led(void)
{

}

void inicializar_canais

void inicializar(void)
{
      cli();
      inicializar_uart();
      inicializar_led();
      sei();
}

void num_to_ascii(unsigned int valor) 
{
	unsigned char unidade;
	unsigned char dezena;
	unsigned char centena;
	unsigned char milhar;
	unidade = (valor % 10) + 48;
	dezena = ((valor / 10) % 10) + 48;
	centena = ((valor / 100) % 10) + 48;
	digitos[1] = centena;
	digitos[2] = dezena;
	digitos[3] = unidade;
}

void comandos(void)
{
      char comando = uart_LerPrimeiroChar();

      switch (comando)
      {

            case 'w':   // (A1, A2, A3, A4) = (0, 0, 1, 1)
                  
                  uart_EnviarMensagem("FRENTE\n");
                  break;

            case 's':   // (A1, A2, A3, A4) = (1, 1, 0, 0)
                  
                  uart_EnviarMensagem("TRAS\n");
                  break;

            case 'a':   // (A1, A2, A3, A4) = (0, 1, 0, 1)
                  
                  uart_EnviarMensagem("ANTI-HORARIO\n");    // Esquerda
                  break;

            case 'd':   // (A1, A2, A3, A4) = (1, 0, 1, 0)
                  
                  uart_EnviarMensagem("HORARIO\n");   // Direita
                  break;

            case 'q':   // (A1, A2, A3, A4) = (0, 0, 0, 0)
                  
                  uart_EnviarMensagem("PARADO\n");
                  break;

            case 'e':   // E
                  
                  uart_EnviarMensagem("DDDcm\n");     // Retorna a distancia até a parede em cm
                  break;

            case '7':
                  
                  uart_EnviarMensagem("Velocidade 70%\n");
                  break;

            case '8':
                  
                  uart_EnviarMensagem("Velocidade 80%\n");
                  break;

            case '0':
                  
                  uart_EnviarMensagem("Velocidade 100%\n");
                  break;
            
            default:

                  break;
      }
}

int main () 
{
      inicializar();

      while (1) 
      {
            if (uart_TemMensagemNova())
            {
                  comandos();
            }
            uart_LimparRecepcao();
      }
}
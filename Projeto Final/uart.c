/*
Iago Lucini da Silva     281244
Maria Clara Martinez    281315
*/

#include "uart.h"
#include <avr/io.h>
#include <avr/interrupt.h>

// Ponteiros de registradores: USART
static volatile unsigned char *p_UDR0	= (unsigned char *) 0xC6;
static volatile unsigned char *p_UBRR0L = (unsigned char *) 0xC4;
static volatile unsigned char *p_UBRR0H = (unsigned char *) 0xC5;
static volatile unsigned char *p_UCSR0A = (unsigned char *) 0xC0;
static volatile unsigned char *p_UCSR0B = (unsigned char *) 0xC1;
static volatile unsigned char *p_UCSR0C = (unsigned char *) 0xC2;

// Variáveis globais do módulo UART
char char_recebido;
static volatile char tx_buffer[32];
static volatile uint8_t tx_posicao = 0;

static volatile char rx_buffer[32];
static volatile uint8_t rx_posicao = 0;
static volatile uint8_t interrompeu = 0;

/*

*/
void inicializar_uart(void)
{
      // Tabela dado o baud rate de 9600bps e modo double speed desativado
      *p_UBRR0H = 0;
      *p_UBRR0L = 103;

      *p_UCSR0A = (1 << 6);   // 0b01000000
      *p_UCSR0B = (1 << 7) | (1 << 6) | (1 << 4) | (1 << 3);      // 0b11011000
      *p_UCSR0C = (1 << 2) | (1 << 1);     // 0b00000110
}

// Envia
void uart_EnviarMensagem(const char* mensagem)
{    
      tx_buffer = mensagem;
      tx_posicao = 0;
      *p_UDR0 = tx_buffer[0];
}

// Verifica se tem uma nova mensagem para enviar
uint8_t uart_TemMensagemNova(void) 
{
      return interrompeu;
}

// Le o primeiro caracter do buffer
char uart_LerPrimeiroChar(void) 
{
      return rx_buffer[0];      
}

// Libera o canal para uma nova recepção
void uart_LimparRecepcao(void) 
{
      rx_posicao = 0;
      interrompeu = 0;
}

// 
ISR (USART_RX_vect)
{
      //guarda o valor recebido
      char_recebido= *p_UDR0;
      // Verifica se é final de linha
      if (char_recebido != '\r' && char_recebido != '\n')
      {   
            rx_buffer[rx_posicao] = char_recebido;   // Finaliza a string
            interrompeu = 1;                
      } 
}

// 
ISR (USART_TX_vect)
{
      tx_posicao++;                                                      // Avança para o próximo caracter

      // Verfica se não ao final da string
      if(tx_buffer[tx_posicao] != '\0')
      {
            *p_UDR0 = tx_buffer[tx_posicao];        // Escreve o caracter
      }
}
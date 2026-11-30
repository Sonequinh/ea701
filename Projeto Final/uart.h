#ifndef UART_H
#define UART_H

#include <stdint.h>

// Inicializa a interface USART (9600 bps, 8N1, interrupções RX e TX habilitadas)
void inicializar_uart(void);

// Inicia o envio assíncrono de uma string via interrupção TX
void uart_EnviarMensagem(const char* mensagem);

// Retorna 1 se há um novo comando recebido, 0 caso contrário
uint8_t uart_TemMensagemNova(void);

// Lê o primeiro caractere armazenado no buffer de recepção
char uart_LerPrimeiroChar(void);

// Reseta o índice e a flag para permitir uma nova recepção
void uart_LimparRecepcao(void);

#endif // UART_H
/*
Iago Lucini da Silva    281244
Maria Clara martinez    281315
*/

#define F_CPU 16000000UL
#include <util/delay.h>
#include <avr/interrupt.h>

// Configuração dos ponteiros para os registradores do Temporizador 2
unsigned char *p_tccr2a = (unsigned char *)0xB0;
unsigned char *p_tccr2b = (unsigned char *)0xB1;
unsigned char *p_timsk2 = (unsigned char *)0x70;

// Configuração dos ponteiros para os registradores da UART
unsigned char *p_ubrr0h = (unsigned char *)0xC5;
unsigned char *p_ubrr0l = (unsigned char *)0xC4;
unsigned char *p_ucsr0a = (unsigned char *)0xC0;
unsigned char *p_ucsr0b = (unsigned char *)0xC1;
unsigned char *p_ucsr0c = (unsigned char *)0xC2;
unsigned char *p_udr0   = (unsigned char *)0xC6;

unsigned char *p_PORTD = (unsigned char *)0x2B;
unsigned char *p_DDRD  = (unsigned char *)0x2A;
unsigned char *p_PIND  = (unsigned char *)0x29; 

// Variáveis relacionadas à temporização e comunicação serial
volatile unsigned int  base_de_tempo = 0;  
volatile unsigned int  contador = 0;       
volatile unsigned char uart_disponivel = 1;
volatile unsigned int  indice_msg = 0;

// MÁQUINA DE ESTADOS DO DHT11
volatile unsigned char etapa = 0;          // 0: Espera (Idle), 1: Start, 2: Response, 3: Data, 4: Stop
volatile unsigned char comecou = 0;
volatile unsigned char bits_enviados = 0;

unsigned char medicao[5];
int posicao = 0;
unsigned char umidade = 0;
unsigned char temperatura = 0;

char msg_medidas[] = "Umidade:   %\nTemperatura:   °C\n\n";
char digitos[2];

void armazenar(unsigned char bit) {
    if (posicao < 40) {
        unsigned char byte_idx = posicao / 8;
        unsigned char bit_offset = 7 - (posicao % 8);

        if (posicao % 8 == 0) {
            medicao[byte_idx] = 0;
        }

        if (bit) {
            medicao[byte_idx] |= (1 << bit_offset);
        }

        posicao++;
    }

    // Ao completar 40 bits reseta
    if (posicao >= 40) {
        posicao = 0; 

        // Validação de Checksum: soma dos 4 primeiros bytes == 5º byte
        unsigned char checksum = (unsigned char)(medicao[0] + medicao[1] + medicao[2] + medicao[3]);
        
        if (checksum == medicao[4]) {
            // Atualiza as variáveis globais que o main() usará
            umidade     = medicao[0]; // Parte inteira da Umidade
            temperatura = medicao[2]; // Parte inteira da Temperatura
        }
    }
}

void num_to_ascii(unsigned char valor) {
    unsigned char unidade;
    unsigned char dezena;
    unidade = (valor % 10) + 48;
    dezena = ((valor / 10) % 10) + 48;
    digitos[0] = dezena;
    digitos[1] = unidade;
}

void config_uart(void) {
    *p_ubrr0h = 0x00;
    *p_ubrr0l = 0x08;
    *p_ucsr0a = 0x00;
    *p_ucsr0b = 0x08; // Transmissor ativado
    *p_ucsr0c = 0x26; // 8 bits, Paridade Par, 1 stop bit
}

void config_timer2(void) {
    *p_timsk2 = 0x01; // TOIE2 habilitado
    *p_tccr2a = 0x00;
    *p_tccr2b = 0x07; // Prescaler 1024
}

ISR(TIMER2_OVF_vect){
    base_de_tempo++;
    contador++;
}

ISR(USART_UDRE_vect) {
    if (msg_medidas[indice_msg] != '\0') {
        *p_udr0 = msg_medidas[indice_msg];
        indice_msg++;
    } else {
        indice_msg = 0;
        uart_disponivel = 1;
        *p_ucsr0b &= ~0x20; // Desabilita interrupção UDRE
    }
}

void inicializar(void) {
    cli();
    config_timer2();
    config_uart();
    sei();
}

int main(void) 
{
    inicializar();
    
    while (1) 
    {
        // Dispara uma nova leitura a cada 5 segundos (305 estouros de ~16.38ms)
        if (base_de_tempo >= 305 && etapa == 0 && uart_disponivel == 1) {
            base_de_tempo = 0;
            etapa = 1; // Inicia a máquina de estados do DHT11
        }

        switch (etapa)
        {
            case 1:     // Solicitando leitura 
                if ((*p_PORTD & 0x10) == 0x10 && (*p_DDRD & 0x10) == 0x10 && contador <= 9000) { 
                    *p_PORTD &= ~(1 << 4);  // Puxa PD4 para GND
                } 
                else if (contador > 9000 && (*p_PORTD & 0x10) == 0x00) 
                {
                    etapa = 2;
                    *p_PORTD |= (1 << 4);   // Retorna para Nível Alto
                    *p_DDRD &= ~(1 << 4);   // Libera o barramento (Configura PD4 como Entrada)
                    contador = 0;
                }
                break;
            
            case 2:     // Resposta de presença do DHT11 (80us baixo + 80us alto)
                if ((*p_PIND & 0x10) == 0x00)   
                // Verifica borda de descida
                {
                    comecou = 1;
                    contador = 0;
                }
                else if (comecou == 1 && contador >= 40 && (*p_PIND & 0x10) == 0x10) {
                // Verifica se passou 80us e está em borda de subida
                    comecou = 2;
                    contador = 0;
                }
                else if (comecou == 2 && contador >= 40 && (*p_PIND & 0x10) == 0x00) {
                    comecou = 0;
                    contador = 0;
                    etapa = 3;
                }
                break;

            case 3:     // Recepção dos 40 bits
                if (bits_enviados == 40) {
                    etapa = 4;
                    contador = 0;
                    bits_enviados = 0;
                    break;
                }

                if ((*p_PIND & 0x10) == 0x00 && comecou == 0) 
                {
                    comecou = 1; // Início do pulso LOW de 50us
                    contador = 0;
                }
                else if (comecou == 1 && contador >= 50 && (*p_PIND & 0x10) == 0x10)
                {
                    comecou = 2; // Subiu para HIGH (duração define bit 0 ou 1)
                    contador = 0;
                }
                // Detecção do Bit 0 (borda de descida com HIGH < 35us)
                else if (comecou == 2 && (*p_PIND & 0x10) == 0x00 && contador < 35)
                {
                    armazenar(0);
                    comecou = 0;
                    contador = 0;
                    bits_enviados++;
                }
                // Detecção do Bit 1 (borda de descida com HIGH >= 35us)
                else if (comecou == 2 && (*p_PIND & 0x10) == 0x00 && contador >= 35)
                {
                    armazenar(1);
                    comecou = 0;
                    contador = 0;
                    bits_enviados++;
                }
                break;

            case 4:     // Finaliza a leitura e dispara a transmissão serial
                if ((*p_PIND & 0x10) == 0x10 && contador >= 25) { 
                    *p_DDRD |= (1 << 4);   // Retorna o pino como Saída
                    *p_PORTD |= (1 << 4);  // Garante linha em Nível Alto

                    // Formata a mensagem com as variáveis atualizadas por armazenar()
                    num_to_ascii(umidade);
                    msg_medidas[9]  = digitos[0];
                    msg_medidas[10] = digitos[1];

                    num_to_ascii(temperatura);
                    msg_medidas[26] = digitos[0];
                    msg_medidas[27] = digitos[1];

                    uart_disponivel = 0;
                    *p_ucsr0b |= 0x20;     // Ativa interrupção UDRE para enviar via USART

                    etapa = 0;             // Retorna ao estado de repouso (aguarda 5s)
                    contador = 0;
                }
                break;
        }
    }
    return 0;
}
/*

Iago Lucini da Silva 281244
Maria Clara Martinez 281315

*/

#define F_CPU 16000000UL
#include <util/delay.h>
#include <avr/interrupt.h>

// Configuracao dos ponteiros para os registradores do Temporizador 2
unsigned char *p_tccr2a = (unsigned char *)0xB0;
unsigned char *p_tccr2b = (unsigned char *)0xB1;
unsigned char *p_timsk2 = (unsigned char *)0x70;

// Configuracao dos ponteiros para os registradores do Temporizador 0 -> gatilho de 15 ms
volatile unsigned char *p_tccr0a = (volatile unsigned char *)0x44;
volatile unsigned char *p_tccr0b = (volatile unsigned char *)0x45;
volatile unsigned char *p_ocr0a  = (volatile unsigned char *)0x47;
volatile unsigned char *p_tifr0  = (volatile unsigned char *)0x35;

// Configuracao dos ponteiros para os registradores da UART
unsigned char *p_ubrr0h = (unsigned char *)0xC5;
unsigned char *p_ubrr0l = (unsigned char *)0xC4;
unsigned char *p_ucsr0a = (unsigned char *)0xC0;
unsigned char *p_ucsr0b = (unsigned char *)0xC1;
unsigned char *p_ucsr0c = (unsigned char *)0xC2;
unsigned char *p_udr0   = (unsigned char *)0xC6;

// Configuracao dos ponteiros para os registradores da ADC
unsigned char *p_admux  = (unsigned char *) 0x7C;
unsigned char *p_adcsra = (unsigned char *) 0x7A;
unsigned char *p_adcsrb = (unsigned char *) 0x7B;
unsigned char *p_adcl   = (unsigned char *) 0x78;
unsigned char *p_adch   = (unsigned char *) 0x79;

// Configuracao dos ponteiros para os registradores do LED (terminal 11) -> PB3 -> bit 3
unsigned char *p_portb  = (unsigned char *) 0X25;
unsigned char *p_ddrb   = (unsigned char *) 0X24;

// Configuração dos ponteiros para os registradores do sensor rotativo (terminal A0) -> PC0 -> bit 0
unsigned char *p_portc  = (unsigned char *) 0x28;
unsigned char *p_ddrc   = (unsigned char *) 0X27;
unsigned char *p_pinc   = (unsigned char *) 0X26;

// Configuração dos ponteiros para os registradores do PWM
volatile unsigned char *p_ocr2a  = (volatile unsigned char *)0xB3;


// Variaveis relacionadas à temporizacao, à comunicacao serial e ao armazenamento da conversao do ADC
volatile unsigned char uart_disponivel = 1;
volatile unsigned int indice_msg = 0;
volatile unsigned int base_de_tempo = 0;
volatile unsigned int conversao = 1013;
char digitos[4];




void num_to_ascii(unsigned int valor) {
	/****************************************************************************************************************************
	Funcao para conversao do valor da medida para a cadeia de caracteres que a representa
	
	O número é separado em milhar, centena, dezena e unidade e somado com 48, pois este é o valor inicial dos números na tabela ascii
	****************************************************************************************************************************/
	
	unsigned char unidade;
	unsigned char dezena;
	unsigned char centena;
	unsigned char milhar;
	unidade = (valor % 10) + 48;
	dezena = ((valor / 10) % 10) + 48;
	centena = ((valor / 100) % 10) + 48;
	milhar = ((valor / 1000) % 10) + 48;
	digitos[0] = milhar;
	digitos[1] = centena;
	digitos[2] = dezena;
	digitos[3] = unidade;
}


void conversao_ADC(void) {

        // Pega o valor nos registradores adcl e adch e junta para formar o valor
        // Nota: Usar primeiro o adcl depois o adch
        // A0 está diretamente ligado com adcl e adch

        int LSB = *p_adcl;

        conversao = *p_adch; 			             // Aplicando uma mascara
        conversao &= 0x03;
        conversao = (conversao << 8); 	           // Isolando os 2 bits mais significativos

        conversao += LSB; 				        // Somando o resto dos bits
}



void config_ADC(void) {

        *p_admux  = 0x40;    // 0b01000000: ref - 5V, alinhamento a direita, canal A0
        *p_adcsra = 0xAF;   // 0b10101111: ADEN = 1, ADATE = 1 (auto trigger), ADIE  = 1 (Interrupção), prescaler = 128
        *p_adcsrb = 0x03;   // 0b00000011: timer0 compare match A

}


void config_LED(void) {

	//
        *p_ddrb |= 0x08;
}

void config_PWM(void) {
	/*
	TOP_timer2 = 255
	Luminosidade 0% -> duty_cycle = 0% -> OCR2A = 0
	Luminosidade 100% -> duty_cycle = 100% -> OCR2A = 255
	Luminosidade 25% -> duty_cycle_Max_desejado = 25%  -> OCR2A_max = x
		\-> OCR2A_max = 255 * 0,25 ≃ 64

	
	*/

	//
	*p_tccr2a      |= 0x83; // 0b10000011
	*p_ocr2a        = 0x00;	 // Duty cycle inicia em 0% (LED apagado)

}


void config_uart(void) {
	/****************************************************************************************************************************
	Funcao para configuracao da UART
	
	Especificações do protocolo:
		- Baud rate igual a 115.200 bps.
		- Número de bits de dados por frame igual a 8;
		- Bit de paridade par;
		- Uso de um bit de parada;
	Especificações adicionais (particulares para a USART do ATmega328P):
		- Modo double-speed desativado;
		- Modo de transmissão multi-processador desabilitado;
		- Todas as interrupções relacionadas à USART desabilitadas;
		- Somente o transmissor ativado;
		- Modo assíncrono de funcionamento da USART;
	****************************************************************************************************************************/
	*p_ubrr0h = 0x00;
	*p_ubrr0l = 0x08;
	*p_ucsr0a = 0x00;
    *p_ucsr0b = 0x08;
	*p_ucsr0c = 0x26;
}


void config_timer2(void) {
	/****************************************************************************************************************************
	Configuracao do temporizador 2 (8 bits) para gerar interrupcoes periodicas no modo normal

	Relogio = 16e6
	Prescaler = 1024
	Faixa = 256 (Contagem de 0 a TOP = 255)
	Intervalo entre interrupcoes: (Prescaler/Relogio)*Faixa = (1024/16e6)*(255+1) = 16,384 ms
	****************************************************************************************************************************/
	*p_timsk2 = 0x01;
	*p_tccr2a = 0x00;
	*p_tccr2b = 0x07;
}


void config_timer0(void) {

	*p_tccr0a = 0x02;   	 // 0b00000010 -> Modo CTC (WGM01 = 1)
        *p_tccr0b = 0x05;   	 // 0b00000101 -> Prescaler = 1024 (tick = 64 us)
        *p_ocr0a  = 233;   			// Periodo = (233 + 1) * 64 us = 14,976 ms (~15 ms)

}


ISR(TIMER2_OVF_vect){
	/****************************************************************************************************************************
	Interrupção de overflow do temporizador 2 - Acontece a cada 16,384 ms
	****************************************************************************************************************************/
	base_de_tempo++;
}


ISR(USART_UDRE_vect) {
	/****************************************************************************************************************************
	Rotina de servico de interrupcao que trata o evento de buffer vazio da UART
	
	Caso o registrador esteja livre para enviar um caractere e este caractere não indique que a mensagem chegou ao seu final,
	então o registrador de dados recebe o caractere a ser enviado e incrementa o indice para a próxima interrupção
	Caso o caractere indique a mensagem chegou ao seu final, é setado o indice para o começo da mensagem, indicado por meio de
	uma flag que a USART não está mais em uso e desativada a interrupção de buffer vazio da USART
	****************************************************************************************************************************/
	if (indice_msg < 4) {
		*p_udr0 = digitos[indice_msg];
		indice_msg++;
	} else {
		indice_msg = 0;
        *p_udr0 = '\n';
		uart_disponivel = 1;
		*p_ucsr0b &= ~0x20;
	}
}

ISR(ADC_vect)
{
	// Atualiza  a cariavel conversao
	conversao_ADC();

	// Ajusta o duty cycle para ~25%
	*p_ocr2a = (unsigned char)(conversao >> 4);

	// Limpa a flag OCF0A do timer
	*p_tifr0 = 0x02;

}

void configuracoes(void) 
{

        cli();

	config_LED();
	config_timer2();
	config_PWM();
	config_timer0();
	config_uart();
	config_ADC();
	
	*p_tifr0 = 0x02;

	sei();


}


/*

Usaremos o potenciômetro (sensor rotativo que está ligado ao terminal A0) para ajustar a luminosidade do
LED que está conectado no terminal 11 (RGB). O sistema deve fazer a leitura da tensão em A0
periodicamente, a cada intervalo de 15ms (aproximadamente), empregando necessariamente o modo de
disparo automático do ADC associado ao temporizador 0. A cada nova leitura, o sistema deve enviar o
valor equivalente à cadeia binária de 10 bits resultante da conversão para o computador via UART, de
forma que as conversões possam ser acompanhadas no monitor serial. O valor da tensão em A0 deve ser
usado para controlar a luminosidade do LED do terminal 11 através do duty cycle de um sinal PWM: leitura
zero (potenciômetro todo virado para o sentido anti-horário) configura o duty cycle em 0 (LED apagado);
leitura 1023 (potenciômetro todo virado para o sentido horário) configura o duty cycle para
aproximadamente 25% (maior intensidade luminosa).

*/
int main(void) 
{
	configuracoes();
	while (1) {
		/************************************************************************************************************************
		Quando o valor da base de tempo atinge o valor de 19, indica que se passaram aproximadamente 300ms desde que foi zerada
		pela ultima vez
		É verificado também se a USART não está transmitindo nenhuma mensagem ainda
		************************************************************************************************************************/	
	
		if ((base_de_tempo >= 19) && (uart_disponivel == 1)) {
			base_de_tempo = 0;

			// ATUALIZE O VALOR DA VARIAVEL conversao COM A MEDIDA FORNECIDA PELO ADC (10 bits)
                        // Rotina de interrupção**:

			// converte o valor da leitura para ASCII
			num_to_ascii(conversao);
			
			uart_disponivel = 0;

			*p_ucsr0b |= 0x20; // inicia o envio do valor da conversao

		}
	}
	return 0;
}
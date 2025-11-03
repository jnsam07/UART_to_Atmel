#define F_CPU 16000000UL
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>

#define NULL 0
#define ON 1
#define OFF 0

// 타이머 초기값: 8비트, 32분주 기준
#define DO_data   18
#define RE_data   44
#define MI_data   67
#define FA_data   78
#define SOL_data  97
#define LA_data   115
#define TI_data   130
#define HDO_data  137
#define SILENT    0

volatile int tone = SILENT;
volatile int state = OFF;

void putchar0(char c)
{
	while (!(UCSR0A & 0x20));
	UDR0 = c;
}

void put_hex(uint8_t byte)
{
	char hex[] = "0123456789ABCDEF";
	putchar0(hex[(byte >> 4) & 0x0F]);
	putchar0(hex[byte & 0x0F]);
	putchar0('\n');
	putchar0('\r');
}

void uart1_init(void)
{
	UBRR1H = 0;
	UBRR1L = 31; // 31250bps
	UCSR1B = (1 << RXEN1);
	UCSR1C = (1 << UCSZ11) | (1 << UCSZ10);
}

uint8_t uart1_receive(void)
{
	while (!(UCSR1A & (1 << RXC1)));
	return UDR1;
}

ISR(TIMER0_OVF_vect)
{
	if (tone == SILENT) {
		PORTB &= ~(1 << PB4);
		return;
	}

	if (state == ON) {
		PORTB &= ~(1 << PB4);
		state = OFF;
		} else {
		PORTB |= (1 << PB4);
		state = ON;
	}
	TCNT0 = tone;
}

// MIDI 노트 넘버를 Timer 초기값으로 변환
uint8_t note_to_timer(uint8_t note)
{
	switch (note) {
		case 60: return DO_data;  // C4
		case 62: return RE_data;  // D4
		case 64: return MI_data;  // E4
		case 65: return FA_data;
		case 67: return SOL_data;
		case 69: return LA_data;
		case 71: return TI_data;
		case 72: return HDO_data;
		default: return SILENT;   // 나머지는 무음
	}
}

int main()
{
	// UART0: PC 출력용
	UBRR0H = 0;
	UBRR0L = 8; // 115200bps
	UCSR0B = 0x18;
	UCSR0C = 0x06;

	// UART1: MIDI IN용
	uart1_init();

	// Timer0 + 부저 세팅
	DDRB = 0x10;          // B4 출력
	TCCR0 = 0x03;         // 32분주
	TIMSK = 0x01;         // Timer0 Overflow Interrupt Enable
	TCNT0 = 0;
	sei();                // 전역 인터럽트

	uint8_t midi_status = 0;
	uint8_t midi_note = 0;
	uint8_t midi_velocity = 0;

	while (1)
	{
		midi_status = uart1_receive();
		put_hex(midi_status);

		if ((midi_status & 0xF0) == 0x90) // Note On
		{
			midi_note = uart1_receive();
			put_hex(midi_note);

			midi_velocity = uart1_receive();
			put_hex(midi_velocity);

			if (midi_velocity != 0)
			tone = note_to_timer(midi_note);
			else
			tone = SILENT;
		}
		else if ((midi_status & 0xF0) == 0x80) // Note Off
		{
			midi_note = uart1_receive();
			put_hex(midi_note);

			midi_velocity = uart1_receive();
			put_hex(midi_velocity);

			tone = SILENT;
		}
	}
}
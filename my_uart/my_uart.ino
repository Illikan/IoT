#define UART_BUFFER_SIZE 64
#define TX_PIN PD3
#define RX_PIN PD2
#define BIT_PERIOD 208

struct RingBuffer { 
  volatile uint8_t buffer[UART_BUFFER_SIZE]; 
  volatile uint16_t head; 
  volatile uint16_t tail; 
};
RingBuffer tx_buffer = { {0}, 0, 0 }, rx_buffer = { {0}, 0, 0 };

enum TxState { TX_IDLE, TX_BUSY }; 
volatile TxState tx_state = TX_IDLE; 
volatile uint8_t tx_byte_to_send; 
volatile uint8_t tx_bit_index;

enum RxState { RX_IDLE, RX_SAMPLING };
volatile RxState rx_state = RX_IDLE; 
volatile uint8_t rx_byte_received; 
volatile uint8_t rx_bit_index;

void buffer_write(RingBuffer*, uint8_t); 
uint8_t buffer_read(RingBuffer*); 
uint16_t buffer_available(RingBuffer*);
void uart_send(char); 
void uart_send_string(const char*); 
uint8_t uart_available(); 
char uart_read();

void setup() {
  DDRD |= (1 << TX_PIN); PORTD |= (1 << TX_PIN);
  DDRD &= ~(1 << RX_PIN); PORTD |= (1 << RX_PIN);
  Serial.begin(9600);

  cli();
  TCCR1A = 0; TCCR1B = (1 << CS11); TCNT1 = 0;
  EICRA |= (1 << ISC01); EICRA &= ~(1 << ISC00);
  EIFR |= (1 << INTF0); EIMSK |= (1 << INT0);
  sei();
  Serial.println("Software UART ready.");
}

void loop() {

  while (uart_available() > 0) {
    char c = uart_read();
    Serial.print(c);
  }

   while (Serial.available() > 0) {
    char c = Serial.read();
    uart_send(c);
  }
}

ISR(INT0_vect) {
  if (rx_state == RX_IDLE) {
    rx_state = RX_SAMPLING; rx_bit_index = 0; rx_byte_received = 0;
    EIMSK &= ~(1 << INT0);
    OCR1B = TCNT1 + (BIT_PERIOD * 3 / 2); 
    TIFR1 |= (1 << OCF1B); 
    TIMSK1 |= (1 << OCIE1B);
  }
}

ISR(TIMER1_COMPA_vect) { // TX
  if (tx_bit_index < 8) {
    if ((tx_byte_to_send >> tx_bit_index) & 1) { 
      PORTD |= (1 << TX_PIN); 
    } else { 
      PORTD &= ~(1 << TX_PIN); 
    }
    tx_bit_index++;
    OCR1A += BIT_PERIOD;
  } else if (tx_bit_index == 8) {
    PORTD |= (1 << TX_PIN);
    tx_bit_index++;
    OCR1A += BIT_PERIOD;
  } else {
    if (buffer_available(&tx_buffer) > 0) {
      tx_byte_to_send = buffer_read(&tx_buffer);
      tx_bit_index = 0;
      PORTD &= ~(1 << TX_PIN);
      OCR1A += BIT_PERIOD;
    } else {
      tx_state = TX_IDLE;
      TIMSK1 &= ~(1 << OCIE1A);
    }
  }
}

ISR(TIMER1_COMPB_vect) { // RX
  OCR1B += BIT_PERIOD;
  if (rx_bit_index < 8) {
    rx_byte_received >>= 1;
    if (PIND & (1 << RX_PIN)) { rx_byte_received |= 0x80; }
    rx_bit_index++;
  } else { 
    buffer_write(&rx_buffer, rx_byte_received);
    rx_state = RX_IDLE;
    TIMSK1 &= ~(1 << OCIE1B);
    EIFR |= (1 << INTF0);
    EIMSK |= (1 << INT0);
  }
}

void uart_send(char b) {
  buffer_write(&tx_buffer, b);
  cli();
  if (tx_state == TX_IDLE) {
    tx_state = TX_BUSY;
    tx_byte_to_send = buffer_read(&tx_buffer);
    tx_bit_index = 0;
    PORTD &= ~(1 << TX_PIN);
    OCR1A = TCNT1 + BIT_PERIOD; TIFR1 |= (1 << OCF1A); TIMSK1 |= (1 << OCIE1A);
  }
  sei();
}

void buffer_write(RingBuffer *buf, uint8_t data) { 
  uint16_t next_head = (buf->head + 1) % UART_BUFFER_SIZE; 
  if (next_head != buf->tail) {
    buf->buffer[buf->head] = data; 
    buf->head = next_head;
  } 
}
uint8_t buffer_read(RingBuffer *buf) { 
  if (buf->head == buf->tail) {
    return 0;
  } else { 
    uint8_t data = buf->buffer[buf->tail]; 
    buf->tail = (buf->tail + 1) % UART_BUFFER_SIZE; 
    return data; 
  } 
}
uint16_t buffer_available(RingBuffer *buf) { 
  return (buf->head - buf->tail + UART_BUFFER_SIZE) % UART_BUFFER_SIZE; 
}
void uart_send_string(const char* str) {
  while (*str) {
    uart_send(*str++);
  }
}
uint8_t uart_available() { 
  return buffer_available(&rx_buffer); 
}
char uart_read() { 
  return buffer_read(&rx_buffer); 
}
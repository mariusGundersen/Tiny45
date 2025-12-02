// Servo8Bit Example code
// Ilya Brutman
#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/sleep.h>

#define HIGH 0x1
#define LOW 0x0

#define INPUT 0x0
#define OUTPUT 0x1

#define bitRead(value, bit) (((value) >> (bit)) & 0x01)
#define bitSet(value, bit) ((value) |= (1UL << (bit)))
#define bitClear(value, bit) ((value) &= ~(1UL << (bit)))
#define bitWrite(value, bit, bitvalue) (bitvalue ? bitSet(value, bit) : bitClear(value, bit))

#define LED_PIN PB3
#define SERVO_PIN PB4
#define BUTTON_PIN PB1

void delay(uint16_t milliseconds); // forward declaration to the delay function

class Servo
{
private:
  uint8_t min = 2;
  uint8_t max = 18;
  uint8_t period = 156;

public:
  Servo()
  {
    // Configure PB4 (OC1B) as output
    // pinMode(SERVO_PIN, OUTPUT);
    bitSet(DDRB, SERVO_PIN);

    // Timer1 in PWM mode, prescaler 1
    // Enable timer, disconnect OC1A (PB1) output, enable CK/1024 = 61hz
    TCCR1 = (1 << PWM1A) | (0 << COM1A0) | (1 << CS13) | (0 << CS12) | (0 << CS11) | (0 << CS10);
    // Enable PB4 as output, set on 0 , clear on OCR1B
    GTCCR = (1 << PWM1B) | (1 << COM1B1) | (0 << COM1B0);
    OCR1C = period;
    toTheCenter();
  }

  void toPos(uint8_t v)
  {
    OCR1B = (v / (max - min)) + min;
  }

  void toTheLeft()
  {
    OCR1B = max;
  }

  void toTheRight()
  {
    OCR1B = min;
  }

  void toTheCenter()
  {
    OCR1B = (min + max) / 2;
  }

  bool toggle(bool value)
  {
    if (value)
    {
      toTheLeft();
    }
    else
    {
      toTheRight();
    }
    return !value;
  }
};

// global variables
volatile bool servoState = 0;

int main()
{
  // setup led to be output, and off
  bitWrite(DDRB, LED_PIN, OUTPUT);

  // setup button to be INPUT with PULL_HIGH
  bitWrite(DDRB, BUTTON_PIN, INPUT);
  bitWrite(PORTB, BUTTON_PIN, HIGH);

  // enable PinChangeInterrupt on PB1/PCINT1
  PCMSK = 1 << BUTTON_PIN;
  GIMSK = 1 << PCIE;
  /*
    // power saving
    PRR = 0b1111;

    // disable watchdog
    MCUCR = 0;
    WDTCR = (1 << WDCE) | (1 << WDE);
    WDTCR = 0;

    // disable ADC
    ADCSRA &= ~(1 << ADEN); // Disable ADC
  */
  bitWrite(PORTB, LED_PIN, LOW);
  // sei();

  Servo servo = Servo();
  for (uint8_t t = 0; t < 3; t++)
  {
    servo.toPos(64);
    delay(200);
    bitWrite(PORTB, LED_PIN, HIGH);
    servo.toPos(192);
    delay(200);
    bitWrite(PORTB, LED_PIN, LOW);
  }

  while (1)
  {
    // enable interrupts
    sei();
    // power down, including Brown Out Detection
    MCUCR = _BV(BODS) | _BV(BODSE);
    MCUCR = _BV(BODS) | _BV(SE) | _BV(SM1);

    // power saving
    PRR = 0b1111;

    // disable ADC
    ADCSRA &= ~(1 << ADEN); // Disable ADC

    sleep_cpu();

    // sleeping....

    // woke up!
    // bool wasButtonPressed = bit_is_set(MCUSR, EXTRF);
    MCUSR = 0;
    // disable power saving
    PRR = 0;
    // cli();

    for (uint8_t t = 0; t < 3; t++)
    {
      bitWrite(PORTB, LED_PIN, HIGH);
      delay(100);
      bitWrite(PORTB, LED_PIN, LOW);
      delay(100);
    }

    if (!bitRead(PINB, BUTTON_PIN))
    {
      Servo servo = Servo();
      servoState = servo.toggle(servoState);
      bitWrite(PORTB, LED_PIN, servoState);
      delay(1000);
    }
  }
}

void loop2()
{
  // delay(1000);
  //  digitalWrite(LED_PIN, digitalRead(BUTTON_PIN));

  // delay(1000);
  bitWrite(PORTB, LED_PIN, LOW);
  // sei();
  delay(1000);
}

void loop()
{
  // enable interrupts
  // sei();
  // power down, including Brown Out Detection
  MCUCR = _BV(BODS) | _BV(BODSE);
  MCUCR = _BV(BODS) | _BV(SE) | _BV(SM1);

  // power saving
  PRR = 0b1111;

  // disable ADC
  // ADCSRA &= ~(1 << ADEN); // Disable ADC

  sleep_cpu();

  // sleeping....

  // woke up!
  PRR = 0;
  // cli();
  // bool wasButtonPressed = bit_is_set(MCUSR, EXTRF);
  MCUSR = 0;

  bitWrite(PORTB, LED_PIN, HIGH);

  delay(1000);
  bitWrite(PORTB, LED_PIN, LOW);
  delay(1000);

  Servo servo = Servo();
  servo.toTheLeft();
  delay(1000);
  servo.toTheRight();
  delay(1000);

  if (bitRead(PINB, BUTTON_PIN))
  {
    servoState = servo.toggle(servoState);
    bitWrite(PORTB, LED_PIN, servoState);
    delay(1000);
  }
}

ISR(PCINT0_vect)
{
  // digitalWrite(LED_PIN, HIGH);
}

void delayMicroseconds(uint16_t us)
{
#if F_CPU >= 16000000L
  // for the 16 MHz clock on most Arduino boards

  // for a one-microsecond delay, simply return.  the overhead
  // of the function call yields a delay of approximately 1 1/8 us.
  if (--us == 0)
    return;

  // the following loop takes a quarter of a microsecond (4 cycles)
  // per iteration, so execute it four times for each microsecond of
  // delay requested.
  us <<= 2;

  // account for the time taken in the preceeding commands.
  us -= 2;
#elif F_CPU >= 8000000UL
  // for the 8 MHz internal clock on the ATmega168

  // for a one- or two-microsecond delay, simply return.  the overhead of
  // the function calls takes more than two microseconds.  can't just
  // subtract two, since us is unsigned; we'd overflow.
  if (--us == 0)
    return;
  if (--us == 0)
    return;

  // the following loop takes half of a microsecond (4 cycles)
  // per iteration, so execute it twice for each microsecond of
  // delay requested.
  us <<= 1;

  // partially compensate for the time taken by the preceeding commands.
  // we can't subtract any more than this or we'd overflow w/ small delays.
  us--;
#else
  // for the 1 MHz internal clock on the ATmega168

  // for a one- or two-microsecond delay, simply return.  the overhead of
  // the function calls takes more than two microseconds.  can't just
  // subtract two, since us is unsigned; we'd overflow.
  if (--us == 0)
    return;
  if (--us == 0)
    return;

  // the following loop takes four microseconds (4 cycles)
  // per iteration, so execute it once for every 4 microsecond of
  // delay requested.
  us >>= 2;

  // partially compensate for the time taken by the preceeding commands.
  // we can't subtract any more than this or we'd overflow w/ small delays.
  us--;
#endif

  // busy wait
  __asm__ __volatile__(
      "1: sbiw %0,1"
      "\n\t"                         // 2 cycles
      "brne 1b" : "=w"(us) : "0"(us) // 2 cycles
  );
} // end delayMicroseconds

void delay(uint16_t milliseconds)
{
  for (uint16_t i = 0; i < milliseconds; i++)
  {
    delayMicroseconds(1000);
  }
} // end delay
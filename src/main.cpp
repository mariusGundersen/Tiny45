#include <Arduino.h>
#include <avr/sleep.h>

#define BUTTON PB4
#define LED PB3

volatile bool togglestate = 0;

void setup() {
  // disable unused pins
  pinMode(PB0, INPUT_PULLUP);
  pinMode(PB1, INPUT_PULLUP);
  pinMode(PB2, INPUT_PULLUP);
  // PB3 is the led output
  pinMode(LED,OUTPUT);
  // PB4 is the button input
  pinMode(BUTTON, INPUT);
  // enable PinChangeInterrupt on PB4/PCINT4
  PCMSK = 1<<BUTTON;
  GIMSK = 1<<PCIE;

  // power saving
  PRR = 0b1111;

  // disable watchdog
  MCUCR = 0;
  WDTCR = (1<<WDCE)|(1<<WDE);
  WDTCR = 0;

  // disable ADC
  ADCSRA &= ~(1<<ADEN); // Disable ADC
}

void loop() {
  // enable interrupts
  sei();
  // power down, including Brown Out Detection
  MCUCR = _BV(BODS) | _BV(BODSE);
  MCUCR = _BV(BODS) | _BV(SE) | _BV(SM1);
  sleep_cpu();

  // sleeping....

  // woke up!
  cli();
  MCUSR = 0;

  // Indicate state on LED
  digitalWrite(PB3, togglestate);
  
  if(togglestate){
    //Enable watchdog interrupt after 8 seconds
    WDTCR = (1<<WDCE) | (1<<WDE);
    WDTCR = (1<<WDIE) | (0<<WDCE) | (1<<WDE) | (1<<WDP3) | (0<<WDP2) | (0<<WDP1) | (1<<WDP0);
  } else {
    // disable watchdog
    WDTCR = (1<<WDCE)|(1<<WDE);
    WDTCR = 0;
  }
}

volatile uint8_t sleepTime = 0;

ISR (PCINT0_vect)
{
  togglestate = !togglestate;
  sleepTime = 0;
}

ISR (WDT_vect) {
  sleepTime++;
  // after 10 minutes
  if(sleepTime == 75){
    togglestate = false;
  }
}
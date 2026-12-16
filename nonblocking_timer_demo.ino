#include <avr/interrupt.h>
#include <util/atomic.h>

// Arduino Uno (ATmega328P, 16 MHz)
// Timer1 generates one interrupt every 1 ms.

const uint8_t FAST_LED_PIN = 8;
const uint8_t SLOW_LED_PIN = 7;

const uint32_t FAST_TOGGLE_INTERVAL_MS = 100;
const uint32_t SLOW_TOGGLE_INTERVAL_MS = 500;

// Shared with the Timer1 compare-match ISR.
volatile uint32_t systemTicksMs = 0;

ISR(TIMER1_COMPA_vect) {
  // Keep the ISR short: only update the system time.
  systemTicksMs++;
}

uint32_t getSystemTimeMs() {
  uint32_t snapshot;

  // A 32-bit read is not atomic on the 8-bit ATmega328P.
  // Copy it safely while interrupts are briefly disabled.
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    snapshot = systemTicksMs;
  }

  return snapshot;
}

void startOneMillisecondTimer() {
  cli();

  TCCR1A = 0;  // Normal port operation.
  TCCR1B = 0;
  TCNT1 = 0;

  // 16 MHz / 64 prescaler / 1000 Hz = 250 timer counts.
  // CTC counts from 0 through OCR1A, so use 249.
  OCR1A = (F_CPU / 64UL / 1000UL) - 1UL;

  TCCR1B |= (1 << WGM12);              // CTC mode.
  TCCR1B |= (1 << CS11) | (1 << CS10); // Prescaler = 64.
  TIMSK1 |= (1 << OCIE1A);             // Enable compare-match A interrupt.

  sei();
}

void updateLed(uint8_t pin,
               uint32_t intervalMs,
               uint32_t &lastToggleMs,
               bool &ledState,
               uint32_t nowMs) {
  // Unsigned subtraction remains correct when the 32-bit tick counter wraps.
  const uint32_t elapsedMs = nowMs - lastToggleMs;

  if (elapsedMs >= intervalMs) {
    // Preserve the intended schedule rather than drifting with loop execution time.
    const uint32_t elapsedPeriods = elapsedMs / intervalMs;

    // If an odd number of periods elapsed, the LED's final state must flip.
    if (elapsedPeriods & 1U) {
      ledState = !ledState;
    }

    lastToggleMs += elapsedPeriods * intervalMs;
    digitalWrite(pin, ledState ? HIGH : LOW);
  }
}

uint32_t lastFastToggleMs = 0;
uint32_t lastSlowToggleMs = 0;
bool fastLedState = false;
bool slowLedState = false;

void setup() {
  pinMode(FAST_LED_PIN, OUTPUT);
  pinMode(SLOW_LED_PIN, OUTPUT);

  digitalWrite(FAST_LED_PIN, LOW);
  digitalWrite(SLOW_LED_PIN, LOW);

  startOneMillisecondTimer();
}

void loop() {
  const uint32_t nowMs = getSystemTimeMs();

  // Independent tasks: each runs only when its own interval has elapsed.
  updateLed(FAST_LED_PIN, FAST_TOGGLE_INTERVAL_MS,
            lastFastToggleMs, fastLedState, nowMs);

  updateLed(SLOW_LED_PIN, SLOW_TOGGLE_INTERVAL_MS,
            lastSlowToggleMs, slowLedState, nowMs);

  // No delay(): loop() remains free to check both tasks continuously.
}

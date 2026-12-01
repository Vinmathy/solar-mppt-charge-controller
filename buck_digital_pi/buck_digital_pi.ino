/*
 * Step 3B: Digital PI controller for a buck converter
 * Board : Arduino Uno (ATmega328P, 16 MHz)
 *
 * Pin 9  (OC1A) : 50 kHz PWM to the switch driver
 * Pin A0        : Vout through a 10k/10k divider (Vadc = Vout / 2)
 *
 * Control loop runs every Ts = 100 us (10 kHz) inside a Timer2 interrupt:
 *   e[k] = Vref - Vout
 *   I[k] = I[k-1] + Ki*Ts*e[k]      (integral, clamped = anti-windup)
 *   D[k] = Kp*e[k] + I[k]           (clamped to 0 ... DMAX)
 */

// ---------------- Design values ----------------
const float VREF_FINAL = 5.0;      // target output voltage [V]
const float SOFTSTART  = 0.005;    // soft-start ramp time [s] (5 ms)
const float TS         = 100e-6;   // control loop period [s] (10 kHz)

// Gains in duty-cycle units (analog Kp, Ki divided by sawtooth peak 5 V)
const float KP = 0.044;            // 0.22 / 5
const float KI = 200.0;            // 1000 / 5   [1/s]
const float DMAX = 0.90;           // never allow 100% duty

// ---------------- Hardware scaling ----------------
const uint16_t PWM_TOP   = 319;            // 16 MHz / (319 + 1) = 50 kHz
const float    ADC_TO_V  = (5.0 / 1023.0) * 2.0;   // ADC count -> Vout (divider x2)

// ---------------- Controller state ----------------
volatile float integ = 0.0;        // integrator I[k]
volatile float vref  = 0.0;        // ramps 0 -> VREF_FINAL
volatile float vout  = 0.0;        // last measured Vout (for Serial)
volatile float duty  = 0.0;        // last duty cycle (for Serial)
const float VREF_STEP = VREF_FINAL * TS / SOFTSTART;  // Vref increase per sample

void setupPWM() {
  pinMode(9, OUTPUT);
  // Timer1: Fast PWM, mode 14 (TOP = ICR1), non-inverting on OC1A, prescaler 1
  TCCR1A = (1 << COM1A1) | (1 << WGM11);
  TCCR1B = (1 << WGM13) | (1 << WGM12) | (1 << CS10);
  ICR1   = PWM_TOP;
  OCR1A  = 0;                      // start with switch OFF
}

void setupADC() {
  // AVcc reference, channel A0
  ADMUX  = (1 << REFS0);
  // Enable ADC, prescaler 16 -> 1 MHz ADC clock, ~13 us per conversion
  ADCSRA = (1 << ADEN) | (1 << ADPS2);
}

void setupControlTimer() {
  // Timer2: CTC mode, prescaler 8, 16 MHz / 8 / (199 + 1) = 10 kHz
  TCCR2A = (1 << WGM21);
  TCCR2B = (1 << CS21);
  OCR2A  = 199;
  TIMSK2 = (1 << OCIE2A);          // interrupt on compare match
}

uint16_t readADC() {
  ADCSRA |= (1 << ADSC);           // start conversion
  while (ADCSRA & (1 << ADSC));    // wait (~13 us)
  return ADC;
}

// ---------------- The control loop (every 100 us) ----------------
ISR(TIMER2_COMPA_vect) {
  // 1. Soft-start: ramp the reference
  if (vref < VREF_FINAL) {
    vref += VREF_STEP;
    if (vref > VREF_FINAL) vref = VREF_FINAL;
  }

  // 2. Measure
  float v = readADC() * ADC_TO_V;

  // 3. Error
  float e = vref - v;

  // 4. Integral with anti-windup clamp
  integ += KI * TS * e;
  if (integ < 0.0)  integ = 0.0;
  if (integ > DMAX) integ = DMAX;

  // 5. PI output, clamped
  float d = KP * e + integ;
  if (d < 0.0)  d = 0.0;
  if (d > DMAX) d = DMAX;

  // 6. Update PWM
  OCR1A = (uint16_t)(d * (PWM_TOP + 1));

  vout = v;
  duty = d;
}

void setup() {
  Serial.begin(115200);
  setupPWM();
  setupADC();
  setupControlTimer();             // starts the control loop
  sei();
}

void loop() {
  // Print every 100 ms (outside the interrupt, so it does not slow the loop)
  static unsigned long last = 0;
  if (millis() - last >= 100) {
    last = millis();
    noInterrupts();
    float v = vout, d = duty;
    interrupts();
    Serial.print("Vout = ");
    Serial.print(v, 3);
    Serial.print(" V   D = ");
    Serial.println(d, 4);
  }
}
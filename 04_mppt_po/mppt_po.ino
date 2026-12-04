/*
 * Step 4B: Perturb & Observe (P&O) MPPT charge controller
 * Board : Arduino Uno (ATmega328P, 16 MHz)
 *
 * Power stage: solar panel -> buck converter -> 12 V battery
 *
 * Pin 9  (PB1/OC1A) : 50 kHz PWM to the switch driver
 * Pin A0 (PC0)      : panel voltage through a 200k/10k divider  (Vadc = Vpv / 21)
 * Pin A1 (PC1)      : panel current, 0.33 ohm shunt + RC filter (Vadc = Ipv * 0.33)
 *
 * ADC reference: internal 1.1 V (no op-amp needed for the small shunt voltage)
 *
 * Every P&O step (20 ms):
 *   1. wait 10 ms after the last duty change (let the panel voltage settle)
 *   2. average Vpv and Ipv over the next 10 ms
 *   3. P = Vpv * Ipv
 *   4. if P went down, reverse the direction
 *   5. D = D + direction * STEP
 */

// ---------------- P&O settings ----------------
const float D_START = 0.65;    // starting duty cycle
const float D_STEP  = 0.01;    // perturbation size
const float D_MIN   = 0.05;
const float D_MAX   = 0.95;
const unsigned long SETTLE_MS  = 10;   // wait after each duty change
const unsigned long MEASURE_MS = 10;   // averaging window

// ---------------- Sensor scaling ----------------
const float ADC_REF     = 1.1;                    // internal reference [V]
const float ADC_TO_VOLT = ADC_REF / 1023.0;
const float VPV_GAIN    = (200.0 + 10.0) / 10.0;  // divider ratio = 21
const float SHUNT_OHM   = 0.33;

// ---------------- PWM ----------------
const uint16_t PWM_TOP = 319;                     // 16 MHz / 320 = 50 kHz

// ---------------- P&O state ----------------
float duty      = D_START;
float powerPrev = 0.0;
int   direction = +1;           // +1: increase D, -1: decrease D

void setDuty(float d) {
  OCR1A = (uint16_t)(d * (PWM_TOP + 1));
}

void setupPWM() {
  pinMode(9, OUTPUT);
  // Timer1: Fast PWM mode 14 (TOP = ICR1), non-inverting on OC1A, no prescaler
  TCCR1A = (1 << COM1A1) | (1 << WGM11);
  TCCR1B = (1 << WGM13) | (1 << WGM12) | (1 << CS10);
  ICR1   = PWM_TOP;
  setDuty(duty);
}

// Average both ADC channels for 'ms' milliseconds
void measure(unsigned long ms, float &vpv, float &ipv) {
  unsigned long start = millis();
  unsigned long sumV = 0, sumI = 0, n = 0;
  while (millis() - start < ms) {
    sumV += analogRead(A0);
    sumI += analogRead(A1);
    n++;
  }
  vpv = (sumV / (float)n) * ADC_TO_VOLT * VPV_GAIN;
  ipv = (sumI / (float)n) * ADC_TO_VOLT / SHUNT_OHM;
}

void setup() {
  Serial.begin(115200);
  setupPWM();
  analogReference(INTERNAL);       // 1.1 V ADC reference
  analogRead(A0); analogRead(A1);  // dummy reads while the reference settles
  delay(5);
  Serial.println("P&O MPPT start");
  Serial.println("Vpv(V)  Ipv(A)  P(W)   D");
}

void loop() {
  // 1. Let the panel settle after the last duty change
  delay(SETTLE_MS);

  // 2. Measure
  float vpv, ipv;
  measure(MEASURE_MS, vpv, ipv);

  // 3. Power
  float power = vpv * ipv;

  // 4. Observe: did the last step make things worse?
  if (power < powerPrev) {
    direction = -direction;      // walked downhill -> turn around
  }
  powerPrev = power;

  // 5. Perturb
  duty += direction * D_STEP;
  if (duty < D_MIN) duty = D_MIN;
  if (duty > D_MAX) duty = D_MAX;
  setDuty(duty);

  // Log
  Serial.print(vpv, 2);   Serial.print("   ");
  Serial.print(ipv, 3);   Serial.print("   ");
  Serial.print(power, 2); Serial.print("   ");
  Serial.println(duty, 3);
}
# Solar MPPT Charge Controller: Simulation Project

A step-by-step power electronics + embedded systems project, built entirely in simulation (no hardware): from hand calculations for a buck converter to a **solar MPPT charge controller**, where an ATmega328P (Arduino Uno chip) runs a Perturb & Observe algorithm to hold a solar panel at its maximum power point while charging a 12 V battery.

**Highlights:** buck converter design and derivations · LTspice open- and closed-loop simulation · analog PI controller (op-amp) · digital PI controller in C with timer interrupts · solar panel single-diode model · P&O MPPT with voltage and current sensing · every result checked against hand calculations.

**Author:** Kathirgamaththamby Vinmathy, EEE undergraduate, University of Jaffna
**Tools:** LTspice, Proteus 8 Professional, Arduino (C), Python

---

## Project Roadmap

| Step | Description | Status |
|------|-------------|--------|
| 1 | Buck converter design calculations | ✅ Done |
| 2 | Open-loop buck converter simulation (LTspice) | ✅ Done |
| 3A | Closed-loop analog PI control (LTspice) | ✅ Done |
| 3B | Digital PI control with Arduino (Proteus) | ✅ Done |
| 4A | Solar panel model, I-V and P-V curves (LTspice) | ✅ Done |
| 4B | Perturb & Observe MPPT charge controller (Arduino + Proteus) | ✅ Done |

---

## Step 1: Design Calculations

### Specifications

| Parameter | Value |
|-----------|-------|
| Input voltage, Vin | 12 V |
| Output voltage, Vout | 5 V |
| Output current, Iout | 1 A |
| Switching frequency, fs | 50 kHz |
| Inductor current ripple, ΔIL | 30% of Iout = 0.3 A |
| Output voltage ripple, ΔVout | 1% of Vout = 50 mV |

### 1. Duty cycle (volt-second balance)

In steady state, the average voltage across the inductor is zero.

- Switch ON (time DT): $V_L = V_{in} - V_{out}$
- Switch OFF (time (1−D)T): $V_L = -V_{out}$

$$(V_{in} - V_{out})DT = V_{out}(1 - D)T \;\Rightarrow\; D = \frac{V_{out}}{V_{in}} = \frac{5}{12} = 0.417$$

### 2. Inductor

$$L = \frac{(V_{in} - V_{out})\,D}{f_s\,\Delta I_L} = \frac{7 \times 0.417}{50{,}000 \times 0.3} = 194\ \mu H \;\rightarrow\; \textbf{220 µH}$$

### 3. Output capacitor

The triangular inductor ripple current flows into the capacitor. The charge delivered in the positive half-cycle is the triangle area:

$$\Delta Q = \frac{1}{2}\cdot\frac{T}{2}\cdot\frac{\Delta I_L}{2} = \frac{T\,\Delta I_L}{8} \;\Rightarrow\; C = \frac{\Delta I_L}{8 f_s \Delta V_{out}} = 15\ \mu F \;\rightarrow\; \textbf{22 µF}$$

### Final component values

| D | L | C | R_load |
|---|---|---|--------|
| 0.417 | 220 µH | 22 µF | 5 Ω |

---

## Step 2: Open-Loop Simulation (LTspice)

![Schematic](images/schematic.png)

- Switch: voltage-controlled switch (`Ron = 10 mΩ`)
- Diode: MBR745 Schottky
- Gate signal: `PULSE(0 5 0 10n 10n Ton 20u)`

### Results (measured over 4–5 ms, steady state)

| Parameter | Calculated | Simulated | Match |
|-----------|-----------|-----------|-------|
| ΔIL | 0.265 A | 0.275 A | ✅ |
| ΔVout | 30.1 mV | 29.6 mV | ✅ |
| Vout (D = 0.417) | 5.00 V | 4.758 V | ⚠️ diode drop |
| Vout (D = 0.4365, corrected) | 5.00 V | **5.002 V** | ✅ |

![Output voltage](images/vout.png)
![Switch node voltage](images/vsw.png)
![Inductor current](images/il.png)

### Why was Vout only 4.758 V? (Diode drop analysis)

When the switch is OFF, the diode conducts and the switch node sits at **−Vd**, not 0 V (seen as about −0.4 V in the V(sw) waveform). The volt-second balance becomes:

$$(V_{in} - V_{out})DT = (V_{out} + V_d)(1 - D)T$$

$$\Rightarrow\; V_{out} = D\,V_{in} - (1 - D)\,V_d$$

Using the simulated Vout = 4.758 V:

$$V_d = \frac{D\,V_{in} - V_{out}}{1 - D} = \frac{0.417 \times 12 - 4.758}{0.583} = \textbf{0.422 V}$$

This matches the switch-node waveform. The corrected duty cycle for exactly 5 V is:

$$D = \frac{V_{out} + V_d}{V_{in} + V_d} = \frac{5.422}{12.422} = 0.4365 \;\Rightarrow\; T_{on} = 8.73\ \mu s$$

With this correction, the simulation gave **Vout = 5.002 V**.

---

## Step 3A: Closed-Loop PI Control (LTspice)

A fixed duty cycle cannot handle changes in input voltage, load current or diode drop. Step 3A adds feedback: the output is measured and the duty cycle is adjusted automatically.

![Closed-loop schematic](images/cl_schematic.png)

### How the loop works

```
Vref ──►(+) PI controller ──► Vc ──► Comparator ◄── Sawtooth (0–5 V, 50 kHz)
         ▲                              │
         │                           PWM (D)
         └──────── Vout ◄──── Buck converter
```

1. **Error:** e = Vref − Vout
2. **PI controller (op-amp):** turns the error into a control voltage Vc
3. **PWM comparator:** the switch is ON while Vc is above the sawtooth, so **D = Vc / 5**. In this circuit, the voltage-controlled switch S1 itself acts as the comparator (control + = Vc, control − = sawtooth).

### PWM: why D = Vc / V_peak

The sawtooth rises linearly from 0 to V_peak in one period T: $v_{saw}(t) = V_{peak}\,t/T$.
The switch turns OFF when $v_{saw}(t_{on}) = V_c$:

$$\frac{V_{peak}\,t_{on}}{T} = V_c \;\Rightarrow\; D = \frac{t_{on}}{T} = \frac{V_c}{V_{peak}}$$

### PI controller derivation (inverting op-amp)

The non-inverting input is at Vref. Vout enters the inverting input through Rin, and the feedback path is Rf in series with Cf.

- Virtual short: $V_- = V_+ = V_{ref}$
- Current through Rin: $i = (V_{out} - V_{ref})/R_{in}$
- The op-amp input draws no current, so the same current flows through $Z_f = R_f + \frac{1}{sC_f}$: $V_{ref} - V_c = i\,Z_f$

$$V_c = V_{ref} + \frac{R_f}{R_{in}}\,e + \frac{1}{s\,R_{in}C_f}\,e$$

| Component | Value | Result |
|-----------|-------|--------|
| Rin | 10 kΩ | |
| Rf | 2.2 kΩ | Kp = Rf/Rin = 0.22 |
| Cf | 100 nF | Ki = 1/(Rin·Cf) = 1000 s⁻¹ |

The integral term keeps changing Vc until e = 0, so the output settles at exactly Vref even with the diode drop.

### Test conditions

- **Soft-start:** Vref ramps 0 → 5 V over 5 ms
- **Line step:** Vin 12 V → 10 V at 10 ms
- **Load step:** 5 Ω → 2.5 Ω (1 A → 2 A) at 15 ms
- `.tran 0 25m 0 uic` (operating point skipped, all capacitors start at 0 V)

![Closed-loop output voltage](images/cl_vout.png)

### Results

| Test | Peak deviation | Recovery | Final Vout | Vc (D) |
|------|----------------|----------|------------|--------|
| Startup | 5.65 V (+13%) | ~7 ms | 5.001 V | 2.184 V (0.437) |
| Vin 12 → 10 V | 4.19 V (−16%) | ~2 ms | 4.99997 V | 2.603 V (0.521) |
| Load 1 → 2 A | 3.61 V (−28%) | ~3 ms | 4.99997 V | 2.619 V (0.524) |

**Open-loop vs closed-loop startup:**

| | Open-loop | Closed-loop |
|---|---|---|
| Vout | 4.758 V (D set by hand) | 5.000 V (automatic) |
| Overshoot | 6.4 V | 5.65 V |
| Inductor current peak | 1.88 A | 1.28 A |

![Measurement log](images/cl_log.png)

### Checking the controller against hand calculations

Using the diode-corrected duty cycle $D = (V_{out} + V_d)/(V_{in} + V_d)$ and $V_c = 5D$:

| Vin | Predicted Vc | Simulated Vc |
|-----|--------------|--------------|
| 12 V | 0.4365 × 5 = 2.1825 V | 2.1838 V ✅ |
| 10 V | 0.5203 × 5 = 2.601 V | 2.604 V ✅ |

The controller found the same duty cycle as the hand calculation, without being told the diode drop.

### Does D depend on load current?

In an ideal buck, D = Vout/Vin and load current does not appear. In the simulation, D rose slightly from 0.5205 (1 A) to 0.5238 (2 A). Back-calculating the diode drop with $V_d = (D\,V_{in} - V_{out})/(1 - D)$:

- 1 A: Vd = 0.428 V
- 2 A: Vd = 0.500 V

Higher current means higher conduction losses (diode drop and switch Ron), and the controller compensated for them automatically.

### Lessons from debugging

1. **Integrator windup from the DC operating point:** in the first run, Vout stayed at 0 V for 1.3 ms. Before the transient, LTspice solved the DC operating point: the switch's 1 MΩ off-resistance leaked about 60 µV to the output, and the op-amp gain of 100,000 pushed Vc to about −6 V. The integrator needed 1.3 ms to unwind:
   $V_c(t) = -6 + 1.22 \times 2500\,t + 1.25\times10^6\,t^2 = 0$ at $t \approx 1.3$ ms ✅. Fixed with `uic`.
2. **Reference feed-forward causes overshoot:** in this op-amp topology, Vref passes directly into Vc. The integrator has to wind down to about −3.9 V to reach the steady-state Vc of 2.18 V, which needs Vout > Vref for a while. A slower soft-start (2 ms → 5 ms) reduced the overshoot from 6.5 V to 5.65 V.

### Limitations and future work

- The 28% dip on a load step is too large for a real supply (typically ±5%). Options: a faster controller (with a stability check), a larger output capacitor, or a Type-III compensator.
- Add anti-windup and a clamp on Vc.
- Frequency-domain design: Bode plot of the loop gain, phase margin.

---

## Step 3B: Digital PI Control with Arduino (Proteus)

The analog controller from Step 3A (op-amp, sawtooth, comparator) is replaced by C code running on an ATmega328P (Arduino Uno chip), simulated in Proteus 8 Professional.

| Analog (Step 3A) | Digital (Step 3B) |
|---|---|
| Op-amp PI | PI equation in C |
| Sawtooth + comparator | Timer1 hardware PWM (the timer counter is a digital sawtooth) |
| Vout wired to the op-amp | 10k/10k divider → ADC (PC0/A0) |
| Continuous time | Sampled every Ts = 100 µs |

![Proteus schematic](images/dpi_schematic.png)

### Circuit

| Part | Component | Note |
|---|---|---|
| Microcontroller | ATmega328P, 16 MHz | CKDIV8 unprogrammed |
| High-side switch | IRF4905 P-MOSFET | Source to +12 V, drain to SW node |
| Level shifter | 2N2222 NPN | Pulls the gate low to turn Q1 on |
| Gate pull-up | 100 Ω | Turns Q1 off |
| Base resistor | 470 Ω | |
| Diode | 10TQ045 Schottky | |
| L, C, R_load | 220 µH, 22 µF, 5 Ω | Same as Steps 1–3A |
| Feedback | 10k/10k divider → PC0 | Vadc = Vout / 2 |

**Why a P-MOSFET and an NPN?** The switch sits between +12 V and the SW node (high side). A P-MOSFET turns on when its gate is pulled below its source, but the Arduino pin only gives 0–5 V. The NPN shifts the level: pin HIGH → NPN on → gate ≈ 0 V → Vgs ≈ −12 V → MOSFET ON. Pin LOW → NPN off → gate pulled to 12 V → Vgs = 0 → MOSFET OFF.

### Discretizing the PI controller

Analog PI in duty-cycle units: $D(t) = K_p\,e(t) + K_i\int e\,dt$

Code cannot integrate continuously, so the integral is approximated by adding rectangles of width Ts each sample (backward Euler):

$$\int e\,dt \approx \sum e[k]\,T_s \;\Rightarrow\; I[k] = I[k-1] + K_i\,T_s\,e[k]$$

$$D[k] = K_p\,e[k] + I[k]$$

**Gain conversion:** the analog controller produced Vc, with D = Vc/5. The digital controller computes D directly, so both gains are divided by 5:

- Kp = 0.22 / 5 = **0.044**
- Ki = 1000 / 5 = **200 s⁻¹**

### Choosing the sampling time

The LC filter resonates at about 2.3 kHz (period 435 µs), so the controller must sample much faster. Tested on an averaged buck model in Python:

| Ts | Sampling rate | Startup peak | Result |
|---|---|---|---|
| 200 µs | 5 kHz | 8.1 V | ❌ Unstable |
| **100 µs** | **10 kHz** | **5.0 V** | ✅ Stable |

Rule of thumb: sample at least 10× faster than the loop bandwidth.

### Improvements over the analog controller

- **Anti-windup:** the integrator is clamped to 0 … 0.9, so it cannot wind up.
- **No reference feed-forward:** the analog topology added Vref directly to Vc, which caused startup overshoot. The digital law has no such term; the averaged model predicts no overshoot (5.65 V → 5.0 V).
- **Duty limit:** D is capped at 0.9, so the switch is never fully on.

### Code structure ([buck_digital_pi.ino](03_buck_digital_pi/buck_digital_pi.ino))

| Peripheral | Setting | Purpose |
|---|---|---|
| Timer1 | Fast PWM mode 14, ICR1 = 319, prescaler 1 | 16 MHz / 320 = 50 kHz PWM on OC1A (pin 9 = PB1) |
| Timer2 | CTC, OCR2A = 199, prescaler 8 | 10 kHz interrupt, runs the control loop |
| ADC | AVcc reference, prescaler 16 | About 13 µs per conversion (default is 104 µs, too slow) |
| `loop()` | Serial at 115200 baud | Prints Vout and D every 100 ms without disturbing the control loop |

Inside the Timer2 interrupt, every 100 µs: ramp Vref (5 ms soft-start) → read ADC → error → integrate and clamp → PI output and clamp → write `OCR1A = D × 320`.

### Results

![Oscilloscope](images/dpi_scope.png)

*Yellow: Vout (2.5 V/div). Blue: PB1 PWM from the Arduino (5 V/div). Pink: SW node (5 V/div). 10 µs/div.*

![Virtual terminal](images/dpi_terminal.png)

| Measurement | Value |
|---|---|
| Vout (ADC, Serial) | 4.976 – 5.024 V |
| PWM frequency | 50 kHz (period 20 µs) ✅ |
| SW node swing | 0 – 12 V ✅ |
| Duty cycle chosen by controller | ≈ 0.36 |

The Vout readings vary in steps of about 10 mV: that is the ADC resolution, 10 V / 1023 ≈ 9.8 mV per count (with the ×2 divider).

### Why is D only 0.36, not 0.44?

On the scope, the SW node rises together with the PWM signal but **falls on a slope, about 1.2 µs after the PWM goes low**. The MOSFET is turned ON actively (the NPN pulls the gate down hard) but turned OFF passively (the 100 Ω resistor charges the large IRF4905 gate capacitance, about 3400 pF). The switch therefore stays on longer than commanded, and the integral term automatically lowered D to compensate: (0.44 − 0.36) × 20 µs ≈ 1.6 µs, consistent with the delay seen on the scope.

### Lessons from debugging

1. **Missing MOSFET model:** IRF9540N passed the "parts with models" filter, but its SPICE subcircuit file was missing. Replaced with IRF4905.
2. **Pin numbers:** the Proteus ATmega328P symbol uses **TQFP** pin numbers, not DIP. PB1/OC1A is pin 13 there, not 15. Always connect by pin name.
3. **MOSFET orientation:** in the P-MOSFET symbol, the body diode's cathode marks the source. If source and drain are swapped, the body diode conducts permanently and Vout sticks near 11 V.
4. **AVCC not connected:** the ADC read 1023 (exactly 10.000 V), so the controller held D = 0. Connecting AVCC to +5 V fixed it.
5. **Slow gate turn-off caused oscillation:** with a 470 Ω gate pull-up, turn-off took several µs out of a 20 µs period. The effective duty cycle became much larger than commanded, and Vout oscillated between 3.5 V and 6.2 V. Changing the pull-up to 100 Ω and the base resistor to 470 Ω made the loop stable.

### Limitations and future work

- Use a push-pull (totem-pole) gate driver or a driver IC (TC4420, IR2110) to turn the MOSFET off actively.
- Repeat the line-step and load-step tests from Step 3A in Proteus.
- Use fixed-point arithmetic instead of float to shorten the interrupt time.
- Raise the ADC resolution (oversampling) to reduce the 10 mV output steps.

---

## Step 4A: Solar Panel Model (LTspice)

### Why MPPT?

A solar panel's power depends on the voltage it is held at. Connected directly to a 12 V battery, the panel is forced to about 12 V, far from its best operating point:

![P-V curves](images/pv_curves.png)

| Sunlight (G) | Pmp | Vmp | Power at 12 V (direct to battery) | Lost |
|---|---|---|---|---|
| 1 (full sun) | 19.09 W | 17.85 V | 13.90 W | **27%** |
| 0.5 | 8.72 W | 17.09 V | 6.71 W | **23%** |
| 0.25 | 3.75 W | 16.11 V | 3.11 W | **17%** |

![PV measurement log](images/pv_log.png)

An MPPT charge controller places a buck converter between the panel and the battery. The converter holds the panel at its maximum power point (MPP) and delivers that power to the battery at 12 V. For a buck converter feeding a fixed battery voltage, $V_{bat} \approx D\,V_{pv}$, so changing D moves the panel along its curve: **higher D → lower panel voltage**.

### Single-diode model derivation

A solar cell is a light-generated current source in parallel with a PN junction, with series and shunt losses:

```
       ┌──── Rs ──── PV+
   ↑ Iph   ▽ D   Rsh
       └─────┴─────┴──── PV−
```

KCL at the junction node:

$$I = I_{ph} - I_0\left(e^{\frac{V + I R_s}{N V_t}} - 1\right) - \frac{V + I R_s}{R_{sh}}$$

- Short circuit (V = 0): $I \approx I_{ph} = I_{sc}$
- Open circuit (I = 0): $I_{sc} = I_0\,e^{V_{oc}/(N V_t)} \Rightarrow I_0 = I_{sc}\,e^{-V_{oc}/(N V_t)}$

One diode represents all 36 cells in series, so $N = n \times 36 = 1.3 \times 36 = 46.8$ and $N V_t = 46.8 \times 25.85\text{ mV} = 1.21\text{ V}$.

| Parameter | Value |
|---|---|
| Isc | 1.2 A × G |
| Voc | 21.6 V |
| N | 46.8 |
| I₀ | 1.2 / e^(21.6/1.21) = 2.11 × 10⁻⁸ A |
| Rs | 0.3 Ω |
| Rsh | 300 Ω |

LTspice: `.model DPV D(Is=2.11e-8 N=46.8)`, `.step param G list 0.25 0.5 1`, `.dc V1 0 22 0.01`.

### Observations

1. **Current scales with sunlight, voltage barely changes.** Halving G halves Isc, but $V_{oc} = N V_t \ln(I_{sc}/I_0)$ depends on the *log* of current: Voc only drops from 21.5 V to 19.6 V for a 4× drop in light.
2. **Vmp moves:** 17.85 V → 17.09 V → 16.11 V as sunlight falls (and it also drops with temperature, about −0.4 %/°C). A fixed operating voltage cannot follow it, so the MPP must be *tracked*.
3. **Vmp ≈ 0.82 × Voc** at every sunlight level (17.85/21.54, 17.09/20.63, 16.11/19.64). This is the basis of the simpler "fractional Voc" MPPT method.

---

## Step 4B: Perturb & Observe MPPT (Arduino + Proteus)

The Step 3B hardware is reused: the 12 V supply is replaced by the solar panel model, and the 5 Ω load by a 12.5 V battery. The PI voltage controller is replaced by a hill-climbing algorithm.

![MPPT schematic](images/po_schematic.png)

### The P&O algorithm

Every 20 ms:

1. **Perturb:** change D by ±0.01
2. **Observe:** measure the new panel power P = Vpv × Ipv
3. If P increased → keep going in the same direction
4. If P decreased → reverse direction (the peak was passed)

At the MPP the algorithm cannot stand still: it oscillates around the peak between three neighbouring duty cycles. This is the normal P&O behaviour.

### Design choices (tested on an averaged model in Python first)

| Start D | Step ΔD | Time to reach MPP | Tracking efficiency |
|---|---|---|---|
| 0.60 | 0.005 | 340 ms | 96.7% |
| **0.65** | **0.01** | **80 ms** | **99.7%** |

- **Start D = 0.65:** below about D = 0.6, D × Voc is less than the battery voltage, no current flows and the power is zero everywhere, so the algorithm has no slope to climb.
- **Settle 10 ms, then average 10 ms:** after each duty change the panel voltage needs time to settle (input capacitor and panel). Measuring too early gives the wrong direction.
- After a sudden sunlight step from G = 1 to 0.5, the new MPP was found within about 20 ms in the averaged model.

### Circuit

| Part | Component |
|---|---|
| Panel model | CSOURCE 1.2 A, DIODE (IS = 2.11E-8, N = 46.8), Rsh 300 Ω, Rs 0.3 Ω |
| Input capacitor | 100 µF across the panel |
| Switch and driver | IRF4905, 2N2222, 100 Ω gate pull-up to PV+, 470 Ω base resistor (as Step 3B) |
| Diode, L, C | 10TQ045, 220 µH, 22 µF |
| Battery | 12.5 V |
| Voltage sense | 200k / 10k divider → PC0 (ADC0) |
| Current sense | 0.33 Ω shunt → 1k / 1 µF RC filter → PC1 (ADC1) |
| ADC reference | Internal 1.1 V |

**Two grounds:** the converter return (battery −, diode anode, output capacitor) forms a node "CG", connected to the panel negative (GND) only through the shunt. All panel current returns through the shunt, so its voltage is Ipv × 0.33. The RC filter averages the 50 kHz current pulses.

**Why the 1.1 V internal reference instead of an op-amp:** the first design used a 0.1 Ω shunt and an LM358 with gain 21. The LM358 model caused a SPICE convergence failure ("timestep too small" on the op-amp's internal supply node). Using the ATmega's internal 1.1 V reference reads the shunt directly with enough resolution:

| | Op-amp design | Final design |
|---|---|---|
| Shunt | 0.1 Ω × gain 21 | 0.33 Ω, no amplifier |
| ADC counts at 1.07 A | ~460 | ~328 |
| Vpv divider | 39k / 10k | 200k / 10k (21.6 V → 1.03 V) |
| Shunt loss | 0.11 W | 0.38 W (2%) |

### Code ([mppt_po.ino](04_mppt_po/mppt_po.ino))

- Timer1: 50 kHz PWM on OC1A (same as Step 3B)
- `analogReference(INTERNAL)`: 1.1 V ADC reference
- `loop()`: settle 10 ms → average Vpv and Ipv for 10 ms → P&O decision → new duty → print Vpv, Ipv, P, D

### Results

| | Full sun (I1 = 1.2 A) | Half sun (I1 = 0.6 A) |
|---|---|---|
| Model MPP | 17.85 V, 19.09 W | 17.09 V, 8.72 W |
| Tracked Vpv | **17.5 – 18.2 V** | **16.6 – 17.0 V** |
| Duty cycle | 0.62 ↔ 0.63 ↔ 0.64 | 0.65 ↔ 0.66 ↔ 0.67 |
| Measured Ipv (shunt) | ~0.98 A | ~0.43 A |
| Measured P (converter input) | ~17.5 W | ~7.2 W |

![Full sun](images/po_terminal_g1.png)
![Half sun](images/po_terminal_g05.png)

- The controller found the MPP and, when sunlight was halved, moved the panel voltage left by about 1 V, as the P-V curves predict.
- The three-point duty-cycle oscillation is visible in the D column.
- D rose when sunlight fell: the panel voltage dropped, and the converter needs $D \approx V_{bat}/V_{pv}$.

### Where did 9% of the current go? (Gate driver loss)

At 17.73 V the panel model gives about 1.07 A, but the shunt measured only 0.98 A. The missing current flows through the gate driver: when Q2 is on, current runs from PV+ through the 100 Ω pull-up and Q2 straight to GND, bypassing the shunt.

$$I_{gate} = \frac{V_{pv}}{100\ \Omega} \times D = \frac{17.7}{100} \times 0.63 \approx 0.11\text{ A}$$

$$P_{gate} \approx 17.7 \times 0.11 \approx 2\text{ W} \;(\approx 10\% \text{ of the panel power})$$

The half-sun run confirms it: model current 0.52 A − gate current 0.11 A = 0.41 A ≈ measured 0.43 A. The panel itself was operating at its MPP (16.75 V × 0.52 A ≈ 8.7 W ≈ Pmp).

The strong 100 Ω pull-up fixed the oscillation in Step 3B, but here it costs 10% efficiency. A real design would use a push-pull gate driver or a driver IC, which draws only milliamps.

### Lessons from debugging

1. **SnapEDA parts have no simulation models:** the "solar panel" parts found in Proteus were PCB footprints only, so the panel was built from a current source, diode and resistors.
2. **A series resistor that is too large hides the panel:** with Rs accidentally set to 10 kΩ, a 16.7 Ω load read 0.03 V. The reading matched the hand calculation exactly (21 V / 10 kΩ × 16.7 Ω).
3. **Panel model validated in two steps:** open circuit (Voc 21.3 V at 1 A, 17.9 V at the MPP load with 1.2 A), both matching the Python model before building the full circuit.
4. **Gate pull-up must go to the switch's source:** the label "PVP" was first placed on the gate wire, which would have kept the MOSFET off and shorted the panel through Q2.
5. **SPICE convergence:** fixed by removing the op-amp, relaxing the simulator tolerances ("settings for better convergence") and avoiding unnecessary diode transit-time parameters in the panel model.

### Limitations and future work

- **Gate drive:** Vgs reaches −21 V at Voc, above the IRF4905's ±20 V rating. Real hardware needs a 15 V zener from gate to source, and a gate driver IC to remove the 2 W pull-up loss.
- **Battery charging stages:** add constant-voltage (absorption) and float stages, so the controller stops tracking the MPP when the battery is full.
- **Faster P&O:** variable step size (large steps far from the MPP, small steps near it) to reduce the oscillation.
- **Partial shading:** with bypass diodes, the P-V curve can have several peaks and P&O can get stuck on a local one.

---

## Hand Calculations

**Practice exercise:** the same design repeated for Vout = 3.3 V (D = 0.275, L = 159.5 µH → 180 µH, C = 22.7 µF → 33 µF, R = 3.3 Ω)

![3.3 V design calculations](images/hand_calculations1.jpeg)

**Diode drop derivation**

![Diode drop derivation](images/hand_calculations2.jpeg)

---

## Key Learnings

1. **Ripple formulas are accurate:** the simulated ΔIL and ΔVout matched the hand calculations within about 4%.
2. **Real components shift the output:** the diode forward drop reduced Vout by 0.24 V, and the ideal formula D = Vout/Vin needs correcting.
3. **LC resonance at startup:** Vout overshot to about 6.4 V and oscillated at the LC natural frequency, about 2.3 kHz (period about 0.44 ms), which matched the waveform.
4. **Inrush current:** the inductor current peaked at about 1.88 A during startup (nearly twice the 1 A load current), so a real inductor needs a saturation rating of at least 2 A.
5. **Why closed-loop control is needed:** a fixed duty cycle cannot handle changes in Vin, load or diode drop. Step 3A adds feedback to fix this.

---

## Repository Structure

```
├── README.md
├── 01_buck_open_loop/
│   └── buck_open_loop.asc
├── 02_buck_close_loop/
│   └── buck_close_loop.asc
├── 03_buck_digital_pi/
│   ├── buck_digital_pi.ino
│   ├── buck_digital_pi.ino.hex
│   └── buck_digital_pi.pdsprj
├── 04_mppt_po/
│   ├── pv_panel.asc
│   ├── mppt_po.ino
│   ├── mppt_po.ino.hex
│   └── mppt_po.pdsprj
└── images/
    ├── schematic.png, vout.png, vsw.png, il.png, meas_log.png
    ├── hand_calculations1.jpeg, hand_calculations2.jpeg
    ├── cl_schematic.png, cl_vout.png, cl_log.png
    ├── dpi_schematic.png, dpi_scope.png, dpi_terminal.png
    └── pv_curves.png, pv_log.png, po_schematic.png, po_terminal_g1.png, po_terminal_g05.png
```

## How to Run

1. Install [LTspice](https://www.analog.com/en/resources/design-tools-and-calculators/ltspice-simulator.html) (free).
2. Open `01_buck_open_loop/buck_open_loop.asc` (open loop) or `02_buck_close_loop/buck_close_loop.asc` (closed loop).
3. Click **Run**, then press **Ctrl+L** to see the measured values.

**Proteus (Step 3B):**

1. Open `03_buck_digital_pi/buck_digital_pi.pdsprj` in Proteus 8 Professional.
2. Double-click the ATmega328P and set **Program File** to `buck_digital_pi.ino.hex`, **Clock Frequency** 16 MHz, **CKDIV8** unprogrammed.
3. Press **Play**. The virtual terminal shows Vout and D; the oscilloscope shows Vout, PWM and the SW node.

**Proteus (Step 4B):** open `04_mppt_po/mppt_po.pdsprj`, set the ATmega328P **Program File** to `mppt_po.ino.hex` (16 MHz, CKDIV8 unprogrammed) and press **Play**. Change the current source I1 (1.2 A = full sun, 0.6 A = half sun) to test tracking. If SPICE reports "timestep too small", choose **System → Set Simulator Options → Settings for better convergence**.

To rebuild a hex: open the `.ino` in the Arduino IDE (board: Arduino Uno) → **Sketch → Export Compiled Binary**.

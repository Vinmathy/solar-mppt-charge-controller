# Solar MPPT Charge Controller: Simulation Project

A step-by-step power electronics + embedded systems project, built entirely in simulation (no hardware).
The final goal is a **solar MPPT charge controller**: a buck converter controlled by a microcontroller running a Perturb & Observe MPPT algorithm.

**Author:** Kathirgamaththamby Vinmathy, EEE undergraduate, University of Jaffna
**Tools:** LTspice, Proteus, Arduino (C)

---

## Project Roadmap

| Step | Description | Status |
|------|-------------|--------|
| 1 | Buck converter design calculations | ✅ Done |
| 2 | Open-loop buck converter simulation (LTspice) | ✅ Done |
| 3A | Closed-loop analog PI control (LTspice) | ✅ Done |
| 3B | Digital PI control with Arduino (Proteus) | 🔄 Next |
| 4 | Solar MPPT (Perturb & Observe) charge controller | ⏳ Planned |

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
└── images/
    ├── schematic.png
    ├── vout.png
    ├── vsw.png
    ├── il.png
    ├── meas_log.png
    ├── hand_calculations1.jpeg
    ├── hand_calculations2.jpeg
    ├── cl_schematic.png
    ├── cl_vout.png
    └── cl_log.png
```

## How to Run

1. Install [LTspice](https://www.analog.com/en/resources/design-tools-and-calculators/ltspice-simulator.html) (free).
2. Open `01_buck_open_loop/buck_open_loop.asc` (open loop) or `02_buck_close_loop/buck_close_loop.asc` (closed loop).
3. Click **Run**, then press **Ctrl+L** to see the measured values.

# ☀️ Solar MPPT Charge Controller: Simulation Project

A step-by-step power electronics + embedded systems project, built entirely in simulation (no hardware).
The final goal is a **solar MPPT charge controller**: a buck converter controlled by a microcontroller running a Perturb & Observe MPPT algorithm.

**Author:** Kathirgamaththamby Vinmathy, EEE undergraduate, University of Jaffna
**Tools:** LTspice, Proteus, Arduino (C)

---

## 🗺️ Project Roadmap

| Step | Description | Status |
|------|-------------|--------|
| 1 | Buck converter design calculations | ✅ Done |
| 2 | Open-loop buck converter simulation (LTspice) | ✅ Done |
| 3A | Closed-loop analog PI control (LTspice) | 🔄 Next |
| 3B | Digital PI control with Arduino (Proteus) | ⏳ Planned |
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

![Schematic](01_buck_open_loop/images/schematic.png)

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

![Output voltage](01_buck_open_loop/images/vout.png)
![Switch node voltage](01_buck_open_loop/images/vsw.png)
![Inductor current](01_buck_open_loop/images/il.png)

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

## ✍️ Hand Calculations

**Practice exercise:** the same design repeated for Vout = 3.3 V (D = 0.275, L = 159.5 µH → 180 µH, C = 22.7 µF → 33 µF, R = 3.3 Ω)

![3.3 V design calculations](01_buck_open_loop/images/hand_calculations1.jpeg)

**Diode drop derivation**

![Diode drop derivation](01_buck_open_loop/images/hand_calculations2.jpeg)

---

## 💡 Key Learnings

1. **Ripple formulas are accurate:** the simulated ΔIL and ΔVout matched the hand calculations within about 4%.
2. **Real components shift the output:** the diode forward drop reduced Vout by 0.24 V, and the ideal formula D = Vout/Vin needs correcting.
3. **LC resonance at startup:** Vout overshot to about 6.4 V and oscillated at the LC natural frequency, about 2.3 kHz (period about 0.44 ms), which matched the waveform.
4. **Inrush current:** the inductor current peaked at about 1.88 A during startup (nearly twice the 1 A load current), so a real inductor needs a saturation rating of at least 2 A.
5. **Why closed-loop control is needed:** a fixed duty cycle cannot handle changes in Vin, load or diode drop. Step 3 adds feedback to fix this.

---

## 📁 Repository Structure

```
├── README.md
└── 01_buck_open_loop/
    ├── buck_open_loop.asc
    └── images/
        ├── schematic.png
        ├── vout.png
        ├── vsw.png
        ├── il.png
        ├── meas_log.png
        ├── hand_calculations1.jpeg
        └── hand_calculations2.jpeg
```

## ▶️ How to Run

1. Install [LTspice](https://www.analog.com/en/resources/design-tools-and-calculators/ltspice-simulator.html) (free).
2. Open `01_buck_open_loop/buck_open_loop.asc`.
3. Click **Run**, then press **Ctrl+L** to see the measured values.

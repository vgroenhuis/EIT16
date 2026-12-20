# EIT 16 | Rev A | instrument-assisted bench prototype

Open EIT.kicad_pro in KiCad 10. Board.png shows the component side. Schematic.pdf and the editable schematic use pin blocks with local net labels. BOM.csv lists nets in physical pin order. No firmware or reconstruction software is included.

## Scope

Based on J. van Steenbergen, UT, April 2026, section 3.3, recommendations and appendices. The experiment used four contacts at 1 kHz. A separate 32-contact instrument had contact detection problems. This board makes 16 contacts individually addressable with no impedance threshold. Electrode count and 2.54 mm wiring are design choices. Use a breakout harness for a belt. Record actual contact positions, orientation and electrode IDs with each run. The adjacent scan assumes cyclic ordering.

For passive, floating electrical phantoms only. No galvanic isolation, independent current cutoff, patient protection or validated fault limits. Never connect to people, animals, transplant material or clinical equipment. Any extension to an ex vivo rig requires separate electrical safety review including grounding, isolation, electrode DC and fault testing.

## Assembly

121.92 × 73.66 mm, four layers, nominal 1.6 mm FR4. F signal, In1 ground, In2 3.3 V, B signal. Hand solder. Check Gerber stack and drill registration in the manufacturer's viewer before ordering. No mounting holes. Use insulated edge supports. Square pads are pin 1. DIP notches face the top edge in Board.png.

U1–4 require the HC part, 24 pins with 15.24 mm row spacing. Verify legacy CD74HC4067E availability first. Alternative is CD74HC4067M96 on a pin-for-pin wide SOIC to 0.6 inch DIP adapter, with clearance checked against the adjacent capacitors. U5 is 7.62 mm DIP. Use 1% metal film axial resistors except R2 at 0.1%, 10.16 mm pitch. C1–5 100 nF ceramic, C6 1 µF nonpolar film, C7 4.7 µF nonpolar ceramic, all 5 mm pitch, body up to 7 × 4.5 mm, ≥10 V. Add a removable J5 shorting link. Parts stock and mechanical fit have not been verified. This is a hand-assembly BOM.

## Wiring to Digilent Analog Discovery 3

Use short leads. Connect common ground first with outputs off. Pin numbers increase downwards.
    
| Header | Pins in order |
|---|---|
| J1 | E01 through E16, one wire per electrode |
| J2 | DIO0 through DIO15, push-pull 3.3 V |
| J3 | W1, W2 at 1.65 V DC, scope 1+, scope 1− |
| J4 | scope 2+, scope 2−, GND, V+ configured at 3.3 V |
| J5 | DIS, GND. Open disables switches via R3. Short enables. |

J3 pins 2 and 4 are the same MID node. Never connect either negative scope input to grounded probe clips. Both channels must be differential. Power the board before applying logic or signals. Define all digital levels before fitting J5. Disable excitation and remove J5 before rewiring. The jumper does not disconnect the instrument ground.

## Signal path and first test

W1 → C6 → R1 → U1 → load → U2 → R2 → MID. U3 and U4 independently sample potentials via unity followers U5A/B. R4 and R5 isolate output leads. R6 and R7 provide input bias. The 15 kΩ resistor limits nominal AC excitation. Current varies with load. The return shunt measures actual return current, subject to input loading and leakage. Unlike a regulated Howland source this circuit needs normalization for every state.

1. With J5 open check V33, MID and all address bits. Set W1 to 1.65 V offset, 0.10 V peak sine, 1 kHz. Check on a scope. Keep every switch terminal within 0–3.3 V.
2. Connect E01 — 1 kΩ — E02 — 1 kΩ — E03 — 1 kΩ — E04. Set digital word 0x2130, then arm. This selects 1→4 and reads 2 minus 3. After settling, CH1 and CH2 should be approximately equal and in phase. With 1.20 V peak drive, expect about 44 mV RMS on each ignoring switch losses. Check the actual amplitude and absence of clipping before increasing drive. Even a short gives about 53 µA RMS at 1.20 V peak in the ideal steady-state model. This is not a fault bound.
3. Swap sense with 0x1230. Expect opposite sign. Replace the middle resistor by 1 kΩ in parallel with 100 nF. Expect approximately 717 − j450 Ω at 1 kHz before loading. Repeat with added 0.9 and 1.5 kΩ series contact resistors. Measure bias, crosstalk and drift. Log a six-hour resistor run before long experiments.
4. Sample both channels together, initially 100 kS/s each at 1 kHz. Discard switching transients and fit the complex fundamental over whole cycles. Compute Z = R2 × CH2 / CH1 using complex phasors and measured R2. Characterize channel mismatch with a known resistor at each frequency. Reject clipped or low-current records using the measured noise floor. Log raw traces, actual frequency, state, time, calibration and flags. The result is transfer impedance.
5. For scanning, connect a closed ring of 16 equal 1 kΩ resistors with one contact per node. The ideal adjacent transfer for non-overlapping pairs in the supplied orientation is −62.5 Ω. Check reciprocity, rotational symmetry and changes when one resistor is shunted. A disconnected electrode can still pick up AC through switch capacitance.

## Timing and limitations

DIO 0–3, 4–7, 8–11 and 12–15 select source, return, positive sense and negative sense respectively. Each nibble codes electrode number minus one. Update together. Use hardware-timed patterns and synchronized acquisition. J5 does not blank transitions. Start with fixed drive and change only sense, then quantify extra settling after changing drive. A 1 µF capacitor and 19 kΩ loop give a roughly 19 ms transient time constant. Use ≥100 ms initially after drive steps and verify residuals. 

Adjacent.csv contains 16 × 13 states. At 1 kHz eight measured cycles alone take 1.664 s/frame. With 100 ms per drive change and two discarded cycles per state, allow 3.68 s plus overhead. Moving samples can distort a frame. Use a fixed pair for faster time series. Real-time ventilation mapping has not been demonstrated. Test 1, 2, 5 and 10 kHz separately with recalibration and adequate sampling. Higher frequencies, phase accuracy and sensitivity to small remote voltages are unverified. Long leads, switch capacitance, shunt loading, gain of one and common-mode rejection limit useful range. Review measured noise before deciding on parallel ADCs or programmable gain.

KiCad ERC, DRC and parity reports are included. Pin blocks are passive, so ERC checks connectivity but cannot verify electrical function. No physical build, analog simulation or acquisition test has been performed.

TI switch data https://www.ti.com/lit/ds/symlink/cd74hc4067.pdf
Microchip buffer https://www.microchip.com/en-us/product/mcp6022
Instrument https://files.digilent.com/datasheets/Analog-Discovery-3-Datasheet.pdf

# Reference design audit and ambient sizing

Design records retrieved 2026-11-29 (US Eastern). Prices are page observations, exclusive of taxes, delivery and stock allocation. The full current prototype basket is in the BOM.

## PicoBuck revision matters

Two COM-13705 boards cost $35 before headers or postage. The drawn v12 board has three AL8860 ICs, separate LED loops, a 33 µH inductor on each channel and a nominal 0.3 Ω sense resistor (about 333 mA). The headline 20–100% analog range is from an earlier guide describing an AL8805 board with lower-rated capacitors. The AL8860 datasheet for v12 describes a 0.3–2.5 V analog transfer, a turn-off threshold and full output with CTRL floating. It does not guarantee continuous light arbitrarily close to that threshold. A 3.3 V DAC requires scaling and a physical default-off interlock. Never share outputs. [v12 schematic, sheet 1](https://cdn.sparkfun.com/assets/d/9/b/2/8/picoBuckv12.pdf) · [AL8860, Electrical Characteristics, Analog Dimming and Inductor Selection](https://cdn.sparkfun.com/assets/5/e/a/3/0/AL8860.pdf) · [legacy guide](https://learn.sparkfun.com/tutorials/picobuck-hookup-guide/picobuck-overview) · [board and observed price](https://www.sparkfun.com/picobuck-led-driver.html)

Screen the single-die Beacon at 3 V from 24 V. Ideal buck duty is 12.5%, outside the IC's 25–75% recommended range. With a 33 µH inductor and a **hypothetical** 0.10 A current swing, the rise takes roughly 157 ns, versus the recommended 500 ns for 4% accuracy. Even an 18 V load would give 550 ns at that assumed swing. Neither calculation determines LED ripple when a capacitor shunts the LED. Low-Vf load, small setpoints, hot parts and capacitor tolerance need bench evidence. The reduction in size and heat does not establish R04.

## Other architecture families

Use the candidate ranking in hardware for the selection record. The following disqualifying mechanisms also apply to replacement parts.

| Family | Example | Implications for this fixture |
|---|---|---|
| Custom peak-current buck | TI TPS92515, PMP15022 | Single-stage conversion reduces loss. Analog IADJ is available. TI's curves depend on ripple and cross into discontinuous conduction. The reference design pulls IADJ toward maximum by default. Five separately regulated power branches require magnetics, sense layout, EMC, load/crossover and transient tests. No approval to fabricate. |
| Two-terminal linear | ADI LT3092 | 0.5–200 mA programmable range accommodates the reduced ambient branch. Low-end floor exceeds some mixed-channel demands and the 303 mA Beacon exceeds the rating. Control, shutdown and cooling still require additional parts. |
| DALI module with a digital control bus | Mean Well LDD-H-DA | Output dimming explicitly uses PWM. A smooth digital fade-command interface cannot satisfy the LED-current requirement by itself. |
| Distributed constant-voltage strip | Waveform CENTRIC HOME, 2700 K | 450 lm/ft nominal. At assumed 70% fixture extraction, about 4.76 ft is required for 1500 delivered lm. The preconfigured strip lacks the 1800 K endpoint. A full reel is listed at $139 before adding optics, power and controller. |
| Linear low-side regulators plus buck-fed low-voltage electronics | Prototype candidate | Avoids switching the LEDs as the dimming mechanism. Trades efficiency for accessible current measurement and control. DC, compensation, leakage and rail-rejection limits must be proved on the assembled harness. |

[TI datasheet rev A, Figs 28–29](https://www.ti.com/lit/ds/symlink/tps92515.pdf) · [TI reference §2.1](https://www.ti.com/lit/ug/tiducq5/tiducq5.pdf) · [ADI LT3092 rev D, p.1](https://www.analog.com/media/en/technical-documentation/data-sheets/lt3092.pdf) · [Mean Well dimming diagram](https://www.meanwell.com/Upload/PDF/LDD-H-DA/LDD-H-DA-SPEC.PDF) · [Waveform strip](https://store.waveformlighting.com/collections/led-strips/products/ultra-high-95-cri-led-strip-lights-for-home-residential) · [Waveform prices](https://www.waveformlighting.com/color-temperature/2700K)

## What reaching 1,500 warm lumens would take

At 70% extraction, the fixture needs 2143 raw lm. At 1800 K the selected Vesta produces a typical 587 lm hot at 500 mA. That requires at least four chips at or below test current, with 1.83 A aggregate warm-channel current (at least 457 mA each if four equally loaded). Using the tabulated 17.6 V typical cold voltage as a power estimate gives 32 W at the LEDs alone. A 24 V linear supply would spend roughly 44 W before control or Beacon loads. An open metal surface with a 30 K rise budget and conservative all-electrical-power-as-heat assumption needs about 0.93 K/W for the LEDs alone, before interface penalties. The larger variant requires a new optical head, parallel *independently regulated* branches, larger spreader and likely a larger base or remote ballast. Four chips cannot simply be wired to the existing outputs. A brighter cooler mix reduces the power needed but changes the appearance. No variant is qualified by this screen.

The executable sensitivity table varies extraction, current and endpoint CCT. Thermal droop and binning dominate extrapolation uncertainty. The optics model is authoritative for the user controls. [Bridgelux DS350 rev L, table 1](https://www.bridgelux.com/sites/default/files/2023-10/ds350_bridgelux_vesta_series_tunable_white_9mm_array_gen_2_data_sheet_202309_rev_l_adding_2250g.pdf) · [trade script](../../tests/scripts/ambient_trade.py) · [results](../../tests/results/ambient_trade.csv)

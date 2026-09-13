# TIM3 Dynamic PWM Validation

## Objective

Validate dynamic PWM/PFM signal generation using TIM3 Channel 1 on the STM32F446RE.

The purpose of this test is to verify that the PWM frequency can be modified at runtime by updating the timer auto-reload and compare values while keeping the timer clock and prescaler fixed.

## Hardware

- NUCLEO-F446RE development board
- STM32F446RE microcontroller
- TIM3 Channel 1
- PWM output: PB4 / Arduino D5
- NUCLEO USER button
- Tektronix TDS1012B oscilloscope

## TIM3 Configuration

- TIM3 clock: 84 MHz
- Prescaler (`PSC`): 83
- Timer tick frequency: 1 MHz
- Timer resolution: 1 us per count
- PWM channel: TIM3 Channel 1
- PWM mode: PWM Mode 1
- Duty cycle: 80%

The timer tick frequency is:

```text
f_timer = 84 MHz / (PSC + 1)
f_timer = 84 MHz / (83 + 1)
f_timer = 1 MHz
```

Therefore, each timer count represents:

```text
T_tick = 1 / 1 MHz = 1 us
```

The PWM frequency is calculated as:

```text
f_PWM = f_timer / (ARR + 1)
```

The required auto-reload value is:

```text
ARR = (f_timer / f_PWM) - 1
```

For an 80% duty cycle, the compare value is calculated as:

```text
period_counts = ARR + 1
CCR1 = period_counts x 80 / 100
```

The HIGH and LOW times are:

```text
T_HIGH = CCR1 x T_tick
T_LOW  = (period_counts - CCR1) x T_tick
```

## Test Frequencies

The firmware cycles through six target frequencies while maintaining an 80% duty cycle.

| Frequency | ARR | CCR1 | Period | HIGH Time | LOW Time |
|---:|---:|---:|---:|---:|---:|
| 1 kHz | 999 | 800 | 1000 us | 800 us | 200 us |
| 2 kHz | 499 | 400 | 500 us | 400 us | 100 us |
| 4 kHz | 249 | 200 | 250 us | 200 us | 50 us |
| 5 kHz | 199 | 160 | 200 us | 160 us | 40 us |
| 8 kHz | 124 | 100 | 125 us | 100 us | 25 us |
| 10 kHz | 99 | 80 | 100 us | 80 us | 20 us |

## USER Button Behavior

Each press of the NUCLEO USER button selects the next PWM frequency:

```text
1 kHz -> 2 kHz -> 4 kHz -> 5 kHz -> 8 kHz -> 10 kHz -> 1 kHz
```

The TIM3 clock and prescaler remain fixed during the test. Only `ARR` and `CCR1` are updated at runtime:

- `ARR` determines the total PWM period and frequency.
- `CCR1` determines the HIGH time and maintains the 80% duty cycle.

## Oscilloscope Validation

The PWM output was measured directly on PB4 / Arduino D5 using a Tektronix TDS1012B oscilloscope.

The observed waveform confirmed that the generated frequency changes according to the value selected with the USER button. The measured period, HIGH time, LOW time, and duty cycle matched the calculated timer values.

The 4 kHz measurement has the following expected values:

- Frequency: 4 kHz
- Period: 250 us
- HIGH time: 200 us
- LOW time: 50 us
- Duty cycle: 80%

## Evidence

### 4 kHz Oscilloscope Measurement

![TIM3 dynamic PWM measured at 4 kHz](media/oscilloscope_4khz.jpg)

### Test Bench Setup

![NUCLEO-F446RE and Tektronix TDS1012B test bench](media/bench_setup.jpg)

## Result

TIM3 Channel 1 successfully generated the required dynamic PWM frequencies of 1 kHz, 2 kHz, 4 kHz, 5 kHz, 8 kHz, and 10 kHz with an 80% duty cycle.

Runtime updates of `ARR` and `CCR1` changed the output frequency correctly without modifying the timer clock or prescaler.

## Status

**PASSED**
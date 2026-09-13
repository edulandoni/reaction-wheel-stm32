\# Reaction Wheel STM32



STM32-based reaction wheel project focused on embedded control, motor characterization, real-time signal generation, and attitude stabilization.



The project is being developed incrementally, validating each subsystem independently before integrating it into the final reaction wheel platform.



\## Main Hardware



\- NUCLEO-F446RE

\- STM32F446RE Cortex-M4

\- Nidec 24H055M020 BLDC motor

\- Bench power supply

\- Oscilloscope

\- Custom motor interface electronics

\- Future IMU for attitude estimation



\## Project Goals



The main objectives are:



\- Learn and apply embedded systems concepts using STM32

\- Characterize and control the reaction wheel motor

\- Generate the required motor control signal using hardware timers

\- Measure motor feedback

\- Implement closed-loop speed control

\- Integrate an IMU

\- Implement attitude stabilization

\- Build a complete reaction wheel test platform



\## Current Status



\### Completed



\- STM32 NUCLEO-F446RE bring-up

\- GPIO configuration using HAL and direct register access

\- RCC and GPIO register analysis

\- TIM3 PWM generation

\- Dynamic runtime frequency modification

\- Oscilloscope validation of PWM frequency and duty cycle



\### Validated Tests



\#### TIM3 Dynamic PWM Validation



Dynamic PWM generation using `TIM3\_CH1` was validated on hardware.



The firmware changes the output frequency at runtime while keeping the timer clock and prescaler fixed.



Tested frequencies:



\- 1 kHz

\- 2 kHz

\- 4 kHz

\- 5 kHz

\- 8 kHz

\- 10 kHz



The generated signals were measured using a Tektronix TDS1012B oscilloscope and matched the theoretical calculations.



Test documentation:



\[`tests/tim3\_dynamic\_pwm`](tests/tim3\_dynamic\_pwm)



\## Development Approach



Each subsystem is tested independently before integration into the final firmware.



The general development sequence is:



Board Bring-up  

↓  

GPIO / Clock Configuration  

↓  

Hardware Timers  

↓  

Dynamic PWM / PFM Generation  

↓  

Motor Interface Electronics  

↓  

Open-loop Motor Control  

↓  

Motor Feedback Measurement  

↓  

Closed-loop Speed Control  

↓  

IMU Integration  

↓  

Attitude Control  

↓  

Complete Reaction Wheel System



\## Repository Structure



reaction-wheel-stm32/  

├── firmware/  

│   └── reaction\_wheel/  

│  

├── tests/  

│   └── tim3\_dynamic\_pwm/  

│  

├── hardware/  

│  

├── docs/  

│  

└── README.md



\## Next Steps



The next development stage is the motor control interface.



Planned work:



\- Validate the transistor interface between STM32 and the motor PFM input

\- Measure the signal before and after the transistor using an oscilloscope

\- Determine suitable resistor values

\- Characterize the motor response to different PFM frequencies

\- Measure the relationship between PFM frequency and motor speed

\- Investigate motor feedback signals



\## Project Status



Work in progress.



The project is being developed as both an embedded systems learning platform and a complete reaction wheel control system.




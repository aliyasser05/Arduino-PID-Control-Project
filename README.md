# Arduino DC Motor Speed Control (Open Loop, P, PI, PID)

Closed-loop speed control of a 12 V JGB37-520 encoder gear motor. A potentiometer sets the target RPM, three buttons switch the control mode, and an I2C LCD shows target and actual speed, so the controllers can be compared live on real hardware.

![Project setup](images/setup.jpg)

## Features

- Four modes: Open Loop, P, PI and PID
- Speed measured from the encoder using a hardware interrupt, sampled every 100 ms
- Integral clamping to limit windup
- Debounced mode buttons and one LED pattern per mode
- 16x2 LCD readout, refreshed once per second
- Target, actual RPM and PWM streamed to the Arduino Serial Plotter

## Hardware

- Arduino Uno (or compatible)
- JGB37-520 DC gear motor with encoder, 12 V
- L298N motor driver
- 12 V power supply
- 16x2 LCD with I2C backpack (address `0x27`)
- Potentiometer, 3 push buttons, 3 LEDs with resistors
- Breadboard and jumper wires

## Wiring

| Component | Arduino pin |
|---|---|
| Encoder A / B | D2 / D3 |
| Buttons: P / PI / PID | D6 / D5 / D4 |
| LEDs: red / green / yellow | D12 / D8 / D7 |
| Driver ENA / IN1 / IN2 | D11 / D10 / D9 |
| Potentiometer wiper | A0 |
| LCD SDA / SCL | A4 / A5 |

Buttons connect between the pin and GND (internal pull-ups are used). Remove the ENA jumper on the L298N so PWM can control the speed. The motor supply, driver and Arduino must share a common ground.

## Controls

| Action | Mode | LEDs |
|---|---|---|
| Power on | Open Loop | Green |
| Press P | P | Red |
| Press PI | PI | Yellow |
| Press PID | PID | All three |

Pressing the active mode's button again returns to Open Loop.

## How it works

Speed is calculated from the pulses counted in each sample:

`RPM = pulses × 60 / (PPR × dt)`, with `PPR = 616`

The controller computes `error = target − actual` and outputs a PWM value limited to 0–255:

`output = Kp·e + Ki·∫e dt + Kd·de/dt`

| Gain | Value |
|---|---|
| Kp | 1.5 |
| Ki | 2.0 |
| Kd | 0.05 |

The target range is 0–140 RPM. In Open Loop the potentiometer sets PWM directly (0–255), so the displayed target is only a reference in that mode.

## Getting started

1. Install the Arduino IDE and a `LiquidCrystal_I2C` library.
2. Wire the circuit as above.
3. Upload the sketch.
4. Open the Serial Plotter at **115200** baud.
5. Turn the potentiometer and switch modes.

## Results

![Serial Plotter showing target RPM, actual RPM and PWM](images/serial-plotter.png)

## Limitations

- Only encoder channel A is counted, so direction is not detected.
- The motor runs in one direction, with no active braking.
- The derivative acts on the error, so sudden target changes can cause a spike.

## Future work

- Quadrature decoding using both channels
- Derivative on measurement, with filtering
- Tuning gains from the Serial monitor
- Recorded step-response comparison of P, PI and PID

## Team

| Name | Contribution |
|---|---|
| Ali Yasser ([GitHub](https://github.com/aliyasser05) · [LinkedIn](https://linkedin.com/in/ali-yasser-350799328)) | Code and plots |
| Haitham | Hardware, cabling and connections |
| Fares | Hardware, cabling and connections |
| Habiba Saber | Ideas |
| Jana Sheriff | Ideas |
| Habiba Hassan | Ideas |

Alexandria National University, Faculty of Computers and Data Science

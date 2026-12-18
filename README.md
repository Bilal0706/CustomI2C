# CustomI2C
A software I2C implementation between an STM and an Arduino to read the temperature and humidity. Uses bit-banging (GPIO pins act as a SDA, SCL) - to emulate/create a software I2C communication protocol. The STM32 is the master and the Arduino is the slave.



https://github.com/user-attachments/assets/d90d9b0e-afbf-41b5-b92f-13f57f0c5ea0

https://github.com/user-attachments/assets/97567d3e-7024-42fa-957d-b77126e86754
Video recorded just after placing a frozen bag of peas on sensor



### Hardware
- Arduino UNO R3
- STM32 C071RB
- DHT22 Temperature/Humidity sensor
- 1.8" 128x160 RGB TFT_LCD 

DHT22 sensor gives the temperature and humidity data to the Arduino through its own communication process.
The Arduino then sends that data to the STM32 via the bit-banged software I2C communication protocol
STM32 is connected to a 1.8" 128x160 RGB TFT_LCD screen which displays the temperature and humidity.


(Readings from the sensor are given every two seconds at minimum) 



### Files I wrote
- main.c
- glyphs.c
- glyphs.h

No HAL (Hardware Abstraction Layer) library was used for the STM32. Code writes to the register bits directly. 
Temperature and Humidity data is transferred over to the screen through a bit-banged SPI communication. The only purpose of the screen is to display the temperature and humidity and this was just the way to send that data over.



### How the I2C communication works

1. STM32 sends a start signal. (Pulling SDA Low when SCL High)
2. STM32 sends address + r/w byte. SDA High for 1, SDA Low for 0.
3. Arduino acknowledges or not acknowledges the address byte.
4. Arduino sends first byte of temperature
5. STM32 sends an acknowledgment
6. Process repeats until second byte of humidity has been sent
7. STM sends a NACK (negative acknowledgment)
8. STM sends a STOP signal

(Notes)

- Two bytes for temperature and two bytes for humidity.
- If STM32 receives a NACK, it will send a STOP signal.
- Bus runs at around ~10KHz speed (SDA and SCL are held for a minimum 50 microseconds). Arduino may also clock stretch.
- A timer is used (TIM1 peripheral on STM32) to start an I2C transaction every 1 second. This also means the screen updates every second.




### Known Limitations
- No timeout if the slave (Arduino) stops responding
- Arduino reads >3V as High. Line is at 3.3V, which works but a level shifter to increase the voltage would be more fail-proof
- A I2C transaction interrupt (SDA, SCL rising or falling) can interrupt a read from the sensor. A checksum is used to catch most of these bad-reads but it does not work every time. 




## Setup

### Building

Open the sketch in /Arduino and upload it

For the STM:
1. Create an empty project for the STM32C071RB.
2. Copy the contents of stm32/Src and stm32/Inc into the project.
3. Add the preprocessor symbol STM32C071xx (Project Properties → C/C++ Build → Settings → MCU GCC Compiler → Preprocessor).
4. Build and run.



### Wiring

**Arduino to STM32 (I2C)**
 
| Arduino | STM32 | Notes |
|---|---|---|
| D2 (SCL) | D8 (PA9) | 4.7 kΩ pull-up to 3.3 V |
| D3 (SDA) | D7 (PA8) | 4.7 kΩ pull-up to 3.3 V |
| GND | GND | Common ground |
 
**DHT22 to Arduino**
 
| DHT22 | Arduino |
|---|---|
| VCC | 5 V |
| DATA | D4, with 4.7 kΩ pull-up to 5 V |
| GND | GND |
 
**STM32 to screen**
 
| Screen | STM32 pin | Board label |
|---|---|---|
| RESET | PB7 | D0 |
| SCK | PB6 | D1 |
| SDA (MOSI) | PA10 | D2 |
| CS | PC7 | D3 |
| DC (A0) | PB5 | D4 |
| VCC, GND, LED | See your module's datasheet | |
 
The screen's "SDA" and "SCL" labels are SPI signals, not I2C.



### Credits

- STM32C0 series reference manual (rm0490)
- DHT22 Datasheet
- Claude for writing each character (glyphs.c) - Libraries such as: afiskon/stm32-st7735 can also be used to write strings.

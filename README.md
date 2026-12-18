# CustomI2C
A software I2C implementation between an STM and an Arduino to read the temperature and humidity. Uses bit-banging (GPIO pins act as a SDA, SCL) - to emulate/create a software I2C communication protocol. The STM32 is the master and the Arduino is the slave.

### Hardware
- Arduino UNO R3
- STM32 C071RB
- DHT22 Temperature/Humidity sensor
- 1.8" 128x160 RGB TFT_LCD 

DHT22 sensor gives the temperature and humidity data to the Arduino.
The Arduino then sends that data to the STM32 via my bit-banged software I2C communication protocol
STM32 is connected to a 1.8" 128x160 RGB TFT_LCD screen which displays the temperature and humidity.

(Temperature is given in Fahrenheit, so it is converted to Celcius before being displayed)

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

- Two bytes for temperature and two bytes for humidity.
- If STM32 receives a NACK, it will send a STOP signal.
- Bus runs at around ~10KHz speed (SDA and SCL are held for a minimum 50 microseconds). Arduino may also clock stretch.
- A timer is used (TIM1 peripheral on STM32) to start an I2C transaction every 1 second. This also means the screen updates every second. 

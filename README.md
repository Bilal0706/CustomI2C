# CustomI2C
Custom I2C implementation between an STM and an Arduino to read the temperature and humidity. Uses bit-banging (GPIO pins act as a SDA, SCL) - to emulate/create a software I2C communication protocol 

### Hardware
- Arduino UNO R3
- STM32 C071RB
- DHT22 Temperature/Humidity sensor
- 1.8" 128x160 RGB TFT_LCD 

DHT22 sensor gives the temperature and humidity data to the Arduino.
The Arduino then sends that data to the STM32 via my bit-banged software I2C communication protocol
STM32 is connected to a 1.8" 128x160 RGB TFT_LCD screen which displays the temperature and humidity.

(Temperature is given in Fahrenheit, so it is converted to Celcius before being displayed)


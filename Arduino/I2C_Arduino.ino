#define DHT_BIT 4

static inline bool readDHTV() { return PIND & (1 << DHT_BIT); }

//Wait for voltage to change. If it waits for more than 100 us it returns false to signify timeout.
static bool wait(bool volt_level)
{
  uint32_t start = micros();
  while (readDHTV() == volt_level){
    if (micros() - start > 100){
      return false;
    }
  }
  return true;
}

static bool sensorTransfer(uint8_t data[5])
{
  //Pull the line low >1ms. Then releases. Line is open-drain.
  DDRD |= (1 << DHT_BIT);
  PORTD &= ~(1 << DHT_BIT);
  delay(2);
  DDRD &= ~(1 << DHT_BIT);
  delayMicroseconds(10);

  //Sensor will do 80us low, followed by 80us high. Wait method senses timeout and returns false.
  if (wait(true) == false){
    return false;
  }else{
    if (wait(false) == false){
      return false;
    }else{
      if (wait(true) == false){
        return false;
      }
    }
  }

  //Sends 40 bits. Sequence is 50us low, followed by either: ~27us High (0) or ~70us High (1) MSB first.
  for (int i=0; i<40; i++){
    if (wait(false) == false){
      return false;
    }
    uint32_t start = micros();
    if (wait(true) == false){
      return false;
    }
    uint32_t end = micros();
    uint32_t difference = end - start;
    
    //Shift bytes one to the left.
    data[i/8] <<= 1;
    if (difference >= 48){
      data[i/8] |= 1;
    }
  }

  //checksum
  if ((uint8_t) (data[0] + data[1] + data[2] + data[3]) != data[4]){
    return false;
  }
  return true;
}


#define SCL_BIT 2
#define SDA_BIT 3

//Sets pin mode to Output. PORTD register will be 0, meaning 0 is driven
static inline void sclLow()     { DDRD |=  (1 << SCL_BIT); }

//Sets pin mode to Input. PORTD register will be 0, meaning no internal pull up. Line is released
static inline void sclRelease() { DDRD &= ~(1 << SCL_BIT); }

//Sets pin mode to Output. PORTD register will be 0, meaning 0 is driven
static inline void sdaLow()     { DDRD |=  (1 << SDA_BIT); }

//Sets pin mode to Input. PORTD register will be 0, meaning no internal pull up. Line is released
static inline void sdaRelease() { DDRD &= ~(1 << SDA_BIT); }

//PIND holds data for current voltage of the pin. 0 is LOW, 1 is HIGH
static inline bool sclRead() { return PIND & (1 << SCL_BIT); }
static inline bool sdaRead() { return PIND & (1 << SDA_BIT); }



//Variable declarations:
volatile uint8_t SCL_FallingCount = 0;
volatile uint8_t SCL_RisingCount = 0;

volatile uint8_t myAddress[] = {1, 0, 0, 0, 0, 0, 0};
volatile uint8_t address_index = 0;
volatile bool acknowledgment = true;

volatile bool started = false;
volatile bool readingAddress = false;
volatile bool sendingTemperature = false;
volatile bool sendingTemperature2 = false;
volatile bool sendingHumidity = false;
volatile bool sendingHumidity2 = false;
volatile uint8_t temp_index = 15;
volatile uint8_t hum_index = 15;
uint8_t sensorArray[5];
volatile uint16_t temperature;
volatile uint16_t humidity;
volatile uint16_t txTemperature;
volatile uint16_t txHumidity;

void setup() {
  //Change the PORTD to 0. In output mode, will mean pin is driven low. In input mode, will mean no internal pull up resistor
  PORTD &= ~((1 << SCL_BIT) | (1 << SDA_BIT));

  //Release SDA and SCL
  sdaRelease();
  sclRelease();

  //Setup interrupt code:
  //cli() will turn off all interrupts while configuring interrupts 
  cli();
  //Set Interrupt to activate on rising and falling edges for both D2, D3. Two pins per bit.
  EICRA = 0b00000101;
  //Turn on the specific interrupts
  EIMSK = 0b00000011;
  //Clear old flags
  EIFR = ((1 << 0) | (1 << 1));
  //sei() will turn back on all interrupts.
  sei();
  
}

void loop() {
  
  // put your main code here, to run repeatedly:
  if (sensorTransfer(sensorArray) == true){

    uint16_t h = (sensorArray[0] << 8);
    h |= sensorArray[1];

    //First bit is sign
    uint16_t t = (sensorArray[2] << 8);
    t |= sensorArray[3];

    cli();
    humidity = h;
    temperature = t;
    sei();
  }
  

  delay(2000);
}

//SCL changed
ISR(INT0_vect) 
{
  //If transaction has started
  if (started == true){

    //If SCL changed from LOW to HIGH
    if (sclRead()){
      SCL_RisingCount++;

        //Read each bit of the address
        if (readingAddress == true && SCL_RisingCount <= 7){
          if (sdaRead() != myAddress[address_index]){
            acknowledgment = false;
          }
          address_index++;
        //If r/w bit is read, set acknowledgment to false
        }else if (readingAddress == true && SCL_RisingCount == 8){
          if (sdaRead() == 0){
            acknowledgment = false;
          }
        }
        //Receive master acknowledgment
        else if (SCL_RisingCount == 18){
          if (sdaRead()){
            started = false;
          }
        }

        else if (SCL_RisingCount == 27){
          if (sdaRead()){
            started = false;
          }
        }

        else if (SCL_RisingCount == 36){
          if (sdaRead()){
            started = false;
          }
        }

        else if (SCL_RisingCount == 45){
          if (sdaRead()){
            started = false;
          }
        }
          
    }

    //If SCL changed from HIGH to LOW
    else{
      sclLow();
      SCL_FallingCount++;

      //Send address acknowledgment and change state from receivingAddress to sending temperature
      if ((readingAddress == true) && (SCL_FallingCount == 9)){
        if (acknowledgment == true){
          sdaLow();
          sendingTemperature = true;
        }else{
          sdaRelease();
          started = false;
        }
        readingAddress = false;
      }
      //If Arduino is sending temperature. After sending byte, it will release SDA to let master ACK/NACK
      else if ((sendingTemperature == true) && (SCL_FallingCount <= 17)){
        //Send temperature
        if ((txTemperature >> temp_index) & 1){
          sdaRelease();
        }else{
          sdaLow();
        }
        temp_index--;
      }else if ((sendingTemperature == true) && (SCL_FallingCount == 18)){
        sendingTemperature = false;
        sendingTemperature2 = true;
        sdaRelease();
      }

      //Sending second byte of temperature
      else if ((sendingTemperature2 == true) && (SCL_FallingCount <= 26)){
        if ((txTemperature >> temp_index) & 1){
          sdaRelease();
        }else{
          sdaLow();
        }
        temp_index--;
      }else if ((sendingTemperature2 == true) && SCL_FallingCount == 27){
        sendingTemperature2 = false;
        sendingHumidity = true;
        sdaRelease();
      }

      //If Arduino sending humidity. After sending byte, it will release SDA to let master ACK/NACK
      else if ((sendingHumidity == true) && (SCL_FallingCount <= 35)){
        //Send humidity
        if ((txHumidity >> hum_index) & 1){
          sdaRelease();
        }else{
          sdaLow();
        }
        hum_index--;
      }else if ((sendingHumidity == true) && (SCL_FallingCount == 36)){
        sendingHumidity = false;
        sendingHumidity2 = true;
        sdaRelease();
      }

      //Sending second byte of humidity
      else if ((sendingHumidity2 == true) && (SCL_FallingCount <= 44)){
        //Send humidity
        if ((txHumidity >> hum_index) & 1){
          sdaRelease();
        }else{
          sdaLow();
        }
        hum_index--;
      }else if ((sendingHumidity2 == true) && (SCL_FallingCount == 45)){
        sendingHumidity2 = false;
        sdaRelease();
      }


      //Allow pull-up to rise and change SDA.
      delayMicroseconds(2);
      //Clears SDA flages made when SCL was LOW. 
      EIFR = (1 << 1);
      sclRelease();
    }
  }
}


//SDA changed
ISR(INT1_vect)
{
  //If SDA is HIGH. In the event that SDA changed to HIGH
  if (sdaRead()){

    //Stop condition - SDA went HIGH when SCL was HIGH
    if (sclRead()){
      started = false;
      readingAddress = false;
      address_index = 0;
      sendingTemperature = false;
      sendingTemperature2 = false;
      sendingHumidity = false;
      sendingHumidity2 = false;
      acknowledgment = true;
      temp_index = 15;
      hum_index = 15;

    }
    
  }
  //If SDA is LOW. In the event that SDA changed to LOW
  else{

    //Start condition - SDA went LOW when SCL was HIGH
    if (sclRead()){
      txTemperature = temperature;
      txHumidity = humidity;

      started = true;
      readingAddress = true;
      address_index = 0;
      sendingTemperature = false;
      sendingTemperature2 = false;
      sendingHumidity = false;
      sendingHumidity2 = false;
      acknowledgment = true;
      temp_index = 15;
      hum_index = 15;

      SCL_FallingCount = 0;
      SCL_RisingCount = 0;
    }
  }
}













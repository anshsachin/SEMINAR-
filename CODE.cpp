#include <WiFi.h>
#include "ThingSpeak.h"

#include <Wire.h>

uint32_t tsLastReport = 0;
 #include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27,16,2); 




const char* ssid = "abcd";   // your network SSID (name) 
const char* password ="123456789a";   // your network password

WiFiClient  client;

unsigned long myChannelNumber = 1;
const char * myWriteAPIKey = "CW889E1TSA85201L";

// Timer variables
unsigned long lastTime = 0;
unsigned long timerDelay = 20000;



#include <Wire.h> 
#include <OneWire.h>
#include <DallasTemperature.h>
#define TdsSensorPin A0
#define VREF 2.048      // analog reference voltage(Volt) of the ADC
#define SCOUNT  30           // sum of sample point
int analogBuffer[SCOUNT];    // store the analog value in the array, read from ADC
int analogBufferTemp[SCOUNT];
int analogBufferIndex = 0,copyIndex = 0;
float averageVoltage = 0,tdsValue = 0,temperature = 25;
#define ONE_WIRE_BUS 4 
OneWire oneWire(ONE_WIRE_BUS);

// Pass our oneWire reference to Dallas Temperature sensor 
DallasTemperature sensors(&oneWire);
int sensorPin = 34;
float volt;
float ntu;
// float
void setup()
{

    Serial.begin(115200);
    pinMode(TdsSensorPin,INPUT);
     ThingSpeak.begin(client); 
     lcd.init();
  lcd.clear();         
  lcd.backlight();
}

void loop()
{tdss();
   sensors.requestTemperatures();
   volt = 0;
    for(int i=0; i<800; i++)
    {
        volt += ((float)analogRead(sensorPin)/1023)*5;
    }
    volt = volt/800;
    volt = round_to_dp(volt,2);
    if(volt < 2.5){
      ntu = 3000;
    }else{
      ntu = -1120.4*(volt)+5742.3*volt-4353.8; 
    }
    
  Serial.print("TEMP:");
  
  //Move cursor to character 2 on line 1
   Serial.println(sensors.getTempCByIndex(0));
 
  lcd.setCursor(0,0);   //Set cursor to character 2 on line 0
  lcd.print("tds: ");
  lcd.setCursor(5,0);   //Move cursor to character 2 on line 1
  lcd.print(tdsValue);
  lcd.setCursor(0,1);   //Set cursor to character 2 on line 0
  lcd.print("ntu: ");
  lcd.setCursor(5,1);   //Move cursor to character 2 on line 1
  lcd.print(ntu);
  Serial.print(ntu);
    Serial.println(" NTU");
    delay(10);

if ((millis() - lastTime) > timerDelay) {
    
    // Connect or reconnect to WiFi
    if(WiFi.status() != WL_CONNECTED){
      Serial.print("Attempting to connect");
      while(WiFi.status() != WL_CONNECTED){
        WiFi.begin(ssid, password); 
        delay(5000);     
      } 
      Serial.println("\nConnected.");
    }
  // Make sure to call update as fast as possible

     tdss();
       ThingSpeak.setField(1,tdsValue);
        ThingSpeak.setField(2,ntu);
         ThingSpeak.setField(3,sensors.getTempCByIndex(0));
     
  
int x = ThingSpeak.writeFields(myChannelNumber, myWriteAPIKey);
  if(x == 200){
    Serial.println("Channel update successful.");
  }
  else{
    Serial.println("Problem updating channel. HTTP error code " + String(x));
  }
   
    lastTime = millis();
     
  
  }
    
}
void tdss()
{
   static unsigned long analogSampleTimepoint = millis();
   if(millis()-analogSampleTimepoint > 40U)     //every 40 milliseconds,read the analog value from the ADC
   {
     analogSampleTimepoint = millis();
     analogBuffer[analogBufferIndex] = analogRead(TdsSensorPin);    //read the analog value and store into the buffer
     analogBufferIndex++;
     if(analogBufferIndex == SCOUNT)
         analogBufferIndex = 0;
   }
   static unsigned long printTimepoint = millis();
   if(millis()-printTimepoint > 800U)
   {
      printTimepoint = millis();
      for(copyIndex=0;copyIndex<SCOUNT;copyIndex++)
        analogBufferTemp[copyIndex]= analogBuffer[copyIndex];
      averageVoltage = getMedianNum(analogBufferTemp,SCOUNT) * (float)VREF / 1024.0; // read the analog value more stable by the median filtering algorithm, and convert to voltage value
      float compensationCoefficient=1.0+0.02*(temperature-25.0);    //temperature compensation formula: fFinalResult(25^C) = fFinalResult(current)/(1.0+0.02*(fTP-25.0));
      float compensationVolatge=averageVoltage/compensationCoefficient;  //temperature compensation
      tdsValue=(133.42*compensationVolatge*compensationVolatge*compensationVolatge - 255.86*compensationVolatge*compensationVolatge + 857.39*compensationVolatge)*0.5; //convert voltage value to tds value
      //Serial.print("voltage:");
      //Serial.print(averageVoltage,2);
      //Serial.print("V   ");
      Serial.print("TDS Value:");
      Serial.print(tdsValue,0);
      Serial.println("ppm");

  delay(500);
  
   }
}
int getMedianNum(int bArray[], int iFilterLen)
{
      int bTab[iFilterLen];
      for (byte i = 0; i<iFilterLen; i++)
      bTab[i] = bArray[i];
      int i, j, bTemp;
      for (j = 0; j < iFilterLen - 1; j++)
      {
      for (i = 0; i < iFilterLen - j - 1; i++)
          {
        if (bTab[i] > bTab[i++ + 1 ])
            {
        bTemp = bTab[i];
            bTab[i] = bTab[i++ +1];
        bTab[i+1] = bTemp;
         }
      }
      }
      if ((iFilterLen & 1) > 0)
    bTemp = bTab[(iFilterLen - 1) / 2];
      else
    bTemp = (bTab[iFilterLen / 2] + bTab[iFilterLen / 2 - 1]) / 2;
      return bTemp;
}
float round_to_dp( float in_value, int decimal_place )
{
  float multiplier = powf( 10.0f, decimal_place );
  in_value = roundf( in_value * multiplier ) / multiplier;
  return in_value;
}

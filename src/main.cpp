#include <Arduino.h>
#include <FS.h>
#include <SD.h>
#include <SPI.h>

#include <MFRC522.h>

#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BMP280.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_GFX.h>

#include <ArduinoJson.h>
//#include <WiFi.h>
//#include <WebServer.h>

//const char* ssid ="iotPBL2026"
//const char* password ="DaswonEET2026"

//WebServer sever(80);



#define RFID_SS 5
#define RFID_RST 27

MFRC522 rfid(RFID_SS, RFID_RST);

Adafruit_BMP280 bmp;
float temperature;
float averageTemperature = 0.0;

unsigned long lastTempTime = 0;
const unsigned long TEMP_INTERVAL = 2000;
int sampleIndex = 0;
const int NUM_SAMPLES = 10;
float samples[NUM_SAMPLES];

String authorizedUIDs[]={"C0CBA45F"};
int numAuthorized = 1;

#define GREEN_LED 25
#define RED_LED 32

String lastUID = "";
int uidCount =0;

String roomState;

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

#define OLED_MOSI 13
#define OLED_CLK 14
#define OLED_DC 17
#define OLED_CS 15
#define OLED_RESET 16

Adafruit_SSD1306 display (
SCREEN_WIDTH,
SCREEN_HEIGHT,
OLED_MOSI,
OLED_CLK,
OLED_DC,
OLED_RESET,
OLED_CS

);

#define POT_PIN 34
#define FAN_LED_PIN 26

const int PWM_FREQ = 5000;
const int PWM_RES = 8;
unsigned long lastFanTime = 0;
const unsigned long FAN_INTERVAL = 100;

#define BUTTON_B 33
#define SD_CS 4

#define BUZZER_PIN 12

volatile bool buttonFlag = false;
volatile unsigned long lastinterrupt = 0;
int pressCount = 0;

int fanSpeed;

String getUID () {
    String uid = "";
   for (byte i = 0; i < rfid.uid.size; i++)
    {
        if (rfid.uid.uidByte[i] < 0x10)
         {
    
            uid = uid + "0";
         }
 uid = uid + String(rfid.uid.uidByte[i], HEX);
      if (i < rfid.uid.size - 1)
        {
            uid = uid + "";
          }
    }
    uid.toUpperCase();
    return uid;
    }

bool isAuthorized(String uid)
{
    for(int i=0; i < numAuthorized; i++)
    {
        if(uid == authorizedUIDs[i])
        {
            uidCount++;
            return true;
        }
    }
    
    return false;
}


void allIndicatorsOff()
{
    digitalWrite(GREEN_LED,LOW);
    digitalWrite(RED_LED,LOW);
    digitalWrite(BUZZER_PIN,LOW);
    
}

void onAccessGranted()
{
Serial.println("ACCESS GRANTED:AUTHORIZED CARD");
roomState = "OCCUPIED";
allIndicatorsOff();
digitalWrite(GREEN_LED, HIGH);
if (uidCount == 1)
    {
LogEvent("check-in");
        }
     
}

void onAccessDenied()
{
Serial.println("ACCESS DENIED:UNAUTHORIZED CARD");
 
digitalWrite(BUZZER_PIN,HIGH);
delay(500);
digitalWrite(BUZZER_PIN,LOW);
    
for (int i = 0; i < 4; i++)
{
digitalWrite(RED_LED,HIGH);
delay(1000);
digitalWrite(RED_LED,LOW);
delay(1000);
    }
    
}

void onCardScanned(String uid)
{
 
    
   lastUID = uid;
    
    Serial.print("Card uid:");
    Serial.println(uid);
   
    
    if(isAuthorized(uid) == true)
   {
     
        onAccessGranted();
        
               
       }
    
      else
       {
        onAccessDenied();
            
       }
   
}

void secondScan() {
    if (uidCount == 2)
    { 
            
        roomState = "FREE";
        digitalWrite(GREEN_LED,LOW);
        uidCount=0;
        LogEvent("check-out");  
    }
}

void freeOrOcc ()
{
    if (roomState == "OCCUPIED")
    {
        Serial.print("ROOM IS:");
        Serial.print(roomState);
        Serial.print(",COME BACK LATER");
    }
    
    else {
        Serial.print("ROOM IS:");
        Serial.print(roomState);
        Serial.print(",TAP A CARD");
    }
}

void takeSamples() {
    temperature = bmp.readTemperature();
    samples[sampleIndex] = temperature;
    sampleIndex++;
    if (sampleIndex >= NUM_SAMPLES)
    {
        sampleIndex = 0;
    }
}

void printSamples() {
    
    for(int i = 0; i < NUM_SAMPLES; i++)
    {
        Serial.print("sample[");
        Serial.print(i);
        Serial.print("]=");
        Serial.println(samples[i]);      
    }
}

float getAverageTemperature() {
    float sum = 0;
    for (int i = 0; i < NUM_SAMPLES; i++)
    {
        sum = sum + samples[i];
    }
    return sum / NUM_SAMPLES;
}

void onButtonPressed() {
    pressCount++;
    Serial.print("Button pressed(interrupt). Count=");
    Serial.print(pressCount);
     }
    
  void IRAM_ATTR buttonB_ISR()
    {
        if(millis() - lastinterrupt > 200)
    {
        lastinterrupt = millis();
        buttonFlag = true;
    }
    
    }

void helpWanted()
{
    Serial.println("Scan your card on the MFRC255 to gain access to open the door");
    Serial.println("Scan Your card again, when leaving");
    Serial.println("If you need help with anything else, please wait patiently for a  staff member to come to your aid");
    
    digitalWrite(BUZZER_PIN,HIGH);
    delay(500);
    digitalWrite(BUZZER_PIN,LOW);
}

byte setByte() {
    byte value = 0;
    bool roomStatus;
    bool roomTemp;

if(roomState == "OCCUPIED")
{
    roomStatus = HIGH;
}

else 
{
    roomStatus = LOW;
    
}
   if(averageTemperature > 19)
    {
        roomTemp = HIGH;
        
    }
    
    else{
        roomTemp = LOW;
    }
     value |= (roomStatus) << 0;
     value |= (roomTemp) << 1;
     value |= !digitalRead(BUTTON_B) << 2;
    return value;
 }

void printBinary3(byte value)
{
    for(int i= 2; i>= 0; i--)
    {
        Serial.println((value >> i)& 1);
    }
}

void LogEvent(String eventName) {
    
    File dataFile = SD.open("/datalog.csv",FILE_APPEND);
    
    if(dataFile) {
        dataFile.print(millis() /1000);
        dataFile.print(",");
        dataFile.println(eventName);
        dataFile.close();
        Serial.println("Logged" + eventName);
    }
    
    else {
        Serial.println("ERROR opening datalog.csv");
    }
}


void sendReport(String roomState, int averageTemperature, int fanSpeed, byte value)
{
    JsonDocument report;
    report["device"] = "esp32-PBL";
    report["room"] = roomState;
    report["average_temp"] =averageTemperature;
    report["fan_level"] = fanSpeed;
    report["status_byte"] = value;

    //String JsonString;
    serializeJsonPretty(report,Serial);
    //server.send(200,"application/Json",JsonString);
    Serial.println();
}
 
//void handleRoot() {
   // server.send(200,"text/html",index_html);

//}

void setup() {
    Serial.begin(115200);
    SPI.begin(18,19,23,SD_CS);
    rfid.PCD_Init();
   // WiFi.softAP(ssid,password);
    //server.on("/",handleRoot);
    //server.on("/report",handleReport);
    //server.begin();
    

    byte version = rfid.PCD_ReadRegister(rfid.VersionReg);

    if (version == 0x00 || version == 0xFF) {

        Serial.print("rfid failed");

    }
    else {
        Serial.println("rfid initalized");
        Serial.println(version, HEX);
    }
    
    if (!SD.begin(SD_CS,SPI,1000000))
    {
        Serial.println("Card failed, or not present");
    }
    
    else {
        Serial.println("SD Card Initialized");
    }
    
    display.begin(SSD1306_SWITCHCAPVCC);      
    rfid.PCD_DumpVersionToSerial();
    Wire.begin();
    
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.display();
    
    if (bmp.begin(0x76)) {
       Serial.println("BMP280 found at 0x76");
    }
    
    else if (bmp.begin(0x77)) {
        Serial.println("BMP280 found at 0x77");
   }
    
    else {
        Serial.println("BMP28O not found");
    }
   
    roomState = "FREE";
    
    pinMode(BUTTON_B, INPUT_PULLUP);
    pinMode(POT_PIN,INPUT);
    
    pinMode(GREEN_LED,OUTPUT);
    pinMode(RED_LED,OUTPUT);
    pinMode(BUZZER_PIN,OUTPUT);
    
    
    analogReadResolution(12);
    analogSetAttenuation(ADC_11db);
    ledcAttach(FAN_LED_PIN, PWM_FREQ, PWM_RES);
    
 
    
    attachInterrupt(digitalPinToInterrupt(BUTTON_B),buttonB_ISR,FALLING);
    
    
    File dataFile = SD.open("/datalog.csv",FILE_WRITE);
    
    if(dataFile) {
        
        dataFile.println("Time(s),Event");
        dataFile.close();
        Serial.println("CSV header has been written to the SD card.");
        
    }
    
    else {
        Serial.println("Error opening datalog.csv");
    }
    
}

void loop() {
    freeOrOcc();
    
    if (rfid.PICC_IsNewCardPresent() == true && rfid.PICC_ReadCardSerial() == true)
    {
     
        String uid = getUID();
        onCardScanned(uid);
        rfid.PICC_HaltA();
        rfid.PCD_StopCrypto1();
        
            
    }
  
    secondScan();
    
   unsigned long currentMillis = millis();
    
    if (currentMillis - lastTempTime >= TEMP_INTERVAL)
    {
        lastTempTime = currentMillis;
        takeSamples();
        Serial.print("Temperature:");
        Serial.print(temperature);
        Serial.println("C");
        
        printSamples();
        
        Serial.print("Average Temperature:");
        Serial.print(getAverageTemperature());
Serial.print("C");
        
        averageTemperature = getAverageTemperature();
        
   }
    
      display.clearDisplay();
      display.setCursor(0,0);
      display.println("Average Temp:");
      display.print(averageTemperature);
      display.println("C");
      display.println("Room Status:");
      display.print(roomState);
      display.display();
        
    
    
    if(buttonFlag == true)
    {
        buttonFlag = false;
        helpWanted();
        LogEvent("Help Requested");
   }
    
    if (currentMillis - lastFanTime >= FAN_INTERVAL)
    {
      lastFanTime = currentMillis;
      int potValue = analogRead(POT_PIN);
      int setPoint = map(potValue,0,4095,18,30);
        fanSpeed = 0;
        
       if(roomState == "OCCUPIED" && averageTemperature > setPoint ) {
           float diff = averageTemperature - setPoint;
            fanSpeed = (int)(diff * 51);
            fanSpeed = constrain(fanSpeed,0,255);
            
        }
        
       else {
           fanSpeed = 0;
            }
           ledcWrite(FAN_LED_PIN,fanSpeed);

           
    Serial.print("SetPoint: ");
    Serial.print(setPoint);
    Serial.print(" C, Fan Speed: ");
    Serial.println(fanSpeed);
       
  }
    
   byte value = setByte();
   byte result = value&0b100;
   Serial.println("byte value");
   printBinary3(value);
   Serial.println("Result value");
   printBinary3(result);
   delay(2000); 

   sendReport(roomState,averageTemperature,fanSpeed,value);
   //server.handleClient();
    
}

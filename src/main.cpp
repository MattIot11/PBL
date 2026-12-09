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
const unsigned long TEMP_INTERVAL = 2000; //Interval for temperature readings
int sampleIndex = 0; //Starts at 0
const int NUM_SAMPLES = 10; //Number of samples
float samples[NUM_SAMPLES];

String authorizedUIDs[]={"C0CBA45F"}; //authorized card uid 
int numAuthorized = 1;//number of authorized cards

#define GREEN_LED 25
#define RED_LED 32

String lastUID = "";
int uidCount =0; //needed for second scan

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

const int PWM_FREQ = 5000; //so led doesn't flicker 
const int PWM_RES = 8; //8 bit resolution
unsigned long lastFanTime = 0;
const unsigned long FAN_INTERVAL = 100;

#define BUTTON_B 33
#define SD_CS 4

#define BUZZER_PIN 12

volatile bool buttonFlag = false; //needed for interrupt
volatile unsigned long lastinterrupt = 0;
int pressCount = 0;

int fanSpeed;

String getUID () { //Function to convert the uid into a readable format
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

bool isAuthorized(String uid) //Function to take care of authorized cards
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


void allIndicatorsOff() //Turns everything off
{
    digitalWrite(GREEN_LED,LOW);
    digitalWrite(RED_LED,LOW);
    digitalWrite(BUZZER_PIN,LOW);
    
}

void onAccessGranted() //Function to take care of what happens when a card is authorized
{
Serial.println("ACCESS GRANTED:AUTHORIZED CARD");
roomState = "OCCUPIED";
allIndicatorsOff();
digitalWrite(GREEN_LED, HIGH);
if (uidCount == 1)
    {
LogEvent("check-in"); //Shows on the SD card
        }
     
}

void onAccessDenied() //For unauthorized cards
{
Serial.println("ACCESS DENIED:UNAUTHORIZED CARD");
 
digitalWrite(BUZZER_PIN,HIGH);
delay(500);
digitalWrite(BUZZER_PIN,LOW);
    
for (int i = 0; i < 4; i++) //To make red LED flash
{
digitalWrite(RED_LED,HIGH);
delay(1000);
digitalWrite(RED_LED,LOW);
delay(1000);
    }
    
}

void onCardScanned(String uid) //What gets executed when a card is authorized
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

void secondScan() { //For second authorized card
    if (uidCount == 2)
    { 
            
        roomState = "FREE";
        digitalWrite(GREEN_LED,LOW);
        uidCount=0;
        LogEvent("check-out");  
    }
}

void freeOrOcc () //print statements 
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

void takeSamples() { //to read temperature
    temperature = bmp.readTemperature();
    samples[sampleIndex] = temperature;
    sampleIndex++; //increments the sample index
    if (sampleIndex >= NUM_SAMPLES)
    {
        sampleIndex = 0;
    }
}

void printSamples() { //to print all the samples reading all the temperatures on the serial monitor 
    
    for(int i = 0; i < NUM_SAMPLES; i++)
    {
        Serial.print("sample[");
        Serial.print(i);
        Serial.print("]=");
        Serial.println(samples[i]);      
    }
}

float getAverageTemperature() { //To calculate the average temperature
    float sum = 0;
    for (int i = 0; i < NUM_SAMPLES; i++)
    {
        sum = sum + samples[i];
    }
    return sum / NUM_SAMPLES;
}

void onButtonPressed() { //for the help button to interrupt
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

void helpWanted() //help messages displayed on the serial monitor and buzzer alert
{
    Serial.println("Scan your card on the MFRC255 to gain access to open the door");
    Serial.println("Scan Your card again, when leaving");
    Serial.println("If you need help with anything else, please wait patiently for a  staff member to come to your aid");
    
    digitalWrite(BUZZER_PIN,HIGH);
    delay(500);
    digitalWrite(BUZZER_PIN,LOW);
}

byte setByte() { //using masking and shifting to set a certain value as a bit in the status byte
    byte value = 0;
    bool roomStatus;
    bool roomTemp;

if(roomState == "OCCUPIED") // if statements saying when a bit is high or low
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

void printBinary3(byte value) // function to get the status byte to be printed as a 3 but binary value
{
    for(int i= 2; i>= 0; i--)
    {
        Serial.println((value >> i)& 1);
    }
}

void LogEvent(String eventName) { // SD card function which keeps track of all events
    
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

// JSON funcion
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
    SPI.begin(18,19,23,SD_CS); // SD card initialization
    rfid.PCD_Init();
   // WiFi.softAP(ssid,password);
    //server.on("/",handleRoot);
    //server.on("/report",handleReport);
    //server.begin();
    

    byte version = rfid.PCD_ReadRegister(rfid.VersionReg);

//check if the RFID is present and detected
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
    
//OLED code
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.display();
    
//test to see if the bmp is found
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
    
    
// Fan code needed
    analogReadResolution(12);
    analogSetAttenuation(ADC_11db);
    ledcAttach(FAN_LED_PIN, PWM_FREQ, PWM_RES);
    
 
//code needed to make the button be used as an interrupt
    attachInterrupt(digitalPinToInterrupt(BUTTON_B),buttonB_ISR,FALLING);
    
    
    File dataFile = SD.open("/datalog.csv",FILE_WRITE); //opening the datafile
    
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
    
    if (rfid.PICC_IsNewCardPresent() == true && rfid.PICC_ReadCardSerial() == true) //check if a new card is present 
    {
     
        String uid = getUID();
        onCardScanned(uid);
        rfid.PICC_HaltA();
        rfid.PCD_StopCrypto1();
        
            
    }
  
    secondScan();
    
   unsigned long currentMillis = millis();
    
    if (currentMillis - lastTempTime >= TEMP_INTERVAL)  // timing for the samples to be printed 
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
      int potValue = analogRead(POT_PIN); //reading the potentiometer
      int setPoint = map(potValue,0,4095,18,30);
        fanSpeed = 0; // changing the range of values for the pot
        
       if(roomState == "OCCUPIED" && averageTemperature > setPoint ) { //turn on fan only when temp is too hot and room is occupied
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
    
//calling setByte and masking the byte value to check if it can be manipulated
   byte value = setByte();
   byte result = value&0b100;
   Serial.println("byte value");
   printBinary3(value);
   Serial.println("Result value");
   printBinary3(result);
   delay(2000); 

//Sending everything in the JSON report  sendReport(roomState,averageTemperature,fanSpeed,value);
   //server.handleClient();
    
}

//Part 1 Libraries
#include <Arduino.h> //Commented code = Georges part
#include <SPI.h>
#include <MFRC522.h>

//Part 2 Libraries
//#include <Wire.h>
//#include <Adafruit_Sensor.h>
//#include <Adafruit_BMP280.h>
//#include <Adafruit_GFX.h>
//#include <Adafruit_SSD1306.h>

//Part 6 Libraries
//#include <WiFi.h>
//#include <WebServer.h>
#include <ArduinoJson.h>

//Part 1 global Variables
#define RFID_SS 5
#define RFID_RST 22

MFRC522 rfid(RFID_SS,RFID_RST);

String authorizedUIDs[] = {"C0 CB A4 5F"}; //Authourized UID
int numAuthorized = 1; //Number of authourized UIDs

#define GREEN_LED 25
#define RED_LED 26

unsigned long indicatorStart = 0;
unsigned long indicatorTime = 0;
bool indicatorOn = false;

String lastUID = "";
unsigned long lastScanTime = 0;

String roomState; //Occupied or free
#define BUTTON_A 32

//Part 2 global variables
//Adafruit_BMP280;
//float temperature;
//#define SCREEN_WIDTH 128
//#define SCREEN_HEIGHT 64

//#define OLED_MOSI 11 //These pins are set directly from lab 6, it may be changed.
//#define OLED_CLK 13
//#define OLED_DC 9
//#define OLED_CS 10
//#define OLED_RESET 8

//Part 4 global variables
#define BUTTON_B 33
volatile bool buttonFlag = false;
volatile unsigned long lastinterrupt = 0;
int pressCount = 0;

float temperature;

//Part 6 global variables
//WebServer server(80);
float averageTemperature = 0.0;
int fanSpeed =0;

//Part 1 Functions
String getUID() //Needed to convert binary value into a UID; does not need to be changed
{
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
      uid = uid + " ";
    }
  }
  uid.toUpperCase();
  return uid;
}

bool isAuthorized(String uid) //Needed
{
  for (int i = 0; i < numAuthorized; i++)
  {
    if (uid == authorizedUIDs[i])
    {
      return true;
    }
  }
  return false;
}

void startIndicatorTimer(unsigned long duration)
{
  indicatorStart = millis();
  indicatorTime = duration;
  indicatorOn = true;
}

void allIndicatorsOff() //Needed
{
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, LOW);
}

void onAccessGranted() //Needed for authorized cards & to inidcated room is occupied
{
  Serial.println("ACCESS GRANTED:AUTHORIZED CARD");
  Serial.println("ROOM IS:");
  roomState = "OCCUPIED";
  Serial.println(roomState);
  allIndicatorsOff();
  digitalWrite(GREEN_LED, HIGH);
}

void onAccessDenied() //Needed for unathourized cards
{
  Serial.println("ACCESS DENIED:UNAUTHORIZED CARD");
  allIndicatorsOff();
  for(int i = 0; i < 4; i++)
  {
    digitalWrite(RED_LED, HIGH);
    delay(1000);
    digitalWrite(RED_LED, LOW);
    delay(1000);
  }
} 

void onTimerExpired()
{
  allIndicatorsOff();
  indicatorOn = false;
}

void onCardScanned(String uid)
{
  lastUID = uid;
  lastScanTime = millis();

  Serial.print("Card UID: ");
  Serial.println(uid);

  if (isAuthorized(uid) == true)
  {
    onAccessGranted();
  }
  else
  {
    onAccessDenied();
  }
}
void leavingRoom() 
{
  if(digitalRead(BUTTON_A) == LOW) {
    Serial.print("ROOM IS:");
    roomState = "FREE";
    Serial.print(roomState);
    Serial.print(",TAP A CARD");
    digitalWrite(GREEN_LED,LOW);
  }
}

//Part 4 functions
void onButtonPressed() {
pressCount++;
Serial.print("Button pressed(interrupt). count = ");
Serial.print(pressCount);
}

void IRAM_ATTR buttonB_ISR() {
if (millis() - lastinterrupt > 200)
 {
   lastinterrupt = millis();
   buttonFlag = true;
 }
}

void helpWanted() {
Serial.println("Scan your card on the MFRC255");
Serial.println("When you want to leave, Push BUTTON_A");
}

byte setByte()
{
  byte value = 0;
  bool roomStatus;
  bool roomTemp;
if (roomState == "OCCUPIED")
 {
     roomStatus = HIGH;
 }
else 
{
  roomStatus = LOW;
}
if(temperature > 20) 
{
  roomTemp == HIGH;
}
else {
roomTemp == LOW;
}

value |= (roomStatus) << 0;
value |= (roomTemp) << 1;
value |= !digitalRead(BUTTON_B) << 2;
return value;
}

void printBinary3(byte value)
{
  for(int i=2; i>=0; i--)
  {
    Serial.println((value>>i)&1);
  }
}

//Part 6 functions 
void sendReport(String roomState,float averageTemperature, int fanSpeed,byte value)
{

JsonDocument report;
report["device"] = "esp32-PBL";
report["room"] = roomState;
report["average_temp"] = averageTemperature;
report["fan_level"] = fanSpeed;
report["status_byte"] = value;

serializeJsonPretty(report,Serial);
Serial.println();
}

void setup(){

//Part 1 Setup() code
  Serial.begin(115200);

  // RFID code
  SPI.begin();
  rfid.PCD_Init();
  delay(10);
  rfid.PCD_DumpVersionToSerial();
  Serial.println("ROOM IS:");
  roomState = "FREE";
  Serial.print(roomState);
  Serial.println(",TAP A CARD");

  pinMode(BUTTON_A,INPUT_PULLUP);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);

  //Part 2 Setup() code
  //Wire.begin();
  //Serial.println("I2C Started");
  //Serial.println("Program Started");

 // if (bmp.begin(0x76)) {
   // Serial.println("BMP280 Found at 0x76");
 // }
  //else if (bmp.begin(0x77))
 // {
  //  Serial.println("BMP280 Found at 0x77");
 // }
 // else {
  //  Serial.println("BMP280 Not Found");
  //}

//Part 4 Setup() code
pinMode(BUTTON_B,INPUT_PULLUP);
attachInterrupt(digitalPinToInterrupt(BUTTON_B),buttonB_ISR,FALLING);

  //Part 6 Setup() code
  //server.begin();
  //Serial.println("Web Server Started");
}

void loop(){
  //Part 1 loop() code
  //Card Detection

if (rfid.PICC_IsNewCardPresent() == true && rfid.PICC_ReadCardSerial() == true)
{
  String uid = getUID();
  onCardScanned(uid);
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
}
leavingRoom();

//Timer
if (indicatorOn == true && millis() - indicatorStart >= indicatorTime)
{
  onTimerExpired();
}


  //Part 2 loop() code
 // temperature = bmp.readTemperature();
 // Serial.print("Temperature: ");
 // Serial.print(temperature);
 // Serial.println(" C");

//Part 4 loop() code
if(buttonFlag == true)
{
  buttonFlag = false;
  helpWanted();
}
byte value = setByte();
byte result = value &0b100;
Serial.println("byte value");
printBinary3(value);
Serial.println("\nResult value");
printBinary3(result);
delay(800);

//Part 6 loop() code
sendReport(roomState,averageTemperature,fanSpeed,value);



}

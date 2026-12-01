#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BMP280.h>
#include <SPI.h>
#include <SD.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

//global variables
Adafruit_BMP280 bmp;
float temperature;
float averageTemperature = 0.0;

unsigned long lastTempTime = 0;
const unsigned long TEMP_INTERVAL = 2000; // Interval for temperature readings in milliseconds
int sampleIndex = 0; // starts at 0, will be used to keep track of which sample slot to write to in the samples array
const int NUM_SAMPLES = 10; // Number of samples to average for temperature readings
float samples[NUM_SAMPLES];

#define SD_CS 5

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

#define OLED_MOSI 23 //These pins are set directly from lab 6, it may be changed.
#define OLED_CLK 18
#define OLED_DC 17
#define OLED_CS 16
#define OLED_RESET 4

#define POT_PIN 34
#define FAN_LED_PIN 27
const int PWM_FREQ = 5000; // so led doesnt flicker, 5kHz is a good freq for pwm
const int PWM_RES = 8; // 8-bit res means pwm value can be from 0 to 255
unsigned long lastFanTime = 0; //starts at 0, will be used to check if its been 100ms since last fan control block
const unsigned long FAN_INTERVAL = 100; // fan control block runs every 100ms

Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  OLED_MOSI,
  OLED_CLK,
  OLED_DC,
  OLED_RESET,
  OLED_CS
);

void takesSamples() { //lab 11 arrays and for loops
  temperature = bmp.readTemperature();
  samples[sampleIndex] = temperature; //saves the read temp to the samples array at the sanple index slot which starts at 0 and goes up to 9.
  sampleIndex++; // writes to slot 0 to 1 to 2 to 3 ...
  if (sampleIndex >= NUM_SAMPLES) { //resets sample index to 0 if it goes over 9 and overwrites the oldest sample with the newest.
    sampleIndex = 0; //resets sample back to slot 0
  }
}

void printSamples() { //lab 11 arrays and for loops
  for (int i = 0; i < NUM_SAMPLES; i++) {
  Serial.print("sample[");
  Serial.print(i);
  Serial.print("]= ");
  Serial.println(samples[i]);
  }
}

float getAverageTemperature() { //lab 11 arrays and for loops
  float sum = 0;
  for (int i = 0; i < NUM_SAMPLES; i++) {
    sum = sum + samples[i];
  }
  return sum / NUM_SAMPLES;
}
void LogEvent(String eventName){ //lab 5 and the esspresif reference for FILE_APPEND
  File dataFile = SD.open("/datalog.csv", FILE_APPEND); // opens the same datalog.csv file but adds another row of data so it doesnt erase the header and previous data
  if (dataFile) { // if the file is opened successfully, write the current time in seconds and the event name to the next row of the csv file on the SD card
    dataFile.print(millis() /1000); // writes the current time in seconds
    dataFile.print(","); // adds a comma to separate the time and event name in the csv file
    dataFile.println(eventName); // writes the event name to the next column
    dataFile.close();
    Serial.println("Logged:" + eventName);
  } else {
    Serial.println("Error opening datalog.csv");
}
}

void setup() {

 Serial.begin(115200);
  SPI.begin(18, 19, 23, SD_CS); //esp32 specific syntax from references
  if (!SD.begin(SD_CS, SPI, 1000000)) {
    Serial.println("Card failed, or not present");
  }
  else {
    Serial.println("SD Card initialized.");
  }
  // code used in lab 5
  File dataFile = SD.open("/datalog.csv", FILE_WRITE); // creates a new file called data.csv on the SD card and opens it for writing. If the file already exists, it will be overwritten.
  if (dataFile) { // if the file is opened successfully, write the column titles to the first row of the csv file on the SD card
    dataFile.println("Time(s),Event"); // writes the column titles to the first row of the csv file on the SD card
    dataFile.close(); // saves the file and closes it
    Serial.println("CSV header has been written to the SD card.");
  } else {
      Serial.println("Error opening datalog.csv");
    }
    
  //lab 12 ADC
  analogReadResolution(12); // reads a value from 0 to 4095 (2^12 - 1)
  analogSetAttenuation(ADC_11db); // lets the pin read the 0 to 3.3V range
  ledcAttach(FAN_LED_PIN, PWM_FREQ, PWM_RES); // which physical pin the PWM signal outputs to, how fast the pin goes on and off, "brightness scale" of 0-255 for 8-bit resolution

  Wire.begin(); //lab 6 environmental monitoring using I2C
  Serial.println("I2C Started");
  Serial.println("Program Started");

  if (bmp.begin(0x76)) { //lab 6 to initialize bmp sensor
    Serial.println("BMP280 Found at 0x76");
  }
  else if (bmp.begin(0x77))
  {
    Serial.println("BMP280 Found at 0x77");
  }
  else {
    Serial.println("BMP280 Not Found");
  }

  display.begin(SSD1306_SWITCHCAPVCC); //lab 6 OLED code to set up OLED
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.display();

}

void loop(){

  unsigned long currentMillis = millis(); //lab 12 ADC
  if (currentMillis - lastTempTime >= TEMP_INTERVAL) { //does the current time - the lasttemptime which is 0 and says if its been 2 seconds since last read
    lastTempTime = currentMillis; //resets the lasttemptime to the current time so it can start counting again
    takesSamples(); // already have bmp.readTemperature() in takesSamples() so no need to do it again here
    Serial.print("Temperature: ");
    Serial.print(temperature);
    Serial.println(" C");
  
    printSamples();

    Serial.print("Average Temperature: ");
    Serial.print(getAverageTemperature());
    Serial.println(" C");

    // display room status on OLED over here

    averageTemperature = getAverageTemperature();
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("Average Temp:");
    display.print(averageTemperature, 1);
    display.println("C");
    display.display();

  }

  if (currentMillis - lastFanTime >= FAN_INTERVAL) { // lab 12 ADC
      lastFanTime = currentMillis; // resets the LastFanTime to the current time so it can start counting to 100ms again
      int potValue = analogRead(POT_PIN); //saves the raw 0-4095 pot value to potValue
      int setPoint = map(potValue, 0, 4095, 18, 30); // converts 0-4095 pot value into a setpoint temperature range of 18-30 degrees)
      int fanSpeed = 0;
    
  if (isOccupied && averageTemperature > setPoint) {
      float diff = averageTemperature - setPoint; // takes the difference between average temp ans the setpoint temp
      fanSpeed = (int)(diff * 51); // takes the diff and multiplies it by 51 because 255/5 = 51. 5 is the gap at which the fan speed will be maxed at 255. Every 1 degree above the setpoint will increase the fan speed by 51, so at 5 degrees above the setpoint, the fan speed will be 255.
      fanSpeed = constrain(fanSpeed, 0, 255); // if difference is 6 degrees 6*51 =306, which is above 255, so this line constrains the fan speed to a max of 255
  } else {
      fanSpeed = 0; // the room is empty or the average temperature is below the setpoint, so turn fan off
  }
    ledcWrite(FAN_LED_PIN, fanSpeed); // sends the 0-255 value to GPIO of LED to set the LED's brightness, which is the same as the fan speed in this case
   // Serial.print("SetPoint: ");
    //Serial.print(setPoint);
    //Serial.print(" C, Fan Speed: ");
    //Serial.println(fanSpeed);
  }
    }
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
#include <WiFi.h>
#include <WebServer.h>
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

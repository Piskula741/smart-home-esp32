/*

   All the resources for this project: https://randomnerdtutorials.com/
   Modified by NL
   Created by FILIPEFLOP

*/

#include <SPI.h>
#include <MFRC522.h>
#include "pitches.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <PubSubClient.h>
#include "DHT.h"
#include <Update.h>


const char* ssid = "YOUR_NETWORK";        // Replace with your actual SSID
const char* password = "YOUR_PASSWORD";   // Replace with your actual password
const char* mqttServer = "broker.emqx.io"; // MQTT broker address
const int mqttPort = 1883; // MQTT port (usually 1883)

// MQTT topics
const char* subscribeTopic = "esp32/input"; // Replace with your actual MQTT Subscribe Topic
const char* publishTopic = "esp32/output";  // Replace with your actual MQTT Publish Topic
const char* OTATopic = "esp32/ota";         // Replace with your actual MQTT OTA Topic
bool automatic = true;
const int lightSensor = 34;
const int light = 16;
bool right = false;
bool left = false;

// Create WiFi and MQTT clients
WiFiClient espClient;
PubSubClient client(espClient);




String botToken = "YOUR_BOT_TOKEN";  // Replace with your actual bot token
String chatID = "YOUR_CHAT_ID";      // Replace with your actual Chat ID
String message = "WARNING! INTRUDER!";

int inputPin1 = 13;  // Pin that will monitor the signal (e.g. GPIO 5)
int inputPin2 = 12;

// Updated pin definitions for ESP32
#define SS_PIN 5    // GPIO5 for SDA (CS)
#define RST_PIN 22  // GPIO22 for RST
#define IN1 32
#define IN2 33
#define DHTPIN 4 
#define DHTTYPE DHT11

#define MASK 12

MFRC522 mfrc522(SS_PIN, RST_PIN);  // Create MFRC522 instance.

#define Relay 41  // Not updated since you said "don't mind the relay"
#define Button 1

#define Buzzer 25  // GPIO25 for Buzzer
#define BUZZER_PWM_CHANNEL 0

#define NO_ACTION 0
#define ACCESS_GRANTED 1
#define ACCESS_DENIED 2

int SigMod;
long detectionTime;
long setLED;
unsigned long lastLowSignalTime = 0;
const unsigned long lowSignalCooldown = 3000;
unsigned long timeOfUnlock = 0;
bool lightOn = false;
unsigned long TempTime = 0;
bool heatingOn = false;

#define MIN_PAUSE 300
#define SIG_DURATION 3000
#define SET_LED_TIME 250
#define TIME_UNLOCKED 5000
#define DHT_TIMEOUT 5000



String content = "";
byte letter;
bool intruder = false;
bool cardPresented = false;
bool doorUnlocked = false;
float temperature;
int heating = 2;
bool autoHeating = true;
String firmwareURL;

// Notes in the melody:
int AGmelody[] = {
  NOTE_DS5, NOTE_E5, NOTE_F5,
  NOTE_F5, NOTE_FS5, NOTE_G5, NOTE_G5, NOTE_GS5, NOTE_A5, NOTE_B5
};
// Note durations: 4 = quarter note, 8 = eighth note, etc.:
int AGnoteDurations[] = {
  32, 32, 32,
  32, 32, 32, 32, 32, 16, 8
};

// Notes in the melody:
int ADmelody[] = {
  NOTE_G4, NOTE_C4
};
// Note durations: 4 = quarter note, 8 = eighth note, etc.:
int ADnoteDurations[] = {
  4, 4
};

unsigned char notes, currentNote;
int pauseBetweenNotes;
unsigned long lastNote;
int* melody;
int* noteDur;
int oldVal;
int newVal = 0, p = 0;
int pOld = p;

// Light signalization
/*void Signals(int Mod) {
  static int noAct;

  if (Mod == NO_ACTION) {
    if (millis() - setLED > SET_LED_TIME) {
      if (noAct % 5) {
        neopixelWrite(RGB_BUILTIN, 0, 0, 0); // All OFF
      } else if (noAct % 5 == 0) {
        neopixelWrite(RGB_BUILTIN, RGB_BRIGHTNESS, RGB_BRIGHTNESS, 0); // Yellow
      }
      noAct++;
      setLED = millis();
      digitalWrite(Relay, LOW);
    }
  }
  else if (Mod == ACCESS_GRANTED) {
    neopixelWrite(RGB_BUILTIN, 0, RGB_BRIGHTNESS, 0); // Green
    digitalWrite(Relay, HIGH);
  } 
  else if (Mod == ACCESS_DENIED) {
    neopixelWrite(RGB_BUILTIN, RGB_BRIGHTNESS, 0, 0); // Red
    digitalWrite(Relay, LOW);
  } 
}
*/
void callback(char* topic, byte* message, unsigned int length) {
  Serial.print("Message received on topic: ");
  Serial.print(topic);
  Serial.print(". Message: ");
  String msg = "";
  if (strcmp(topic, OTATopic) == 0)
  {
    firmwareURL = "";
    for (int i = 0; i < length; i++) {
    Serial.print((char)message[i]);
    firmwareURL += (char)message[i];
    
    }
  downloadAndUpdateFirmware();
  }

  for (int i = 0; i < length; i++) {
    Serial.print((char)message[i]);
    msg += (char)message[i];
  }
  Serial.println();

  // Convert the message to a number
  if(msg == "auto")
  {
    automatic = true;
  }
  else if (msg == "manual")
  {
    automatic = false;
  }
  else if (msg == "autoG")
  {
    autoHeating = true;
  }
  else if (msg == "manualG")
  {
    autoHeating = false;
  }
  if(msg == "pali")
  {
    //digitalWrite(light, HIGH);
    lightOn = true;
  }
  else if (msg == "gasi")
  {
    //digitalWrite(light, LOW);
    lightOn = false;
  }
  else if (msg == "paliG")
  {
    heatingOn = true;
  }
  else if (msg == "gasiG")
  {
    heatingOn = false;
  }
 // float receivedNumber = msg.toFloat();

  // Perform a math operation (multiplication)
 // float result = receivedNumber * multiplier;
//  Serial.print("Multiplication result: ");
 // Serial.println(result);

  // Send the result back to the MQTT broker
 // String resultStr = String(result, 2); // Result as a string
//  client.publish(publishTopic, resultStr.c_str());
 // Serial.print("Sent result to topic: ");
//  Serial.println(publishTopic);
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    // Create a random clientId
    String clientId = "unoR4_pubsub";
    clientId += String(random(0xffff), HEX);
    // Try to connect
    if (client.connect(clientId.c_str())) {
      Serial.println("connected");
      // Once connected, publish an initial message
      client.publish("esp32/output", "I'm connected!");
      // Subscribe to the main topics
      client.subscribe(subscribeTopic);
      client.subscribe(OTATopic);
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      delay(5000); // Wait 5 seconds before retrying
    }
  }
}

void downloadAndUpdateFirmware() {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    
    http.begin(firmwareURL);

    int httpResponseCode = http.GET();
    Serial.println(httpResponseCode);
    if (httpResponseCode == HTTP_CODE_OK) {
      int contentLength = http.getSize();

      if (contentLength > 0) {
        bool canBegin = Update.begin(contentLength);
        if (canBegin) {
          Serial.println("Starting OTA update...");

          WiFiClient* stream = http.getStreamPtr();
          size_t written = Update.writeStream(*stream);

          if (written == contentLength) {
            Serial.println("Firmware successfully downloaded and written!");
          } else {
            Serial.printf("Firmware partially downloaded. Written: %d bytes\n", written);
          }

          if (Update.end()) {
            Serial.println("OTA update completed successfully!");
            Serial.println("Restarting device...");
            ESP.restart();
          } else {
            Serial.printf("OTA error: %s\n", Update.errorString());
          }
        } else {
          Serial.println("Not enough memory for the OTA update.");
        }
      } else {
        Serial.println("Invalid content size.");
      }
    } else {
      Serial.printf("Error downloading file, HTTP code: %d\n", httpResponseCode);
    }
    http.end();
  } else {
    Serial.println("WiFi not connected");
  }
}

DHT dht(DHTPIN, DHTTYPE);

void setup() {
  // Configuring pins
  //pinMode(Relay, OUTPUT);
  //pinMode(Button, INPUT_PULLUP);
  pinMode(Buzzer, OUTPUT);
  pinMode(21, OUTPUT);
  pinMode(heating, OUTPUT);

  Serial.begin(115200);  // Initiate a serial communication
  pinMode(lightSensor, INPUT_PULLUP);
  pinMode(light, OUTPUT);
  // newVal = (digitalRead(IN1) << 1) | digitalRead(IN2);
  //  oldVal = newVal;
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.println("Connecting to WiFi...");
  }

  Serial.println("Connected to WiFi!");
  client.setServer(mqttServer, mqttPort);
  client.setCallback(callback);

  // Set the GPIO pin as an input
  pinMode(inputPin1, INPUT);
  pinMode(inputPin2, INPUT);

  // Call the function to send a message if the signal level is low at startup
  //if (digitalRead(inputPin) == LOW) {
  //sendMessageToTelegram(message);
  //}
  SPI.begin(18, 19, 23, 5);           // Updated SPI pins: SCK=18, MISO=19, MOSI=23, SS=5
  mfrc522.PCD_Init();                 // Initiate MFRC522
  mfrc522.PCD_DumpVersionToSerial();  // Show details of PCD - MFRC522 Card Reader details
  Serial.println("Bring the tag close to the reader...");
  Serial.println();

  // Initial signalization mode
  SigMod = NO_ACTION;
  dht.begin();
  TempTime = millis();
}

void loop() {
  // Update signalization
  if (millis() - TempTime > DHT_TIMEOUT)
  {
    temperature = dht.readTemperature();
    String resultStr = String(temperature, 2); // Result as a string
    client.publish(publishTopic, resultStr.c_str());
    Serial.print("Sent result to topic: ");
    Serial.println(publishTopic);
    TempTime = millis();
  }
  if (temperature < 23.0 && autoHeating)
  {
    digitalWrite(heating, HIGH);
  }
  else if (temperature >= 23.0 && autoHeating)
  {
    digitalWrite(heating, LOW);
  }

  if (!autoHeating && heatingOn)
  {
    digitalWrite(heating, HIGH);
  }
  else if (!autoHeating && !heatingOn)
  {
    digitalWrite(heating, LOW);
  }
  checkLowSignal();
  if (millis() - timeOfUnlock > TIME_UNLOCKED && doorUnlocked) {
    digitalWrite(21, LOW);
    doorUnlocked = false;
    cardPresented = false;
  }
   if (!client.connected()) {
    reconnect();
  }
  //Serial.println(analogRead(inputPin));
  int lightValue = analogRead(lightSensor);
  int lVal = map(lightValue, 0, 4095, 0, 1024);
 // Serial.println(lVal);
  if(lVal > 400 && automatic)
  {
    digitalWrite(light, LOW);
    //lightOn = false;
    //lightActive = false;
  }
  else if (lVal <= 400 && automatic)
  {
    digitalWrite(light, HIGH);
   // lightOn = true;
    //lightActive = true;
  }
  if (!automatic && lightOn)
  {
    digitalWrite(light, HIGH);
  }
  else if (!automatic && !lightOn)
  {
    digitalWrite(light, LOW);
  }
  client.loop();
  //if (millis() - detectionTime > SIG_DURATION)
  SigMod = NO_ACTION;
  //Signals(SigMod);

  // Sound signal
  if (currentNote < notes) {
    if (millis() - lastNote > pauseBetweenNotes) {
      lastNote = millis();
      int duration = 1000 / noteDur[currentNote];
      tone(Buzzer, melody[currentNote], duration);
      currentNote++;
      pauseBetweenNotes = duration * 1.30;
    }
  }

  // Look for new cards
  if (!mfrc522.PICC_IsNewCardPresent()) {
    return;
  }
  // Select one of the cards
  if (!mfrc522.PICC_ReadCardSerial()) {
    return;
  }
  // Instruct a PICC in state ACTIVE(*) to go to state HALT.
  mfrc522.PICC_HaltA();

  detectionTime = millis();

  // Show UID on serial monitor
  Serial.print("UID tag: ");
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    content.concat(String(mfrc522.uid.uidByte[i] < 0x10 ? "0" : ""));
    content.concat(String(mfrc522.uid.uidByte[i], HEX));
  }
  content.toUpperCase();
  Serial.println(content);

  // Access control check
  Serial.print("Message: ");
  if (content.substring(0) == "03A5E519" || content.substring(0) == "034889FA" || content.substring(0) == "1A2E1E02") {  // Change here the UID of the card/cards that you want to give access
    Serial.println("Access granted");
    SigMod = ACCESS_GRANTED;
    cardPresented = true;
    melody = AGmelody;
    noteDur = AGnoteDurations;
    notes = sizeof(AGmelody) / sizeof(int);
    currentNote = 0;
    pauseBetweenNotes = 0;
    lastNote = 0;
    timeOfUnlock = millis();
    digitalWrite(21, HIGH);
    doorUnlocked = true;
  } else {
    Serial.println(" Access denied");
    SigMod = ACCESS_DENIED;
    melody = ADmelody;
    cardPresented = false;
    noteDur = ADnoteDurations;
    notes = sizeof(ADmelody) / sizeof(int);
    currentNote = 0;
    pauseBetweenNotes = 0;
    lastNote = 0;
  }


  content = "";
}

void sendMessageToTelegram(String message) {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;

    String url = "https://api.telegram.org/bot" + botToken + "/sendMessage?chat_id=" + chatID + "&text=" + message;

    http.begin(url);                    // Initialize HTTP
    int httpResponseCode = http.GET();  // Send GET request

    if (httpResponseCode > 0) {
      String response = http.getString();  // Response from the server
      Serial.println(httpResponseCode);    // Print HTTP status
      Serial.println(response);            // Print the response
    } else {
      Serial.print("Error sending message: ");
      Serial.println(httpResponseCode);  // Print the error
    }

    http.end();                // Close the connection
    SPI.begin(18, 19, 23, 5);  // Reinitialize SPI bus
    mfrc522.PCD_Init();        // Reinitialize RFID reader
  }
}

void checkLowSignal() {
  if(digitalRead(inputPin1))
  {
    right = true;
    left = false;
  }
  else if (digitalRead(inputPin2))
  {
    left = true;
    right = false;
  }
  if (right && millis() - lastLowSignalTime > lowSignalCooldown && !cardPresented && !doorUnlocked) {
    Serial.println("WARNING! INTRUDER!");
    sendMessageToTelegram(message);
    lastLowSignalTime = millis();
    cardPresented = false;
    for (int i = 0; i < 15; i++) {  //do this 255 times
      tone(Buzzer, 500, 250);
      tone(Buzzer, 1000, 250);                    //wait 10 milliseconds to repeat
    }

   
  }
  right = false;
  left = false;
  
}

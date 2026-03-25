#include <WiFiS3.h>  
#include <IRremote.hpp>

#define IR_RECEIVE_PIN 2
#define IR_SEND_PIN 3
#define buttonPin 4

#define TIR_MSG 0xAA000001 // 0xAAAAF00F - 0xBBBBF00F - ...

IPAddress ip(192, 168, 20, 20); // 10 - 20 - 30 ...
char ssid[] = "laserTag";
char pass[] = "password";
int status = WL_IDLE_STATUS;

WiFiClient client;
IPAddress server(192,168,20,163);
int port = 3000;

int score = 0;

unsigned long lastTime = 0;
const unsigned long interval = 50;

static unsigned long lastShot = 0;
const unsigned long cooldown = 200;


void setup() {
  Serial.begin(9600);
  pinMode(buttonPin, INPUT);
  delay(1000);

  connect_wifi();
  pin_init();
  init_variables();
}


void loop() {

  if (millis() - lastTime >= interval) {

    receive_signal();
    send_signal();

    lastTime = millis();
  }
}


void connect_wifi(){

  WiFi.config(ip);

  while (status != WL_CONNECTED) {
    Serial.print("Attempting to connect to 'laserTag'...");
    status = WiFi.begin(ssid, pass);
    delay(10000);
  }
  Serial.print("Connecté. IP: ");
  Serial.println(WiFi.localIP());

  if (client.connect(server, port)){
    client.println("Connecté. IP: ");
    Serial.println(WiFi.localIP());
    client.stop();
  } else {
    Serial.println("Échec connexion serveur");
  }
}


void pin_init(){

  IrReceiver.begin(IR_RECEIVE_PIN, DISABLE_LED_FEEDBACK);
  IrSender.begin(IR_SEND_PIN);
  Serial.println("Prêt à recevoir...");
  Serial.println("Prêt à envoyer.");
}


void init_variables(){
  score = 0;
}


void receive_signal(){

  if (IrReceiver.decode()) {
    // Serial.print("Protocole : ");
    // Serial.println(getProtocolString(IrReceiver.decodedIRData.protocol)); 
    // Serial.print("Address: 0x");
    // Serial.println(IrReceiver.decodedIRData.address, HEX);
    
    if (IrReceiver.decodedIRData.address == 0xDD){
      Serial.print("RAW: 0x");
      Serial.println(IrReceiver.decodedIRData.decodedRawData, HEX);
      score -= 50;

      // Envoi au serveur
      if (client.connect(server, port)){
        client.println(String("Hit;") + String(score));
        client.stop();
        Serial.println("Envoyé au serveur : Hit;" + String(score));
      } else {
        Serial.println("Échec connexion serveur");
      }
    }
    IrReceiver.resume();
  }
}



void send_signal(){

  if (digitalRead(buttonPin) == HIGH) {
    IrSender.sendNEC(TIR_MSG, 32);
    Serial.println("Signal envoyé.");
    delay(200);
  }

  // Sender Clavier
  if (Serial.available() > 0 && millis() - lastShot > cooldown) {
    while (Serial.available()) Serial.read();
    IrSender.sendNEC(TIR_MSG, 32);
    Serial.println("Signal envoyé.");
    lastShot = millis();
  }
}


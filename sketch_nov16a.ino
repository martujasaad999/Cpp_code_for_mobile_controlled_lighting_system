#define BLYNK_TEMPLATE_ID "you id"
#define BLYNK_TEMPLATE_NAME "lighting"
#define BLYNK_AUTH_TOKEN "your token"
#define BLYNK_PRINT Serial
#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>

char ssid[]="phone";
char pass[]="20160072";
const int relayPins[]={23,22,21,19};
const int switchPins[]={13,12,14,27};
const int masterSwitchPin=25;
bool lampStates[]={LOW,LOW,LOW,LOW};
bool lastButtonStates[]={HIGH,HIGH,HIGH,HIGH};
bool lastMasterState=HIGH;

// determines which index does what
BLYNK_WRITE(V1){lampStates[0]=param.asInt(); controlRelay(0);}
BLYNK_WRITE(V2){lampStates[1]=param.asInt(); controlRelay(1);}
BLYNK_WRITE(V3){lampStates[2]=param.asInt(); controlRelay(2);}
BLYNK_WRITE(V4){lampStates[3]=param.asInt(); controlRelay(3);}
BLYNK_WRITE(V5){
  bool masterState=param.asInt();
  for(int i=0;i<4;i++){
    lampStates[i]=masterState;
    controlRelay(i);
    //virtualwrite is for syncing with app
    Blynk.virtualWrite(i+1,masterState);
  }
}

//Toggle function
void controlRelay(int bulbIndex){
  if(lampStates[bulbIndex]==HIGH){
    digitalWrite(relayPins[bulbIndex],LOW);
  }else{
    digitalWrite(relayPins[bulbIndex],HIGH);
  }
}

//connecting to blync server which updates esp32
BLYNK_CONNECTED(){
  Blynk.syncAll();
}

void setup(){
  Serial.begin(115200);
  delay(100);
  for(int i=0;i<4;i++){
    pinMode(relayPins[i],OUTPUT);
    // HIGH=relay pin is off
    digitalWrite(relayPins[i],HIGH);
    //declaring ith pin as input reader
    pinMode(switchPins[i],INPUT_PULLUP);
  }
  pinMode(masterSwitchPin,INPUT_PULLUP);
  Serial.println("");
  Serial.print("Connecting to WiFi: ");
  Serial.println(ssid);
  WiFi.begin(ssid,pass);
  int attempt=0;
  while(WiFi.status()!=WL_CONNECTED&&attempt<20){
    delay(500);
    Serial.print(".");
    attempt++;
  }
  if(WiFi.status()==WL_CONNECTED){
    Serial.println("\nWiFi Connected Successfully!");
    Blynk.config(BLYNK_AUTH_TOKEN);
    Blynk.connect();
    Serial.println("Blynk Ready!");
  }else{
    Serial.println("\nWiFi Connection Failed!");
  }
}

void loop(){
  if(WiFi.status()==WL_CONNECTED){
    Blynk.run();
  }
  //physical single switch
  for(int i=0;i<4;i++){
    bool currentButtonState=digitalRead(switchPins[i]);
    if(currentButtonState==LOW&&lastButtonStates[i]==HIGH){
      delay(50); //de-bounce
      if(digitalRead(switchPins[i])==LOW){
        lampStates[i]=!lampStates[i]; //toggle
        controlRelay(i);
        if(WiFi.status()==WL_CONNECTED&&Blynk.connected()){
          Blynk.virtualWrite(i+1,lampStates[i]);
        }
      }
    }
    lastButtonStates[i]=currentButtonState;
  }
  //master physical switch
  bool currentMasterState=digitalRead(masterSwitchPin);
  if(currentMasterState==LOW&&lastMasterState==HIGH){
    delay(50);
    if(digitalRead(masterSwitchPin)==LOW){
      // If atleast 1 switch is on then masterswitch will turn all off
      bool targetState=HIGH;
      if(lampStates[0]&&lampStates[1]&&lampStates[2]&&lampStates[3]){
        targetState=LOW;
      }
      // single button update
      for(int i=0;i<4;i++){
        lampStates[i]=targetState;
        controlRelay(i);
        if(WiFi.status()==WL_CONNECTED&&Blynk.connected()){
          Blynk.virtualWrite(i+1,targetState);
        }
      }
      // master button update
      if(WiFi.status()==WL_CONNECTED&&Blynk.connected()){
        Blynk.virtualWrite(V5,targetState);
      }
    }
  }
  lastMasterState=currentMasterState;
}

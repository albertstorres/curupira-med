#include <driver/gpio.h>
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_SSD1306.h>
Adafruit_SSD1306 visor(128,32,&Wire,-1);
bool visorOk=false, confirmou=false;
uint32_t ultimaTela=0;
#include <WiFi.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <Adafruit_APDS9960.h>
#include <Adafruit_HTU21DF.h>
#include <time.h>
#include <sys/time.h>
#include <esp_system.h>
#if __has_include("../curupira_med/config.local.h")
#include "../curupira_med/config.local.h"
#else
#include "../curupira_med/config.local.example.h"
#endif
// RoboCore: entrega/wisdom-pinagem.png. Sem ligacoes externas.
constexpr int SDA_PIN=21,SCL_PIN=22,RED_PIN=19,GREEN_PIN=23,BLUE_PIN=18,POT_PIN=39;
// Ajustavel apos o teste visual: i alterna a polaridade e salva em NVS.
bool rgbInverted=false;
constexpr uint8_t NEAR_LEVEL=22,FAR_LEVEL=15;
Preferences prefs;
Adafruit_APDS9960 apds; Adafruit_HTU21DF htu;
bool apdsOk=false,htuOk=false,armed=false,active=false,late=false,ackShown=false;
bool enabled=true,thermalAlert=false;
uint8_t proximity=0,proximityPeak=0;uint16_t lightRaw=0;int brightness=80;
float temperature=NAN,humidity=NAN,temperatureMax=NAN;
String label="Medicamento de exemplo",scheduleTime="",bootId,occurrence;
int revision=0,graceSeconds=30,lastDay=0;
unsigned long started=0,ackAt=0,nearAt=0,farAt=0,highAt=0,lastSensor=0,lastClimate=0,lastStatus=0,sequence=0;
int dropped=0;
bool synced(){return time(nullptr)>1700000000;}
#if CURUPIRA_DIRECT
#include "firebase_direct.h"
#endif
String newId(){return bootId+"-"+String(++sequence);}
uint8_t accelAddress=0;
bool accelValid=false, havePrevious=false, noiseActive=false, movedRecently=false;
bool tiltAlert=false;
unsigned long tiltSince=0;
float tiltDegrees=0;
float axes[3]={0,0,0};
bool emergencyArmed=false, emergencyRaised=false;
unsigned long emergencyHighSince=0,gestureMotionAt=0;
int soundLevel=0, sliderPercent=0;
void event(const char* type,const String& occurrenceId,const char* source="wisdom_sensor"){
 JsonDocument d;String id=newId();d["version"]=2;d["id"]=id;d["deviceId"]="box-01";d["occurrenceId"]=occurrenceId.length()?occurrenceId:id;d["type"]=type;d["slot"]=1;d["label"]=label;if(String(type)=="patient_confirmed")d["quantityTaken"]=1;d["simulated"]=false;d["source"]=source;d["at"]=synced()?(int64_t)time(nullptr)*1000:0;
 if(!strcmp(type,"box_tilted"))d["tiltDegrees"]=tiltDegrees;
 if(!strcmp(type,"late") || !strcmp(type,"scheduled_reminder"))d["beepPercent"]=100;
 if(!strcmp(type,"noise_high"))d["soundRaw"]=soundLevel;
 if(!strcmp(type,"light_high")||!strcmp(type,"light_normal"))d["lightRaw"]=lightRaw;
 String body;serializeJson(d,body);Serial.println(body);
 #if CURUPIRA_DIRECT
 putCloud(eventQ,body,false);
 #endif
}
void startReminder(){if(!enabled||active)return;active=true;late=false;ackShown=false;started=millis();occurrence=newId();event("started",occurrence,"wisdom_reminder");}
bool applyConfig(const String& json,bool persist){
 JsonDocument d;if(deserializeJson(d,json))return false;
 int rev=d["revision"]|0,g=d["graceSeconds"]|0;
 if(rev<1||rev<revision||g<10||g>3600||!d["schedules"].is<JsonArray>()||d["schedules"].size()>1)return false;
 float maxT=NAN;if(!d["temperatureMax"].isNull()){if(!d["temperatureMax"].is<float>())return false;maxT=d["temperatureMax"].as<float>();if(!isfinite(maxT)||maxT<0||maxT>60)return false;}
 for(JsonObject s:d["schedules"].as<JsonArray>()){
  String t=s["time"]|"",name=s["label"]|"";
  if((s["slot"]|0)!=1||name.length()==0||name.length()>60||t.length()!=5||t[2]!=':'||!isDigit(t[0])||!isDigit(t[1])||!isDigit(t[3])||!isDigit(t[4])||t.substring(0,2).toInt()>23||t.substring(3).toInt()>59||!s["enabled"].is<bool>())return false;
 }
 enabled=false;scheduleTime="";
 for(JsonObject s:d["schedules"].as<JsonArray>()){label=s["label"].as<String>();scheduleTime=s["time"].as<String>();enabled=s["enabled"].as<bool>();}
 revision=rev;graceSeconds=g;temperatureMax=maxT;highAt=0;thermalAlert=false;
 if(persist)prefs.putString("config",json);return true;
}
void rgb(uint8_t r,uint8_t g,uint8_t b){uint8_t values[3]={r,g,b};for(int i=0;i<3;i++){int duty=(int)values[i]*brightness/255;ledcWrite(i,rgbInverted?255-duty:duty);}}
void interaction(){event("access",active?occurrence:newId());active=false;late=false;ackShown=true;ackAt=millis();}
constexpr uint8_t stockPins[]={13,4,16,17};
int capacity=0, lightLimit=0, stockBars=0;
bool brightAlert=false;
unsigned long brightSince=0;
unsigned long lastLightAt=0,lastLightAttempt=0;
void sampleLight(unsigned long now){
 if(!apdsOk || now-lastLightAttempt<200)return;
 lastLightAttempt=now;
 if(!apds.colorDataReady())return;
 uint16_t red,green,blue;
 apds.getColorData(&red,&green,&blue,&lightRaw);
 if(!lastLightAt || now-lastLightAt>=2000)brightSince=0;
 lastLightAt=now;
}
bool readRegisters(uint8_t addr,uint8_t reg,uint8_t *values,uint8_t count){
 Wire.beginTransmission(addr);Wire.write(reg);
 if(Wire.endTransmission(false)!=0 || Wire.requestFrom(addr,count)!=count)return false;
 for(uint8_t i=0;i<count;i++)values[i]=Wire.read();
 return true;
}
void initAccel(){
 for(uint8_t address:{0x1c,0x1d}){
   uint8_t id=0;
   if(!readRegisters(address,0x0d,&id,1)||id!=0x2a)continue;
   Wire.beginTransmission(address);Wire.write(0x2a);Wire.write(0x21);
   if(Wire.endTransmission()==0)accelAddress=address;
   break;
 }
}
void sampleEnvironment(unsigned long now){
 static unsigned long window=0,lastAccel=0,lastMovement=0;
 static int lowest=4095,highest=0,quietWindows=0;
 int sound=analogRead(36);
 lowest=min(lowest,sound);highest=max(highest,sound);
 if(now-window>=250){
   soundLevel=highest-lowest;lowest=4095;highest=0;window=now;
   if(soundLevel>=700 && !noiseActive){noiseActive=true;event("noise_high",newId(),"wisdom_sound");}
   if(soundLevel<350){if(++quietWindows>=20){noiseActive=false;quietWindows=20;}}else quietWindows=0;
 }
 if(!accelAddress || now-lastAccel<50)return;
 lastAccel=now;uint8_t bytes[6];
 accelValid=readRegisters(accelAddress,1,bytes,6);
 if(!accelValid){havePrevious=false;tiltSince=0;return;}
 float delta=0;
 for(int i=0;i<3;i++){
   int16_t raw=(int16_t)((bytes[2*i]<<8)|bytes[2*i+1]);
   float value=raw/16384.0f;
   delta+=(value-axes[i])*(value-axes[i]);axes[i]=value;
 }
 // Reference position: board flat with its components facing up.
 const float magnitude=sqrtf(axes[0]*axes[0]+axes[1]*axes[1]+axes[2]*axes[2]);
 if(magnitude>=0.85f && magnitude<=1.15f){
   tiltDegrees=acosf(constrain(axes[2]/magnitude,-1.0f,1.0f))*180.0f/PI;
   if(tiltDegrees>=45.0f){
     if(!tiltSince)tiltSince=now;
     if(!tiltAlert && now-tiltSince>=5000){
       tiltAlert=true;
       event("box_tilted",newId(),"wisdom_accel");
     }
   }else{
     tiltSince=0;
     if(tiltDegrees<30.0f)tiltAlert=false;
   }
 }else tiltSince=0;
 if(havePrevious && delta>0.09f){
   gestureMotionAt=now;
   if(!movedRecently)event("box_moved",newId(),"wisdom_accel");
   movedRecently=true;lastMovement=now;
 }else if(now-lastMovement>=5000)movedRecently=false;
 havePrevious=true;
}
// Passive buzzer on D33 uses a separate LEDC timer from the servo and RGB.
constexpr int LID_SERVO_PIN=25, LID_SERVO_CHANNEL=4, BUZZER_SIGNAL=33, BUZZER_CHANNEL=6;
bool lidCommandOpen=false, buzzerOn=false;
unsigned long lastBuzzerSound=0;
constexpr int MIN_SERVO_US=1000, MAX_SERVO_US=2000;
int closedUs=1750,openUs=1000,positionUs=1750;
bool calibrating=false;
int candidateClosed=0,candidateOpen=0;
bool servoAttached=false;
void positionLid(int pulse){
  positionUs=constrain(pulse,MIN_SERVO_US,MAX_SERVO_US);
  if(!servoAttached){ledcAttachPin(LID_SERVO_PIN,LID_SERVO_CHANNEL);servoAttached=true;}
  ledcWrite(LID_SERVO_CHANNEL,(positionUs*16384UL+10000)/20000);
}
enum class LidSound { Silent, Opening, Closing };
LidSound lidSound=LidSound::Silent;
unsigned long lidSoundAt=0;
void updateLidSound(unsigned long now,bool overdue){
  unsigned long age=now-lidSoundAt;
  bool pulse=false;
  if(lidSound==LidSound::Opening){
    pulse=age<150;
    if(!pulse)lidSound=LidSound::Silent;
  }else if(lidSound==LidSound::Closing){
    // Brief silence first makes the two closing beeps audible even after an alarm.
    pulse=(age>=90 && age<200) || (age>=290 && age<400);
    if(age>=400)lidSound=LidSound::Silent;
  }
  buzzerOn=overdue || pulse;
  ledcWrite(BUZZER_CHANNEL,buzzerOn?128:0);
  if(buzzerOn)lastBuzzerSound=now;
}
void commandLid(bool open){
  if(open!=lidCommandOpen){
    lidSound=open?LidSound::Opening:LidSound::Closing;
    lidSoundAt=millis();
  }
  positionLid(open?openUs:closedUs);
  lidCommandOpen=open;
}
void calibrateLid(const String& cmd){
  if(cmd=="CAL_BEGIN"){
    calibrating=true;candidateClosed=candidateOpen=0;
  }else if(!calibrating)return;
  else if(cmd=="CAL_PLUS")positionLid(positionUs+20);
  else if(cmd=="CAL_MINUS")positionLid(positionUs-20);
  else if(cmd=="CAL_CLOSED")candidateClosed=positionUs;
  else if(cmd=="CAL_OPEN")candidateOpen=positionUs;
  else if(cmd=="CAL_SAVE"){
    if(!candidateClosed || !candidateOpen || abs(candidateClosed-candidateOpen)<20){
      Serial.println("CAL marque os dois extremos");return;
    }
    uint32_t pair=(uint32_t(candidateClosed)<<16)|uint32_t(candidateOpen);
    if(prefs.putUInt("lidRange",pair)!=sizeof(pair)){Serial.println("CAL erro ao salvar");return;}
    closedUs=candidateClosed;openUs=candidateOpen;
    // Stay in calibration until the operator has guided the lid back to closed.
  }else if(cmd=="CAL_END"){
    if(positionUs!=closedUs){Serial.println("CAL retorne ao fechamento salvo");return;}
    calibrating=false;lidCommandOpen=false;
  }else return;
  Serial.printf("CAL pos=%d fechado=%d aberto=%d ativo=%d\n",positionUs,closedUs,openUs,calibrating);
}
void setup(){
 ledcSetup(BUZZER_CHANNEL,2000,8);ledcWrite(BUZZER_CHANNEL,0);ledcAttachPin(BUZZER_SIGNAL,BUZZER_CHANNEL);
 ledcSetup(LID_SERVO_CHANNEL,50,14);
 for(auto pin:stockPins){pinMode(pin,OUTPUT);digitalWrite(pin,LOW);}
 Serial.begin(115200);delay(300);bootId="wisdom-"+String(esp_random(),HEX);prefs.begin("curupira1",false);rgbInverted=prefs.getBool("rgbInvert",false);
 uint32_t range=prefs.getUInt("lidRange",0);
 int lo=range>>16,hi=range&0xffff;
 if(lo>=MIN_SERVO_US && lo<=MAX_SERVO_US && hi>=MIN_SERVO_US && hi<=MAX_SERVO_US && lo!=hi){closedUs=lo;openUs=hi;}
 positionUs=closedUs; // Start D25 only on a lid command.
 String saved=prefs.getString("config","");if(saved.length())applyConfig(saved,false);lastDay=prefs.getInt("lastDay",0);
 for(int i=0;i<3;i++)ledcSetup(i,5000,8);ledcAttachPin(RED_PIN,0);ledcAttachPin(GREEN_PIN,1);ledcAttachPin(BLUE_PIN,2);rgb(0,0,0);
 analogReadResolution(12);analogSetPinAttenuation(POT_PIN,ADC_11db);Wire.begin(SDA_PIN,SCL_PIN);Wire.setTimeOut(100);initAccel();
 pinMode(27, INPUT_PULLUP);
 for(uint8_t addr: {0x3c,0x3d}){
   Wire.beginTransmission(addr);
   if(Wire.endTransmission()==0){visorOk=visor.begin(SSD1306_SWITCHCAPVCC,addr,false,false);break;}
 }
 apdsOk=apds.begin();if(apdsOk){apds.setADCIntegrationTime(50);apds.setProxGain(APDS9960_PGAIN_4X);apds.setProxPulse(APDS9960_PPULSELEN_16US,16);apds.setLED(APDS9960_LEDDRIVE_100MA,APDS9960_LEDBOOST_100PCNT);apds.enableProximity(true);apds.enableColor(true);apds.enableGesture(false);}
 htuOk=htu.begin(&Wire);
 Serial.printf("Curupira Med - Wisdom - 1 medicamento\nAPDS9960: %s | HTU21D: %s\n",apdsOk?"OK":"FALHA",htuOk?"OK":"FALHA");
 Serial.println("Gesto direita para esquerda: abertura. Botao D27: confirmacao. Prazo: 20 segundos.");
 Serial.println("Azul: pronto ou aguardando. Vermelho: confirmacao atrasada.");
 if(String(CURUPIRA_WIFI_SSID)!="SUA_REDE"){WiFi.mode(WIFI_STA);WiFi.setAutoReconnect(true);WiFi.begin(CURUPIRA_WIFI_SSID,CURUPIRA_WIFI_PASSWORD);configTime(-10800,0,"pool.ntp.org","time.google.com");}
 else Serial.println("Wi-Fi nao configurado: demonstracao local pelo serial disponivel.");
 #if CURUPIRA_DIRECT
 eventQ=xQueueCreate(12,sizeof(CloudMessage));statusQ=xQueueCreate(1,sizeof(CloudMessage));profileQ=xQueueCreate(1,sizeof(CloudMessage));
 if(eventQ && statusQ && profileQ)xTaskCreate(firebaseWorker,"firebase",18432,nullptr,1,nullptr);
 #endif
}
bool waiting=false, buttonStable=true, buttonRaw=true;
unsigned long openedAt=0, buttonChanged=0;
String clockInput;
bool estoqueBaixo=false;
String pacienteVisor;
String nomeVisor="Curupira Med";
int saldoVisor=-1;
uint32_t doseState=0;
uint32_t dayKey=0;
int dailyCount=0, remindedMask=0;
bool routineDue=false;
unsigned long limitAt=0;
uint8_t dailyLimit=2, reminderSlots=2;
int firstMinute=360;
bool saveDay(int count,int mask){
 uint32_t value=dayKey*32+count*4+mask;
 if(prefs.putUInt("routineDayV2",value)!=sizeof(value))return false;
 doseState=value;dailyCount=count;remindedMask=mask;return true;
}
void updateDay(){
 if(!synced())return;
 time_t stamp=time(nullptr)-10800;
 struct tm local;gmtime_r(&stamp,&local);
 uint32_t key=(local.tm_year+1900)*10000+(local.tm_mon+1)*100+local.tm_mday;
 if(!dayKey){
   const uint32_t old=prefs.getUInt("routineDay",0);
   doseState=prefs.getUInt("routineDayV2",(old/16)*32+old%16);
 }
 if(key!=dayKey){
   if(key<doseState/32){dayKey=0;return;}
   dayKey=key;dailyCount=0;remindedMask=0;routineDue=false;
   if(key==doseState/32){dailyCount=(doseState%32)/4;remindedMask=doseState%4;}
   else {waiting=false;late=false;active=false;}
 }
 int minutes=local.tm_hour*60+local.tm_min;
 for(int i=dailyCount;i<reminderSlots;i++){
   if(minutes!=(i==0?firstMinute:1080)||(remindedMask&(1<<i)))continue;
   if(saveDay(dailyCount,remindedMask|(1<<i))){
     routineDue=true;event("scheduled_reminder",newId(),"wisdom_schedule");
   }
 }
}
// Proximity starts a bounded optical capture. Only a horizontal LEFT
// sequence from the four gesture photodiodes can open a medication cycle.
bool leftSwipe(unsigned long now){
 static bool capturing=false, ready=false;
 static unsigned long startedAt=0;
 static int positiveSamples=0,negativeSamples=0;
 static bool beganOnRight=false;
 const bool stable=accelValid && (!gestureMotionAt || now-gestureMotionAt>=350) &&
                   !tiltAlert && tiltDegrees<30 && axes[2]>0.75f && axes[2]<1.2f;
 if(!capturing){
   if(proximity<=FAR_LEVEL)ready=true;
   if(!apdsOk || !ready || proximity<NEAR_LEVEL || !stable)return false;
   ready=false;
   apds.enableGesture(true);
   capturing=true;startedAt=now;
   positiveSamples=negativeSamples=0;beganOnRight=false;
 }
 bool left=false, finished=!stable || now-startedAt>=850;
 uint8_t level=0;
 if(!finished && readRegisters(0x39,0xae,&level,1)){
   // Normalize channel imbalance so a more distant hand can still register.
   uint8_t samples[32];
   for(int remaining=min((int)level,32);remaining>0 && !finished;){
     int count=min(remaining,8);
     if(!readRegisters(0x39,0xfc,samples,count*4))break;
     remaining-=count;
     for(int i=0;i<count*4;i+=4){
       int sum=samples[i+2]+samples[i+3];
       if(sum<24)continue;
       int horizontal=100*(int(samples[i+2])-samples[i+3])/sum;
       int vertical=100*(int(samples[i])-samples[i+1])/max(1,int(samples[i])+samples[i+1]);
       if(abs(horizontal)<8 || abs(vertical)>abs(horizontal)+4)continue;
       if(horizontal>0){
         if(!beganOnRight && negativeSamples>=2){finished=true;break;}
         if(++positiveSamples>=2)beganOnRight=true;
         negativeSamples=0;
       }else if(++negativeSamples>=2 && beganOnRight){
         left=true;finished=true;break;
       }
     }
   }
 }
 if(finished){apds.enableGesture(false);capturing=false;}
 return left;
}
// Recognize two short acoustic bursts separated by quiet. Reset on each opening.
unsigned clapPulses=0;
int clapPeak=0;
bool doubleClap(unsigned long now,bool listening,unsigned long sinceOpen){
 static unsigned long quietSince=0,burstAt=0,firstClap=0;
 static bool ready=false;
 if(buzzerOn || (lastBuzzerSound && now-lastBuzzerSound<250) || !listening || sinceOpen<1500 || (sinceOpen>=19800 && sinceOpen<21000)){
   quietSince=burstAt=firstClap=0;ready=false;return false;
 }
 // Capture a short continuous ADC window, independent of the OLED and loop delay.
 int low=4095,high=0,secondLow=4095,secondHigh=0;
 unsigned long start=micros();
 do{
   int value=analogRead(36);
   if(value<=low){secondLow=low;low=value;}else secondLow=min(secondLow,value);
   if(value>=high){secondHigh=high;high=value;}else secondHigh=max(secondHigh,value);
 }while(micros()-start<4000);
 int amplitude=secondHigh-secondLow;
 clapPeak=max(clapPeak,amplitude);
 if(firstClap && now-firstClap>950)firstClap=0;
 if(amplitude>=1750){
   if(ready && !burstAt)burstAt=now;
   ready=false;quietSince=0;
 }else if(amplitude<650){
   if(!quietSince)quietSince=now;
   if(burstAt){
     unsigned long onset=burstAt;
     burstAt=0;
     if(now-onset<=145){
       clapPulses++;
       if(firstClap && onset-firstClap>=250 && onset-firstClap<=950){
         firstClap=0;return true;
       }
       firstClap=onset;
     }else firstClap=0;
   }
   if(now-quietSince>=120)ready=true;
 }else quietSince=0;
 return false;
}
bool alarmSilenced=false;
bool clapsArmed=false;
bool servoTest=false;
unsigned long servoTestAt=0;
void handleBox(unsigned long now){
 #if CURUPIRA_DIRECT
 while(Serial.available()){
   char c=Serial.read();
   if(c=='\n'){
     if(!synced() && clockInput.startsWith("TIME ") && clockInput.length()==15){
       long epoch=clockInput.substring(5).toInt();
       if(epoch>1700000000){timeval tv={epoch,0};settimeofday(&tv,nullptr);Serial.println("CLOCK_SET");}
     }
     if(dayKey && synced() && !waiting && !servoTest && !calibrating && clockInput==String("RESET_DEMO_COUNT ")+String(dayKey)){
       if(saveDay(0,remindedMask)){limitAt=0;routineDue=false;Serial.println("RESET_DEMO_OK");}
     }
     if(clockInput=="TEST_LID_PWM" && servoAttached){
       PIN_INPUT_ENABLE(GPIO_PIN_MUX_REG[LID_SERVO_PIN]);
       unsigned long high=pulseIn(LID_SERVO_PIN,HIGH,50000);
       Serial.printf("LID_PWM open=%d target=%d high=%lu\n",lidCommandOpen,positionUs,high);
     }
     if(clockInput=="TEST_OPEN" && servoTest && !lidCommandOpen){
       clapsArmed=false;alarmSilenced=false;commandLid(true);servoTestAt=now;Serial.println("SERVO_TEST_OPEN");
     }
     if(clockInput=="TEST_BIP" && !waiting && !servoTest && !calibrating){
       ledcWrite(BUZZER_CHANNEL,128);delay(150);ledcWrite(BUZZER_CHANNEL,0);
       lastBuzzerSound=millis();Serial.println("BIP_DONE");
     }
     if(clockInput.startsWith("CAL_") && !waiting && !servoTest)calibrateLid(clockInput);
     if(clockInput=="TEST_SERVO" && !waiting && !servoTest && !calibrating){
       servoTest=true;servoTestAt=now;Serial.println("SERVO_TEST_READY");
     }
     clockInput="";
   }else if(c!='\r' && clockInput.length()<32)clockInput+=c;
 }
 #endif
 if(calibrating)return;
 bool swipe=leftSwipe(now);
 if(swipe && lidCommandOpen && now-(servoTest?servoTestAt:openedAt)>=1500){
   clapsArmed=true;alarmSilenced=true;
 }
 if(servoTest && swipe && !lidCommandOpen){
   clapsArmed=false;alarmSilenced=false;commandLid(true);servoTestAt=now;Serial.println("SERVO_TEST_OPEN");
 }
 if(!servoTest && swipe && !waiting){
   #if CURUPIRA_DIRECT
   if(saldoVisor<0)return; // Wait for the first authenticated profile before opening a real withdrawal.
   #endif
   if(!dayKey || dailyCount>=dailyLimit){limitAt=millis();event(dayKey?"daily_limit":"clock_pending",newId(),"wisdom_schedule");return;}
   clapsArmed=false;alarmSilenced=false; confirmou=false; waiting=true; active=true; late=false; openedAt=now; occurrence=newId();
   commandLid(true);
   event("box_open",occurrence,"wisdom_gesture");
 }
 bool raw=digitalRead(27);
 if(raw!=buttonRaw){buttonRaw=raw;buttonChanged=now;}
 bool pressed=false;
 if(raw!=buttonStable && millis()-buttonChanged>=40){
   buttonStable=raw;
   pressed=!raw;
 }
 if(servoTest){
   bool clapped=doubleClap(now,clapsArmed && lidCommandOpen,now-servoTestAt);
   if(!lidCommandOpen && now-servoTestAt>=180000){servoTest=false;Serial.println("SERVO_TEST_EXPIRED");}
   if((pressed || clapped) && lidCommandOpen){
     commandLid(false);servoTest=false;
     Serial.println(pressed?"SERVO_TEST_CLOSED_BY_BUTTON":"SERVO_TEST_CLOSED_BY_CLAPS");
   }
   return;
 }
 bool clapped=doubleClap(now,clapsArmed && waiting,now-openedAt);
 if(waiting && (pressed || clapped)){
   if(!dayKey || dailyCount>=dailyLimit || !saveDay(dailyCount+1,remindedMask)){
     waiting=false;active=false;late=false;limitAt=millis();return;
   }
   routineDue=false;confirmou=true;ackAt=millis();
   if(saldoVisor>0)saldoVisor--;
   event("patient_confirmed",occurrence,pressed?"wisdom_button":"wisdom_claps");
   waiting=false;active=false;late=false;
 }
 if(waiting && !late && millis()-openedAt>=20000UL){
   late=true; event("late",occurrence,"wisdom_confirmation_timeout");
 }
}
void loop(){
 unsigned long now=millis();
 #if CURUPIRA_DIRECT
 static CloudMessage update;
 if(profileQ && xQueueReceive(profileQ,&update,0)==pdTRUE){
   JsonDocument p;
   if(!deserializeJson(p,update.text) && p["quantity"].is<int>()){
     pacienteVisor=p["patient"]|"";
     nomeVisor=p["name"]|"Medicamento";label=nomeVisor;
     saldoVisor=p["quantity"];capacity=p["capacity"]|0;
     estoqueBaixo=saldoVisor<=(p["minimum"]|0);
     lightLimit=p["lightLimit"]|0;temperatureMax=p["limit"]|NAN;
     reminderSlots=p["dailyFrequency"]|1;
     dailyLimit=label.equalsIgnoreCase("Losartana")?4:reminderSlots;
     firstMinute=-1;
     if(reminderSlots==2)firstMinute=360;
     else if(p["fixedTimes"]==true){
       String hm=p["times"][0]|"";if(hm.length()==5)firstMinute=hm.substring(0,2).toInt()*60+hm.substring(3).toInt();
     }
   }
 }
 #endif
 sampleEnvironment(now);sampleLight(now);
 if(now-lastSensor>=15){lastSensor=now;int slider=analogRead(POT_PIN);sliderPercent=map(slider,0,4095,0,100);// Require a deliberate low-to-high movement, including after boot.
  if(sliderPercent<=20){emergencyArmed=true;emergencyRaised=false;}
  if(emergencyArmed && sliderPercent>=90){
    if(!emergencyHighSince)emergencyHighSince=now;
    if(now-emergencyHighSince>=1000){
      emergencyArmed=false;
      emergencyRaised=true;
      event("emergency_requested",newId(),"wisdom_slider");
    }
  }else emergencyHighSince=0;
  if(apdsOk){proximity=apds.readProximity();proximityPeak=max(proximityPeak,proximity);}
 }
 updateDay();
 stockBars=capacity>0 && saldoVisor>0 ? min(4,(4*saldoVisor)/capacity):0;
 for(int i=0;i<4;i++)digitalWrite(stockPins[i],i<stockBars?HIGH:LOW);
 if(lastLightAt && now-lastLightAt<2000 && lightLimit>0 && lightRaw>=lightLimit){
   if(!brightSince)brightSince=now;
   if(!brightAlert && now-brightSince>=5000){brightAlert=true;event("light_high",newId(),"wisdom_light");}
 }else{brightSince=0;if(brightAlert && (!lightLimit || lightRaw<lightLimit*0.9)){brightAlert=false;event("light_normal",newId(),"wisdom_light");}}
 handleBox(now);
 if(lidCommandOpen && !waiting && !servoTest && !calibrating)commandLid(false);
 updateLidSound(millis(),lidCommandOpen && ((waiting && late && !alarmSilenced) ||
               (servoTest && !alarmSilenced && millis()-servoTestAt>=20000UL)));
 if(confirmou && millis()-ackAt>=5000)confirmou=false;
 if(visorOk && now-ultimaTela>=250){
   ultimaTela=now;
   visor.clearDisplay();visor.setTextSize(1);visor.setTextColor(SSD1306_WHITE);visor.setCursor(0,0);
   String faixa=nomeVisor;
   if(faixa.length()>21){faixa+="   ";unsigned i=(now/400)%faixa.length();faixa=(faixa+faixa).substring(i,i+21);}
   visor.println(faixa);
   if(late){visor.cp437(true);visor.setTextSize(2);visor.print("ATEN");visor.write(128);visor.print("A");visor.print("O");visor.drawPixel(62,0,SSD1306_WHITE);visor.drawPixel(63,0,SSD1306_WHITE);visor.println();visor.setTextSize(1);}
   if(calibrating){visor.println("Calibracao da tampa");visor.printf("Posicao: %d us",positionUs);}
   else if(servoTest){visor.println("Teste do servo");visor.println(lidCommandOpen?(clapsArmed?"Bata 2 palmas":"Botao ou novo gesto"):"Direita p/ esquerda");}
   else if(waiting){
     if(!late)visor.println("Caixa aberta");
     visor.println(late?"Prazo esgotado":"Botao ou 2 palmas");
     if(!late)visor.printf("Restam %lu s",(20000UL-min(20000UL,millis()-openedAt)+999)/1000);
   }else if(confirmou){
     visor.println("Tomada informada");
     visor.println("Quantidade: 1 unidade");
     if(saldoVisor>=0)visor.printf("Estoque: %d un.\n",saldoVisor);
   }else{
     String hello=pacienteVisor.length()?String("Oi, ")+pacienteVisor+"!":"Ola, tudo bem?";
     if(hello.length()>21){hello+="   ";unsigned i=(now/400)%hello.length();hello=(hello+hello).substring(i,i+21);}
     visor.println(hello);
     if(synced()){
       time_t local=time(nullptr)-10800; struct tm brasilia; gmtime_r(&local,&brasilia);
       char hora[24]; strftime(hora,sizeof(hora),"%d/%m/%Y %H:%M:%S",&brasilia);visor.println(hora);
     }else visor.println("Sincronizando hora");
     if(!dayKey)visor.println("Aguardando relogio");
     else if(limitAt && now-limitAt<5000)visor.println("Limite diario");
     else if(routineDue)visor.println("Lembrete: abra caixa");
     else if(brightAlert)visor.println("Luz forte: verifique");
     else if(estoqueBaixo)visor.println("Comprar remedio");
     else visor.printf("%d/%d  %s",dailyCount,dailyLimit,dailyCount>=dailyLimit?"Concluido":"ABRA A CAIXA");
   }
   visor.display();
 }
 if(now-lastClimate>=3000){lastClimate=now;if(htuOk){float t=htu.readTemperature(),h=htu.readHumidity();temperature=(isfinite(t)&&t>=-40&&t<=125)?t:NAN;humidity=(isfinite(h)&&h>=0&&h<=100)?h:NAN;}
  if(isfinite(temperature)&&isfinite(temperatureMax)&&temperature>temperatureMax){if(!highAt)highAt=now;if(!thermalAlert&&now-highAt>=60000){thermalAlert=true;event("temperature_high","","wisdom_htu21d");}}
  else {highAt=0;if(thermalAlert&&isfinite(temperature)&&(isnan(temperatureMax)||temperature<=temperatureMax-1)){thermalAlert=false;event("temperature_normal","","wisdom_htu21d");}}
 }
 if(synced()&&enabled&&scheduleTime.length()){time_t stamp=time(nullptr);struct tm tmNow;localtime_r(&stamp,&tmNow);int day=(tmNow.tm_year+1900)*10000+(tmNow.tm_mon+1)*100+tmNow.tm_mday;char hm[6];snprintf(hm,sizeof(hm),"%02d:%02d",tmNow.tm_hour,tmNow.tm_min);if(scheduleTime==hm&&lastDay!=day){lastDay=day;prefs.putInt("lastDay",day);startReminder();}}
 if(late)rgb(255,0,0);else if(routineDue&&!waiting)rgb(0,0,(now/450)%2?255:0);else rgb(0,0,255);
 #if !CURUPIRA_DIRECT
 while(Serial.available()){
   char ch=Serial.read();
   if(ch==10){
     if(clockInput.startsWith("PATIENT "))pacienteVisor=clockInput.substring(8);
     if(clockInput.startsWith("NAME ") && clockInput.length()>5){nomeVisor=clockInput.substring(5);label=nomeVisor;}
     if(clockInput.startsWith("FULL "))capacity=clockInput.substring(5).toInt();
     if(clockInput.startsWith("LIGHT "))lightLimit=clockInput.substring(6).toInt();
     if(clockInput.startsWith("BAL "))saldoVisor=clockInput.substring(4).toInt();
     if(clockInput.startsWith("FIRST "))firstMinute=clockInput.substring(6).toInt();
     if(dayKey && synced() && clockInput==String("RESET_DEMO_COUNT ")+String(dayKey)){
       if(saveDay(0,remindedMask)){waiting=false;active=false;late=false;confirmou=false;limitAt=0;routineDue=false;Serial.println("RESET_DEMO_OK");}
     }
     if(clockInput=="FREQ 1")reminderSlots=1;
     if(clockInput=="FREQ 2")reminderSlots=2;
     if(clockInput=="CAP 1")dailyLimit=1;
     if(clockInput=="CAP 2")dailyLimit=2;
     if(clockInput=="CAP 4")dailyLimit=4;
     if(clockInput=="STOCK LOW")estoqueBaixo=true;
     if(clockInput=="STOCK OK")estoqueBaixo=false;
     if(clockInput.startsWith("TIME ") && clockInput.length()==15){
       long seconds=clockInput.substring(5).toInt();
       if(seconds>1700000000){timeval tv={seconds,0};settimeofday(&tv,nullptr);Serial.println("Relogio USB sincronizado");}
     }
     clockInput="";
   }else if(ch!=13 && clockInput.length()<90)clockInput+=ch;
 }
 #endif
 if(now-lastStatus>=5000){lastStatus=now;JsonDocument d;d["deviceId"]="box-01";d["profile"]="wisdom_single";d["visorOk"]=visorOk;d["nomeVisor"]=nomeVisor;d["pacienteVisor"]=pacienteVisor;d["saldoVisor"]=saldoVisor;d["dailyCount"]=dailyCount;d["dailyLimit"]=dailyLimit;d["clockSynced"]=synced();d["configRevision"]=revision;d["queueDropped"]=dropped;d["temperatureSimulated"]=false;d["apdsOk"]=apdsOk;d["htuOk"]=htuOk;d["proximity"]=proximity;d["proximityPeak"]=proximityPeak;proximityPeak=0;if(lastLightAt && now-lastLightAt<2000)d["lightRaw"]=lightRaw;else d["lightRaw"]=nullptr;d["brightAlert"]=brightAlert;d["soundRaw"]=soundLevel;d["clapPulses"]=clapPulses;d["clapPeak"]=clapPeak;clapPeak=0;d["sliderPercent"]=sliderPercent;d["emergencyRaised"]=emergencyRaised;d["noiseActive"]=noiseActive;d["movedRecently"]=movedRecently;d["accelOk"]=accelValid;if(accelValid){d["tiltDegrees"]=tiltDegrees;d["tiltAlert"]=tiltAlert;d["ax"]=axes[0];d["ay"]=axes[1];d["az"]=axes[2];}d["stockBars"]=stockBars;if(capacity>0 && saldoVisor>=0)d["stockPercent"]=min(100.0f,100.0f*saldoVisor/capacity);d["capacity"]=capacity;d["lightLimit"]=lightLimit;d["brightness"]=brightness;d["rgbInverted"]=rgbInverted;d["reminderActive"]=active;d["late"]=late;
  if(isfinite(temperature))d["temperatureC"]=temperature;else d["temperatureC"]=nullptr;if(isfinite(humidity))d["humidityPct"]=humidity;else d["humidityPct"]=nullptr;
  #if CURUPIRA_DIRECT
  static float readings[12]={};static int pos=0;
  readings[pos++%12]=isfinite(temperature)?temperature:NAN;
  float total=0;int valid=0;
  for(int i=0;i<min(pos,12);i++)if(isfinite(readings[i])){total+=readings[i];valid++;}
  if(valid){d["temperatureMean"]=total/valid;d["temperatureHigh"]=isfinite(temperatureMax)&&total/valid>temperatureMax;}
  #endif
  String payload;serializeJson(d,payload);Serial.println(payload);
#if CURUPIRA_DIRECT
  putCloud(statusQ,payload,true);
#endif
 }
 delay(5);
}

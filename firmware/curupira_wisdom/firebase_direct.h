#pragma once
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include "firebase_ca.h"
#ifndef FIREBASE_WEB_KEY
#define FIREBASE_WEB_KEY ""
#endif
#ifndef FIREBASE_DEVICE_EMAIL
#define FIREBASE_DEVICE_EMAIL ""
#endif
#ifndef FIREBASE_DEVICE_PASSWORD
#define FIREBASE_DEVICE_PASSWORD ""
#endif
#ifndef WIFI_ALTERNATE_SSID
#define WIFI_ALTERNATE_SSID CURUPIRA_WIFI_SSID
#endif
static const String firebaseRoot="https://curupiracare-default-rtdb.firebaseio.com/alertas/curupira_med/box_01/direto/";
#ifndef FIREBASE_TRIAL_TOKEN
#define FIREBASE_TRIAL_TOKEN ""
#endif
static String idToken;
static unsigned long signedAt;
static QueueHandle_t eventQ,statusQ,profileQ;
struct CloudMessage{char text[3072];};
static void putCloud(QueueHandle_t q,const String& value,bool latest){
  CloudMessage m{};
  if(!q || value.length()>=sizeof(m.text)){dropped++;return;}
  value.toCharArray(m.text,sizeof(m.text));
  if(latest)xQueueOverwrite(q,&m);
  else if(xQueueSend(q,&m,0)!=pdTRUE)dropped++;
}
static int requestJson(const String& url,const char* method,const String& data,String& response,String* etag=nullptr,const String& match=""){
  WiFiClientSecure tls;tls.setCACert(firebaseRoots);tls.setHandshakeTimeout(12);
  HTTPClient http;
  if(!http.begin(tls,url))return -1;
  http.setTimeout(10000);http.setConnectTimeout(10000);
  http.addHeader("Content-Type","application/json");
  const char* keys[]={"ETag"};
  if(etag){http.collectHeaders(keys,1);http.addHeader("X-Firebase-ETag","true");}
  if(match.length())http.addHeader("if-match",match);
  int code=http.sendRequest(method,data);
  if(code<0){char reason[120]={};int err=tls.lastError(reason,sizeof(reason));Serial.printf("RTDB transport=%d tls=%d %s rssi=%d\n",code,err,reason,WiFi.RSSI());}
  response=code>0?http.getString():String();
  if(etag)*etag=http.header("ETag");
  http.end();return code;
}
static bool loginDevice(){
  if(idToken.length() && millis()-signedAt<3000000)return true;
  if(!strlen(FIREBASE_WEB_KEY)||!strlen(FIREBASE_DEVICE_EMAIL)||!strlen(FIREBASE_DEVICE_PASSWORD)){
    idToken=FIREBASE_TRIAL_TOKEN;return idToken.length()>0;
  }
  JsonDocument auth;auth["email"]=FIREBASE_DEVICE_EMAIL;auth["password"]=FIREBASE_DEVICE_PASSWORD;auth["returnSecureToken"]=true;
  String payload,reply;serializeJson(auth,payload);
  if(requestJson(String("https://identitytoolkit.googleapis.com/v1/accounts:signInWithPassword?key=")+FIREBASE_WEB_KEY,"POST",payload,reply)!=200)return false;
  auth.clear();if(deserializeJson(auth,reply))return false;
  idToken=auth["idToken"]|"";signedAt=millis();return idToken.length()>0;
}
static int db(const String& path,const char* method,const String& data,String& result,String* etag=nullptr,const String& match=""){
  int code=requestJson((path.length()?firebaseRoot+path:firebaseRoot.substring(0,firebaseRoot.length()-1))+".json?auth="+idToken,method,data,result,etag,match);
  if(code!=200){static unsigned long lastError=0;if(!lastError || millis()-lastError>10000){Serial.printf("RTDB %s status=%d heap=%u\n",method,code,ESP.getFreeHeap());lastError=millis();}}
  if(code==401)idToken="";return code;
}
static bool publishEvent(const CloudMessage& m){
  JsonDocument e;if(deserializeJson(e,m.text))return false;
  String id=e["id"].as<String>(),reply;
  // A stable event key also covers a retry after a lost HTTP response.
  if(db("events/"+id,"PUT",m.text,reply)!=200)return false;
  if(e["type"]!="patient_confirmed")return true;
  String tag;
  if(db("profile","GET","",reply,&tag)!=200)return false;
  JsonDocument profile;if(deserializeJson(profile,reply)||!profile["quantity"].is<int>())return false;
  if(profile["lastDose"]==id)return true;
  profile["quantity"]=max(0,profile["quantity"].as<int>()-1);
  profile["lastDose"]=id;
  String body;serializeJson(profile,body);
  return db("profile","PUT",body,reply,nullptr,tag)==200;
}
static void firebaseWorker(void*){
  CloudMessage m{};
  unsigned long lastProfile=0,lastWifi=0;
  bool alternate=false;
  int previousStatus=-1;
  unsigned long lastClockAttempt=0;
  for(;;){
    int status=WiFi.status();
    if(status!=previousStatus){
      Serial.printf("WIFI status=%d\n",status);
      previousStatus=status;lastClockAttempt=0;
    }
    if(status==WL_CONNECTED && !synced() && (!lastClockAttempt || millis()-lastClockAttempt>30000)){
      configTime(-10800,0,"pool.ntp.org","time.google.com","time.cloudflare.com");
      lastClockAttempt=millis();
    }
    if(WiFi.status()!=WL_CONNECTED && millis()-lastWifi>20000){
      lastWifi=millis();alternate=!alternate;
      WiFi.begin(alternate?WIFI_ALTERNATE_SSID:CURUPIRA_WIFI_SSID,CURUPIRA_WIFI_PASSWORD);
    }
    if(WiFi.status()==WL_CONNECTED && synced() && loginDevice()){
      String reply;
      if(xQueuePeek(eventQ,&m,0)==pdTRUE){
        if(publishEvent(m))xQueueReceive(eventQ,&m,0);
        else vTaskDelay(pdMS_TO_TICKS(1000));
      }
      if(!lastProfile||millis()-lastProfile>=4000){
        if(db("profile","GET","",reply)==200 && reply.startsWith("{"))putCloud(profileQ,reply,true);
        lastProfile=millis();
      }
      if(xQueueReceive(statusQ,&m,0)==pdTRUE){
        JsonDocument d;if(!deserializeJson(d,m.text)){
          d["receivedMs"][".sv"]="timestamp";
          String body;serializeJson(d,body);
          // One atomic write updates the live state and appends its historical sample.
          JsonDocument patch;patch["device"]=d;
          String sampleKey=String((unsigned long)time(nullptr))+"-"+String(millis());
          patch["telemetry/"+sampleKey]=d;
          body="";serializeJson(patch,body);db("","PATCH",body,reply);
        }
      }
    }
    vTaskDelay(pdMS_TO_TICKS(250));
  }
}

#pragma once
// Copie como config.local.h e preencha somente no seu computador.
#define CURUPIRA_WIFI_SSID "SUA_REDE"
#define CURUPIRA_WIFI_PASSWORD "SUA_SENHA"
// IPv4 do notebook que executa o Mosquitto, nunca localhost/127.0.0.1.
#define CURUPIRA_MQTT_HOST "192.168.1.100"
#define CURUPIRA_MQTT_PORT 1884

// Firebase Authentication da caixa (provedor e-mail/senha).
// O usuário deve ter a custom claim curupira_box com o valor box_01.
#define FIREBASE_WEB_KEY ""
#define FIREBASE_DEVICE_EMAIL ""
#define FIREBASE_DEVICE_PASSWORD ""
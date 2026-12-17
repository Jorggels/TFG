#ifndef CREDENTIALS_H
#define CREDENTIALS_H


#define PROYECTO  "TFG"

// Credenciales del WiFi.
#define WIFI_NAME       "iPhone_de_Jorge_(3)"//"SBC"
#define WIFI_PASSWORD   "123456789"//"SBCwifi$"

// Credenciales de ThingsBoard.
#define THINGSBOARD_SERVER  "mqtt://thingsboard.cloud"//"mqtt://demo.thingsboard.io"
#define THINGSBOARD_TOKEN   "w8YKnDVj0GrY6lkNHuSh"//"op1lwlqs05j3sn1jp5ql"

// Credenciales de Telegram y el bot.
#define TELEGRAM_SERVER "https://api.telegram.org"
#define BOT_TOKEN       "6833756068:AAF25jmIK1dkjU9L5-cpm7AcREhZ9IjYehg"
#define BOT_CHAT_ID     6269757279  // Id del chat dónde recibiremos los mensajes del bot.
#define BOT_URL         TELEGRAM_SERVER "/bot" BOT_TOKEN   // A falta del método.

#endif
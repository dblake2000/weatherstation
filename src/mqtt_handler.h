#ifndef _MQTT_H
#define _MQTT_H 1

#include <WiFi.h>
#include <PubSubClient.h>

// Environment Variables - defined in main or secrets file
extern const char* ssid;
extern const char* password;
extern const char* mqtt_server;
extern const int mqtt_port;
extern const char* subtopic[];

// Function Prototypes
void initMQTT(void);
void MQTT_ConnectFunction(void);
void vLOOPFunction(void);
void vUpdateFunction(void); // To be implemented in main for sensor polling
void checkHEAP(const char* Name);

// Global Instances
extern WiFiClient espClient;
extern PubSubClient mqtt;

// Task Handles
extern TaskHandle_t xMQTT_Connect;
extern TaskHandle_t xLOOPHandle;
extern TaskHandle_t xUpdateHandle;

#endif
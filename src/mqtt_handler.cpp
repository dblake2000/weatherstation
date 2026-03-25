#include "mqtt_handler.h"
#include <time.h>

//############ VARIABLES ################ 
static char deviceName[50] = "Metro-Metrics_Station"; // Hardware Name from Report 

//############## MQTT CONNECT TASK #################### 
void MQTT_Connect(void * pvParameters) {
    configASSERT(((uint32_t) pvParameters) == 1);
    
    for (;;) {
        vTaskDelay(5000 / portTICK_PERIOD_MS);

        while (!mqtt.connected()) {        
            char clientID[50] = {0}; 
            
            // Generate unique Client ID for Metro-Metrics
            time_t t;
            srand((unsigned) time(&t));
            snprintf(clientID, sizeof(clientID), "IOT_%s_%d", deviceName, rand() % 5000);        
            
            Serial.printf("\nAttempting MQTT Connection: %s...", clientID);      

            if (mqtt.connect(clientID)) { 
                Serial.println("\n***** MQTT CONNECTED! *****\n");             
                
                // Subscribe to control topics if defined
                // mqtt.subscribe("metro/metrics/control");
                break;
            } 
            else {
                Serial.printf("Failed (State: %d), retrying in 10s\n", mqtt.state());   
                vTaskDelay(10000 / portTICK_PERIOD_MS);
            }
        }   
        vTaskDelay(5000 / portTICK_PERIOD_MS);
    }
}

//############## MQTT LOOP TASK #################### 
void vLOOP(void * pvParameters) {
    configASSERT(((uint32_t) pvParameters) == 1);     
    for(;;) {
        mqtt.loop();           
        vTaskDelay(300 / portTICK_PERIOD_MS);  
    }
}

//############## INITIALIZATION #################### 
void initMQTT(void) { 
    Serial.printf("\nInitializing MQTT on %s:%d\n", mqtt_server, mqtt_port); 
    mqtt.setServer(mqtt_server, mqtt_port);
    // callback function should be defined in your main.ino
    // mqtt.setCallback(callback); 
    
    mqtt.setBufferSize(2048); // Large enough for sensor JSON payloads
    mqtt.setKeepAlive(15);
    mqtt.setSocketTimeout(15);    

    MQTT_ConnectFunction();  
    vLOOPFunction();  
}

//############## TASK CREATION #################### 
void MQTT_ConnectFunction(void) {
    xTaskCreatePinnedToCore(MQTT_Connect, "MQTT_CONN", 4096, (void*)1, 8, &xMQTT_Connect, 1);
}

void vLOOPFunction(void) {
    xTaskCreatePinnedToCore(vLOOP, "MQTT_LOOP", 8192, (void*)1, 15, &xLOOPHandle, 1);
}

//############## UTILITIES #################### 
void checkHEAP(const char* Name) {
    Serial.printf("\n ==> %s | HEAP: %u BYTES | STACK: %u BYTES\n", 
                  Name, xPortGetFreeHeapSize(), uxTaskGetStackHighWaterMark(NULL) * 4);
}
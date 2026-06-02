#include "../runtime/runtime.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mosquitto.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>

static pthread_t device_thread;
static int device_running = 1;
static int relay_state = 0;

extern struct mosquitto *mqtt_client;
extern int mqtt_connected;

void* device_simulator(void *arg) {
    srand(time(NULL));
    
    while (device_running) {
        if (mqtt_connected) {
            float temp = 18.0f + ((float)rand() / RAND_MAX) * 15.0f;
            float humidity = 22.0f + ((float)rand() / RAND_MAX) * 58.0f;
            
            char payload[256];
            snprintf(payload, sizeof(payload),
                     "{\"temp\":%.1f,\"humidity\":%.1f,\"relay\":%d}",
                     temp, humidity, relay_state);
            
            printf("[Device] Publishing: %s\n", payload);
            mosquitto_publish(mqtt_client, NULL, "/device/sensor/data", strlen(payload), payload, 0, false);
        }
        sleep(1);
    }
    return NULL;
}

int main() {
    printf("=== MQTT IoT Demo - Native Layer ===\n");
    printf("Starting virtual device simulator...\n");
    
    mosquitto_lib_init();
    pthread_create(&device_thread, NULL, device_simulator, NULL);
    
    printf("Native layer initialized. Waiting for tsn-compiled UI...\n");
    pthread_join(device_thread, NULL);
    
    mosquitto_lib_cleanup();
    return 0;
}
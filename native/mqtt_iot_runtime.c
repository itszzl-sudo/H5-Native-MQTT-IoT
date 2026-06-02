#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <mosquitto.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>

// NaN-boxing constants
#define UNDEFINED 0x7FFF800000000001ULL
#define NULL_VAL  0x7FFF800000000002ULL
#define TRUE      0x7FFF000000000001ULL
#define FALSE     0x7FFF000000000000ULL
#define STRING_TAG 0x7FFC000000000000ULL

static inline uint64_t bits_to_val(uint64_t bits) {
    return *(double*)&bits;
}

static inline uint64_t val_to_bits(double val) {
    return *(uint64_t*)&val;
}

// Global MQTT client
static struct mosquitto *mqtt_client = NULL;
static int mqtt_connected = 0;
static pthread_t device_thread;
static int device_running = 1;
static int relay_state = 0;

// Callback dispatcher
static void (*mqtt_callback_dispatcher)(uint64_t, uint64_t, uint64_t) = NULL;

void js_set_callback_dispatcher(uint64_t dispatcher) {
    mqtt_callback_dispatcher = (void (*)(uint64_t, uint64_t, uint64_t))dispatcher;
}

// MQTT message callback
void on_mqtt_message(struct mosquitto *mosq, void *userdata, const struct mosquitto_message *message) {
    char payload[256];
    memcpy(payload, message->payload, message->payloadlen);
    payload[message->payloadlen] = '\0';
    
    printf("[MQTT] Received: %s = %s\n", message->topic, payload);
    
    if (mqtt_callback_dispatcher) {
        uint64_t topic_val = bits_to_val(STRING_TAG | (uint64_t)message->topic);
        uint64_t payload_val = bits_to_val(STRING_TAG | (uint64_t)payload);
        mqtt_callback_dispatcher(0, topic_val, payload_val);
    }
}

// DOM API (minimal implementation - no actual rendering)
uint64_t js_dom_create_element(const char *tag) {
    printf("[DOM] createElement: %s\n", tag);
    return bits_to_val(1); // Return fake element ID
}

uint64_t js_dom_get_element_by_id(const char *id) {
    printf("[DOM] getElementById: %s\n", id);
    return bits_to_val(1);
}

uint64_t js_dom_create_text_node(const char *text) {
    printf("[DOM] createTextNode: %s\n", text);
    return bits_to_val(2);
}

uint64_t js_dom_append_child(uint64_t parent, uint64_t child) {
    printf("[DOM] appendChild: %lu <- %lu\n", (unsigned long)parent, (unsigned long)child);
    return bits_to_val(parent);
}

void js_dom_set_attribute(uint64_t elem, const char *name, const char *value) {
    printf("[DOM] setAttribute: elem=%lu, %s=%s\n", (unsigned long)elem, name, value);
}

void js_dom_set_text_content(uint64_t elem, const char *text) {
    printf("[DOM] textContent: elem=%lu, %s\n", (unsigned long)elem, text);
}

void js_dom_set_value(uint64_t elem, const char *value) {
    printf("[DOM] value: elem=%lu, %s\n", (unsigned long)elem, value);
}

void js_dom_add_event_listener(uint64_t elem, uint64_t event_type, uint64_t callback_id) {
    printf("[DOM] addEventListener: elem=%lu, type=%lu, callback=%lu\n",
           (unsigned long)elem, (unsigned long)event_type, (unsigned long)callback_id);
}

void js_dom_main_loop() {
    printf("[DOM] mainLoop started (simulated, press Ctrl+C to exit)\n");
    while (1) {
        mosquitto_loop(mqtt_client, 1000, 1);
    }
}

// MQTT API
uint64_t js_mqtt_connect(const char *broker, const char *client_id) {
    printf("[MQTT] Connecting to %s as %s\n", broker, client_id);
    
    mosquitto_lib_init();
    mqtt_client = mosquitto_new(client_id, true, NULL);
    
    if (!mqtt_client) {
        fprintf(stderr, "Error: Out of memory.\n");
        return bits_to_val(0);
    }
    
    mosquitto_message_callback_set(mqtt_client, on_mqtt_message);
    
    if (mosquitto_connect(mqtt_client, broker, 1883, 60)) {
        fprintf(stderr, "Unable to connect.\n");
        return bits_to_val(0);
    }
    
    mqtt_connected = 1;
    return bits_to_val(1); // Return connection handle
}

void js_mqtt_disconnect(uint64_t conn) {
    printf("[MQTT] Disconnecting...\n");
    if (mqtt_client) {
        mosquitto_disconnect(mqtt_client);
        mosquitto_destroy(mqtt_client);
        mqtt_client = NULL;
    }
    mqtt_connected = 0;
    mosquitto_lib_cleanup();
}

void js_mqtt_subscribe(uint64_t conn, const char *topic, uint64_t callback_id) {
    printf("[MQTT] Subscribe: %s (callback=%lu)\n", topic, (unsigned long)callback_id);
    if (mqtt_client) {
        mosquitto_subscribe(mqtt_client, NULL, topic, 0);
    }
}

void js_mqtt_publish(uint64_t conn, const char *topic, const char *payload) {
    printf("[MQTT] Publish: %s = %s\n", topic, payload);
    if (mqtt_client) {
        mosquitto_publish(mqtt_client, NULL, topic, strlen(payload), payload, 0, false);
    }
}

// Virtual device simulation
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
    
    pthread_create(&device_thread, NULL, device_simulator, NULL);
    
    printf("Native layer initialized. Waiting for tsn-compiled UI...\n");
    
    // In real usage, this would be called by js_dom_main_loop()
    // For demo, we keep running the device simulator
    pthread_join(device_thread, NULL);
    
    return 0;
}
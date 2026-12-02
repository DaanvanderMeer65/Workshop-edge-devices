#include <Arduino.h>
#include "painlessMesh.h"
#include <ArduinoJson.h>

#define MESH_PREFIX "ESP32_MESH"        // Vul hier de naam van je mesh-netwerk in. Zorg dat deze naam hetzelfde is voor alle ESP32's in het mesh-netwerk.
#define MESH_PASSWORD "MeshPassword123" // Vul hier het wachtwoord van je mesh-netwerk in. Zorg dat dit hetzelfde is voor alle ESP32's in het mesh-netwerk.
#define MESH_PORT 5555
#define WIFI_CHANNEL 6

// Node configuratie
// Pas deze waarden per ESP32 aan.

// ESP32_1:
#define NODE_NAME "ESP32_1"                 // Vul hier de naam van je node in. Zorg dat deze naam uniek is voor elke ESP32 in het mesh-netwerk.
#define SENSOR_NAME "DHT22"                 // Vul hier de naam van je sensor in
#define MEASUREMENT_TYPE_TEMP "temperature" // Vul hier het type meting in dat je wilt doorsturen naar de website. Bijvoorbeeld: "temperature", "humidity", "light", enzovoort. Maak er eventueel een tweede type aan als je meerdere types wilt doorsturen naar de website.
#define MEASUREMENT_TYPE_HUMIDITY "humidity"
float testTemperature = 22.5; // Vervang dit door de echte sensoruitlezing.
float testHumidity = 55.0;    // Vervang dit door de echte sensor

/*
ESP32_2:
#define NODE_NAME       "ESP32_2"
#define SENSOR_NAME     "anemometer"
#define MEASUREMENT_TYPE "wind_speed"
#define TEST_VALUE      55

ESP32_3:
#define NODE_NAME       "ESP32_3"
#define SENSOR_NAME     "luxsensor"
#define MEASUREMENT_TYPE "lux"
#define TEST_VALUE      450
*/

const unsigned long SEND_INTERVAL = 5000;
unsigned long lastSend = 0;

Scheduler userScheduler;
painlessMesh mesh;

void readSensorValue()
{
    // Vervang dit door de echte sensoruitlezing.

    testTemperature = 22.5;
    testHumidity = 55.0;
}

void sendSensorData()
{
    float value = readSensorValue();

    JsonDocument doc;

    doc["node"] = NODE_NAME;
    doc["sensor"] = SENSOR_NAME;
    doc["type"] = MEASUREMENT_TYPE_TEMP;
    doc["value"] = value;

    String message;

    serializeJson(doc, message);

    Serial.println("Verstuurd bericht:");
    Serial.println(message);

    // Verstuur naar het mesh-netwerk.
    mesh.sendBroadcast(message);
}

void setup()
{
    Serial.begin(115200);

    mesh.setDebugMsgTypes(
        ERROR | STARTUP | CONNECTION);

    mesh.init(
        MESH_PREFIX,
        MESH_PASSWORD,
        &userScheduler,
        MESH_PORT,
        WIFI_AP_STA,
        WIFI_CHANNEL);

    // Instellen als normale mesh-node.
    mesh.setRoot(false);
    mesh.setContainsRoot(true);

    Serial.println("Sensor-node gestart.");
    Serial.print("Node: ");
    Serial.println(NODE_NAME);
}

void loop()
{
    mesh.update();

    unsigned long now = millis();

    if (now - lastSend >= SEND_INTERVAL)
    {
        lastSend = now;
        sendSensorData();
    }
}

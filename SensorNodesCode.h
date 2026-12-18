#include <Arduino.h>
#include <painlessMesh.h>
#include <ArduinoJson.h>

#define MESH_PREFIX "ESP32_MESH"        // Vul hier de naam van je mesh-netwerk in. Zorg dat deze naam hetzelfde is voor alle ESP32's in het mesh-netwerk.
#define MESH_PASSWORD "MeshPassword123" // Vul hier het wachtwoord van je mesh-netwerk in. Zorg dat dit hetzelfde is voor alle ESP32's in het mesh-netwerk.
#define MESH_PORT 5555

// Node configuratie
// Pas deze waarden per ESP32 aan.

// ESP32_1:
#define NODE_NAME "ESP32_1" // Vul hier de naam van je node in. Zorg dat deze naam uniek is voor elke ESP32 in het mesh-netwerk.
#define SENSOR_NAME "DHT22" // Vul hier de naam van je sensor in. Maak meerdere variabelen aan als je meerdere sensoren hebt op dezelfde node/esp32
/*
ESP32_2:
#define NODE_NAME       "ESP32_2"
#define SENSOR_NAME     "anemometer"

ESP32_3:
#define NODE_NAME       "ESP32_3"
#define SENSOR_NAME     "luxsensor"
*/

// vervang dit door de echte sensoruitlezing.
float testMeasurement;

const unsigned long SEND_INTERVAL = 3000;
unsigned long lastSend = 0;

Scheduler userScheduler;
painlessMesh mesh;

void readSensorValue()
{
    // Vervang dit door de echte sensoruitlezing.
    testMeasurement = 22.5;
}

void receivedCallback(uint32_t from, String &msg)
{
    Serial.printf("Message from node %u: %s\n", from, msg.c_str());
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
        MESH_PORT);

    // Instellen als normale mesh-node.
    mesh.setRoot(false);
    mesh.onReceive(&receivedCallback);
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
        readSensorValue();
    }
}

#include <Arduino.h>
#include "painlessMesh.h"
#include <WiFiClient.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

#define MESH_PREFIX "ESP32_MESH"        // Vul hier de naam van je mesh-netwerk in. Je kan hiervoor je groepsnaam gebruiken
#define MESH_PASSWORD "MeshPassword123" // Vul hier het wachtwoord van je mesh-netwerk in. Je kan hiervoor een willekeurig wachtwoord gebruiken.
#define MESH_PORT 5555
#define WIFI_CHANNEL 6

#define WIFI_SSID "JOUW_WIFI_NAAM"           // Vul hier de naam van je wifi-netwerk in.
#define WIFI_PASSWORD "JOUW_WIFI_WACHTWOORD" // Vul hier het wachtwoord van je wifi-netwerk in.

// Vul hier het IP-adres van de website in.
IPAddress MQTT_BROKER(1, 2, 3, 4); // Vervang dit door het IP-adres van de website

#define MQTT_PORT 1883
// Het aantal topics dat je gebruikt is afhankelijk van het aantal meettypes dat je wilt doorsturen naar de website. Dus 1 topic voor temperatuur, 1 topic voor luchtvochtigheid, 1 topic voor lichtintensiteit, enzovoort.
#define MQTT_TOPIC "mesh/{groepsnaam}/{meettype}" // Vul voor groepsnaam de naam van je groep in en voor meettype de naam van de meettype in, bijvoorbeeld: mesh/groep1/temperatuur
// De structuur van het JSON-bericht dat je naar de website stuurt is als volgt en is hetzelfde voor alle meettypes:
// {
//   "value": 0.0, // De meetwaarde van de sensor
// }

Scheduler userScheduler;
painlessMesh mesh;

WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);

unsigned long lastMqttAttempt = 0;
const unsigned long MQTT_RETRY_INTERVAL = 5000;

void reconnectMQTT()
{
    if (mqttClient.connected())
        return;

    if (millis() - lastMqttAttempt < MQTT_RETRY_INTERVAL)
        return;

    lastMqttAttempt = millis();

    if (mesh.getStationIP() == IPAddress(0, 0, 0, 0))
    {
        Serial.println("Nog geen wifi-verbinding.");
        return;
    }

    Serial.println("Verbinden met MQTT...");

    if (mqttClient.connect("ESP32_Coordinator"))
        Serial.println("MQTT verbonden.");
    else
    {
        Serial.print("MQTT fout: ");
        Serial.println(mqttClient.state());
    }
}

void receivedCallback(uint32_t from, String &msg)
{
    Serial.printf("Bericht ontvangen van %u\n", from);
    Serial.println(msg);

    JsonDocument doc;

    DeserializationError error = deserializeJson(doc, msg);

    if (error)
    {
        Serial.println("Ongeldig JSON-bericht.");
        return;
    }

    if (doc["node"].isNull() ||
        doc["sensor"].isNull() ||
        doc["value"].isNull())
    {
        Serial.println("Verplichte velden ontbreken.");
        return;
    }

    const char *nodeName = doc["node"];
    const char *sensorName = doc["sensor"];

    if (strlen(nodeName) == 0 ||
        strlen(sensorName) == 0)
    {
        Serial.println("Node of sensor heeft geen naam.");
        return;
    }

    if (!doc["value"].is<float>() &&
        !doc["value"].is<int>())
    {
        Serial.println("Meetwaarde is geen getal.");
        return;
    }

    if (mqttClient.connected())
    {
        bool success = mqttClient.publish(
            MQTT_TOPIC,
            msg.c_str());

        if (success)
            Serial.println("Bericht doorgestuurd naar MQTT.");
        else
            Serial.println("Publiceren naar MQTT mislukt.");
    }
}

void setup()
{
    Serial.begin(115200);

    mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
    mqttClient.setSocketTimeout(2);

    mesh.setDebugMsgTypes(
        ERROR | STARTUP | CONNECTION);

    mesh.init(
        MESH_PREFIX,
        MESH_PASSWORD,
        &userScheduler,
        MESH_PORT,
        WIFI_AP_STA,
        WIFI_CHANNEL);

    mesh.stationManual(
        WIFI_SSID,
        WIFI_PASSWORD);

    mesh.setRoot(true);
    mesh.setContainsRoot(true);

    mesh.onReceive(&receivedCallback);

    Serial.println("Coördinator gestart.");
}

void loop()
{
    mesh.update();

    reconnectMQTT();

    if (mqttClient.connected())
        mqttClient.loop();
}

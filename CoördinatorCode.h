#include <Arduino.h>
#include <painlessMesh.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

const char *GROUP_NAME = "groep1"; // Vul hier de naam van je groep in. Zorg dat deze naam hetzelfde is voor alle ESP32's in het mesh-netwerk.

const char *MESH_PREFIX = "ESP32_MESH";        // Vul hier de naam van je mesh-netwerk in. Je kan hiervoor je groepsnaam gebruiken
const char *MESH_PASSWORD = "MeshPassword123"; // Vul hier het wachtwoord van je mesh-netwerk in. Je kan hiervoor een willekeurig wachtwoord gebruiken.
const int MESH_PORT = 5555;
<<<<<<< HEAD
== == == =
             const int WIFI_CHANNEL = 6; // Moet overeenkomen met het 2,4GHz-kanaal van de router en alle mesh-nodes.
>>>>>>> 12ef6b930b07bdfc72cab952f543dbb14bceb53a

const char *WIFI_SSID = "WIFI_NAAM";           // Vul hier de naam van je wifi-netwerk in.
const char *WIFI_PASSWORD = "WIFI_WACHTWOORD"; // Vul hier het wachtwoord van je wifi-netwerk in.

const char *MQTT_SERVER = "MQTT_BROKER_IP"; // Gebruik het LAN-IP-adres van de MQTT-broker, niet 0.0.0.0.

const int MQTT_PORT = 1883;
// Het aantal topics dat je gebruikt is afhankelijk van het aantal meettypes dat je wilt doorsturen naar de website. Dus 1 topic voor temperatuur, 1 topic voor luchtvochtigheid, 1 topic voor lichtintensiteit, enzovoort.
const char *START_MEASUREMENT_TOPIC_PREFIX = "mesh/"; // De groepsnaam en meettype worden later aan dit topic-prefix toegevoegd.
// De structuur van het JSON-bericht dat je naar de website stuurt is als volgt en is hetzelfde voor alle meettypes:
// {
//   "value": 0.0, // De meetwaarde van de sensor
// }
const char *TEST_TOPIC = "mesh/test"; // Dit is een testtopic dat je kan gebruiken om te testen of de ESP32 coördinator correct berichten kan versturen naar de website. Je kan dit topic gebruiken om een testbericht te versturen, bijvoorbeeld: mesh/groep1/test

Scheduler userScheduler;
painlessMesh mesh;

WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);

unsigned long lastMqttAttempt = 0;
const unsigned long MQTT_RETRY_INTERVAL = 5000;
bool testMessagePublished = false;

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
    {
        Serial.println("MQTT verbonden.");
    }
    else
    {
        Serial.print("MQTT fout: ");
        Serial.println(mqttClient.state());
    }
}

void publishTestMessage()
{
    if (!mqttClient.connected() || testMessagePublished)
        return;

    char message[64];
    snprintf(message, sizeof(message), "{\"group_name\":\"%s\"}", GROUP_NAME);

    if (mqttClient.publish(TEST_TOPIC, message))
    {
        Serial.print("Testbericht gepubliceerd op ");
        Serial.println(TEST_TOPIC);
        testMessagePublished = true;
    }
    else
    {
        Serial.println("Testbericht publiceren naar MQTT mislukt.");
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
        doc["type"].isNull() ||
        doc["value"].isNull())
    {
        Serial.println("Verplichte velden ontbreken.");
        return;
    }

    if (!doc["node"].is<const char *>() ||
        !doc["sensor"].is<const char *>() ||
        !doc["type"].is<const char *>())
    {
        Serial.println("Node, sensor en type moeten tekst zijn.");
        return;
    }

    const char *nodeName = doc["node"];
    const char *sensorName = doc["sensor"];
    const char *typeName = doc["type"];

    if (strlen(nodeName) == 0 ||
        strlen(sensorName) == 0 ||
        strlen(typeName) == 0)
    {
        Serial.println("Node, sensor of type heeft geen naam.");
        return;
    }

    if (!doc["value"].is<float>())
    {
        Serial.println("Meetwaarde is geen getal.");
        return;
    }

    if (!doc["warning"].isNull() && !doc["warning"].is<bool>())
    {
        Serial.println("Waarschuwing moet true of false zijn.");
        return;
    }

    if (mqttClient.connected())
    {
        char message[128];
        if (doc["warning"].isNull())
            snprintf(message, sizeof(message), "value: %f,node: %s,sensor: %s", doc["value"].as<float>(), nodeName, sensorName);
        else
            snprintf(message, sizeof(message), "value: %f,node: %s,sensor: %s,warning: %s", doc["value"].as<float>(), nodeName, sensorName, doc["warning"].as<bool>() ? "true" : "false");

        String topic = String(START_MEASUREMENT_TOPIC_PREFIX) + GROUP_NAME + "/" + typeName;

        bool success = mqttClient.publish(
            topic.c_str(),
            message);

        if (success)
            Serial.println("Bericht doorgestuurd naar MQTT.");
        else
            Serial.println("Publiceren naar MQTT mislukt.");
    }
}

void connectWifi()
{
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    while (WiFi.status() != WL_CONNECTED)
    {
        delay(500);
        Serial.print(".");
    }

    Serial.println();
    Serial.println("Wifi connected");
}

void setup()
{
    Serial.begin(115200);

    mqttClient.setServer(MQTT_SERVER, MQTT_PORT);

    mesh.setDebugMsgTypes(
        ERROR | STARTUP | CONNECTION);

    mesh.init(
        MESH_PREFIX,
        MESH_PASSWORD,
        &userScheduler,
        MESH_PORT);

    mesh.setRoot(true);
    mesh.setContainsRoot(true);

    mesh.stationManual(
        WIFI_SSID,
        WIFI_PASSWORD);

    mesh.onReceive(&receivedCallback);

    while (!mqttClient.connected())
    {
        if (WiFi.status() != WL_CONNECTED)
        {
            connectWifi();
        }
        char clientId[64];
        snprintf(clientId, sizeof(clientId), "ESP32_Coordinator_%s", GROUP_NAME);
        if (mqttClient.connect(clientId))
        {
            Serial.println("Connected to MQTT");
        }
        else
        {
            Serial.print("Failed to connect to MQTT. State: ");
            Serial.println(mqttClient.state());
            Serial.println("Trying to connect.");
        }
    }

    if (!mqttClient.connected())
        Serial.println("mqtt client not connected");
    if (mqttClient.connected())
    {
        Serial.println("Connected to MQTT broker. Sending test message with group name...");
        char message[128];

        snprintf(
            message,
            sizeof(message),
            "{\"group_name\":\"%s\"}",
            GROUP_NAME);

        mqttClient.publish(TEST_TOPIC, message);
    }

    Serial.println("Coördinator gestart.");
}

void loop()
{
    mesh.update();

    reconnectMQTT();

    if (mqttClient.connected())
        mqttClient.loop();
}

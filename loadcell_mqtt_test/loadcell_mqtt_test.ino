#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <HX711.h>

// 1. Wi-Fi ?§Ï†ï
const char* ssid          = "YOUR_WIFI_SSID";
const char* wifi_password = "YOUR_WIFI_PASSWORD"; // ?§Ï†ï?¥Ï£º?∏Ïöî

// 2. HiveMQ Cloud ?ëÏÜç ?ïÎ≥¥
const char* mqtt_server = "YOUR_MQTT_SERVER";
const int   mqtt_port   = 8883;               // TLS ?¨Ìä∏
const char* mqtt_user   = "YOUR_MQTT_USER";         // Access Management?êÏÑú ÎßåÎì† ID
const char* mqtt_pass   = "YOUR_MQTT_PASSWORD";     // ÎπÑÎ?Î≤àÌò∏ Ïπ¥ÌÜ° Ï∞∏Í≥†

// 3. Î°úÎìú?Ä ?Ä Î∞?Í∞ùÏ≤¥
const int PIN_DOUT = 19;   // DT
const int PIN_SCK  = 18;   // SCK
HX711 scale;
float calibration_factor = 1.0;   // ?êÎèô Í≥ÑÏÇ∞??Í∞?
// 4. ?†ÌîΩ & ?îÎ∞î?¥Ïä§ ID
const char* device_id      = "ESP_FEEDER_01";
String      topic_status   = String("feeder/") + device_id + "/status";
String      topic_command  = String("feeder/") + device_id + "/command";

// 5. ?ºÎ∏îÎ¶¨Ïãú Í∞ÑÍ≤©
const unsigned long PUBLISH_INTERVAL = 10000;

WiFiClientSecure secureClient;
PubSubClient      client(secureClient);

void waitForEnter() {
  while (Serial.read() >= 0) ;          
  while (!Serial.available()) ;         
  while (Serial.available()) Serial.read();
}

float readFloatBlocking() {
  String str = "";
  while (true) {
    while (Serial.available()) {
      char c = Serial.read();
      if (c == '\n' || c == '\r') {
        if (str.length()) return str.toFloat();
      } else {
        str += c;
      }
    }
  }
}

void callback(char* topic, byte* payload, unsigned int length) {
  String msg;
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
  Serial.printf("?òÏã†[%s]: %s\n", topic, msg.c_str());
  if (String(topic) == topic_command && msg == "feed_now") {
    Serial.println("Í∏âÏãù ?∏Î¶¨Í±?");
    // ???§Ï†ú Î™®ÌÑ∞ Íµ¨Îèô ÏΩîÎìú ?¨Í∏∞??Ï∂îÍ?
  }
}

void connectWiFi() {
  Serial.print("WiFi ?∞Í≤∞ Ï§?);
  WiFi.begin(ssid, wifi_password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println(" ?∞Í≤∞ ?ÑÎ£å!");
}

void reconnectMQTT() {
  while (!client.connected()) {
    Serial.print("MQTT ?¨Ï†ë???úÎèÑ...");
    if (client.connect(device_id, mqtt_user, mqtt_pass)) {
      Serial.println(" ?±Í≥µ!");
      client.subscribe(topic_command.c_str());
    } else {
      Serial.printf(" ?§Ìå® rc=%d\n", client.state());
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(100);

  // --- HX711 ÍµêÏ†ï ?®Í≥Ñ ---
  scale.begin(PIN_DOUT, PIN_SCK);
  while (!scale.is_ready()) {
    Serial.println("Waiting for HX711...");
    delay(200);
  }

  Serial.println("\n=== STEP 1/2: TARE ===");
  Serial.println("Î°úÎìú?Ä ?ÑÏóê ?ÑÎ¨¥Í≤ÉÎèÑ ?¨Î¶¨ÏßÄ ÎßêÍ≥† <Enter> ?§Î? ?åÎü¨ Ï£ºÏÑ∏??");
  waitForEnter();
  scale.set_scale();
  scale.tare();
  Serial.println(" > 0??tare) ?ÑÎ£å!\n");

  Serial.println("=== STEP 2/2: CALIBRATION ===");
  Serial.println("?ïÌôï??Î¨¥Í≤å(?? 100g) Ï∂??¨Î¶¨Í≥??´Ïûê ?ÖÎ†• ??<Enter>");
  float known_weight = readFloatBlocking();
  Serial.printf("?ÖÎ†•??Î¨¥Í≤å = %.2f g\n", known_weight);

  long raw = scale.get_value(10);
  Serial.printf("RAW reading = %ld\n", raw);

  calibration_factor = raw / known_weight;
  Serial.printf("Í≥ÑÏÇ∞??calibration factor = %.2f\n", calibration_factor);

  Serial.println("\nÏ∂îÎ? ?¥Î†§?ìÍ≥† <Enter> ?ÑÎ•¥?∏Ïöî.");
  waitForEnter();
  scale.set_scale(calibration_factor);
  scale.tare();
  Serial.println("??ÍµêÏ†ï ?ÑÎ£å! ??n");

  // --- ?§Ìä∏?åÌÅ¨ & MQTT Ï¥àÍ∏∞??---
  connectWiFi();

  secureClient.setInsecure();  // Í∞úÎ∞ú?®Í≥ÑÎß? ?§ÏÑúÎπÑÏä§??setCACert() ?¨Ïö©
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);
}

void loop() {
  if (!client.connected()) reconnectMQTT();
  client.loop();

  static unsigned long lastPub = 0;
  unsigned long now = millis();
  if (now - lastPub > PUBLISH_INTERVAL) {
    lastPub = now;
    float weight = scale.get_units(10);
    char buf[16];
    dtostrf(weight, 6, 2, buf);
    client.publish(topic_status.c_str(), buf);
    Serial.printf("Published[%s]: %s\n", topic_status.c_str(), buf);
  }
}

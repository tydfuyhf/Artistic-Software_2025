#include <WiFi.h>
#include <WebServer.h>
#include <SPIFFS.h>

// ESP8266Audio ?¼ì´ë¸ŒëŸ¬ë¦?#include <AudioFileSourceSPIFFS.h>
#include <AudioGeneratorWAV.h>
#include <AudioOutputI2S.h>

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

WebServer server(80);
File fsUploadFile;

AudioGeneratorWAV *wav = nullptr;
AudioFileSourceSPIFFS *file = nullptr;
AudioOutputI2S *out = nullptr;

void handleUpload() {
  HTTPUpload& upload = server.upload();

  if (upload.status == UPLOAD_FILE_START) {
    Serial.printf("?…ë¡œ???œì‘: %s\n", upload.filename.c_str());
    fsUploadFile = SPIFFS.open("/voice.wav", FILE_WRITE);
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    if (fsUploadFile)
      fsUploadFile.write(upload.buf, upload.currentSize);
  } else if (upload.status == UPLOAD_FILE_END) {
    if (fsUploadFile)
      fsUploadFile.close();
    Serial.println("?…ë¡œ???„ë£Œ");
    server.send(200, "text/plain", "?Œì¼ ?…ë¡œ???±ê³µ!");
  }
}

void handlePlay() {
  Serial.println("?¬ìƒ ?”ì²­ ?˜ì‹ ");

  if (wav) { delete wav; wav = nullptr; }
  if (file) { delete file; file = nullptr; }
  if (out) { delete out; out = nullptr; }

  file = new AudioFileSourceSPIFFS("/voice.wav");
  out = new AudioOutputI2S(0, AudioOutputI2S::INTERNAL_DAC); // ?´ì¥ DAC ?¬ìš©!
  out->SetGain(0.5);  // ë³¼ë¥¨ ì¡°ì •
  wav = new AudioGeneratorWAV();

  if (wav->begin(file, out)) {
    server.send(200, "text/plain", "?¬ìƒ ?œì‘??);
    Serial.println("?¬ìƒ ?œì‘??..");
  } else {
    server.send(500, "text/plain", "?¬ìƒ ?¤íŒ¨");
    Serial.println("?¬ìƒ ?¤íŒ¨: ?Œì¼ ?´ê¸° ?¤íŒ¨");
  }
}

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  Serial.println("WiFi ?°ê²° ì¤?..");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500); Serial.print(".");
  }

  Serial.println("WiFi ?°ê²° ?±ê³µ");
  Serial.print("IP ì£¼ì†Œ: ");
  Serial.println(WiFi.localIP());

  if (!SPIFFS.begin(true)) {
    Serial.println("SPIFFS ì´ˆê¸°???¤íŒ¨");
    return;
  }

  server.on("/upload", HTTP_POST, []() {
    server.send(200);
  }, handleUpload);

  server.on("/play", HTTP_GET, handlePlay);

  server.begin();
  Serial.println("?œë²„ ?œì‘????/upload, /play ?€ê¸?ì¤?);
}

void loop() {
  server.handleClient();

  if (wav && wav->isRunning()) {
    wav->loop();
  }
}

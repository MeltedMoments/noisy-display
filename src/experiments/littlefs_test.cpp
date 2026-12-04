/*********
  Rui Santos & Sara Santos - Random Nerd Tutorials
  Complete project details at https://RandomNerdTutorials.com/esp32-vs-code-platformio-littlefs/
*********/

#include <Arduino.h>
#include "LittleFS.h"
#include "heartbeat.h"
#include "littlefs_service.h"

void setup() {
  Serial.begin(115200);
  setup_heartbeat();
  delay(5000);
  
  Serial.println("Hello, mounting file system");
  if(! LittleFS.begin(false)){
    Serial.println("An Error has occurred while mounting LittleFS");
    return;
  }
  
  File file = LittleFS.open("/test.txt");
  if(!file){
    Serial.println("Failed to open file for reading");
    return;
  }
  
  Serial.println("File Content:");
  while(file.available()){
      Serial.write(file.read());
  }
  Serial.println();
  file.close();

  list_files();
  list_littleFS_capacity();

}
 
void heartbeat() {
    if (update_heartbeat()) {
        Serial.println("Heartbeat");
    }
}

void loop() {
    heartbeat();
}
// Simple test sketch for Matrix Portal M4
void setup() {
  Serial.begin(115200);
  while (!Serial && millis() < 3000); // Wait for serial or timeout
  
  Serial.println("Matrix Portal M4 Test");
  Serial.println("====================");
  Serial.println("Serial communication working!");
}

void loop() {
  static unsigned long lastPrint = 0;
  
  if (millis() - lastPrint > 1000) {
    lastPrint = millis();
    Serial.print("Alive: ");
    Serial.println(millis() / 1000);
  }
  
  // Echo any received data
  if (Serial.available()) {
    char c = Serial.read();
    Serial.print("Received: ");
    Serial.println(c);
  }
}
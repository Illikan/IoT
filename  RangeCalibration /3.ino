#include <NewPing.h>

#define TRIG_PIN     9
#define ECHO_PIN     8
#define MAX_DIST   200
#define IR_PIN      A0
#define LED_PIN     13

NewPing sonar(TRIG_PIN, ECHO_PIN, MAX_DIST);

bool active = false;
int lo = 0, hi = 0;
bool seen[101];
int collected = 0, needed = 0;

void resetState() {
  for (int i = 0; i <= 100; i++) seen[i] = false;
  collected = 0;
  active = false;
  digitalWrite(LED_PIN, LOW);
}

void startSession() {
  resetState();
  needed = hi - lo + 1;
  active = true;
  Serial.println("STATUS,STARTED");
}

void checkDone() {
  if ((float)collected / needed < 0.9f) return;
  int prev = -1;
  for (int i = lo; i <= hi; i++) {
    if (seen[i]) {
      if (prev != -1 && (i - prev) > 2) return;
      prev = i;
    }
  }
  active = false;
  digitalWrite(LED_PIN, HIGH);
  Serial.println("STATUS,DONE");
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  resetState();
}

void loop() {
  if (Serial.available() > 0) {
    String cmd = Serial.readStringUntil('\n');
    if (cmd.startsWith("CALIBRATE")) {
      sscanf(cmd.c_str(), "CALIBRATE %d %d", &lo, &hi);
      if (lo > 0 && hi <= 100 && lo < hi) startSession();
    }
  }

  if (!active) return;

  delay(50);
  int d = sonar.ping_cm();
  int ir = analogRead(IR_PIN);

  if (d >= lo && d <= hi && !seen[d]) {
    seen[d] = true;
    collected++;
    digitalWrite(LED_PIN, HIGH); delay(50); digitalWrite(LED_PIN, LOW);
    Serial.print("DATA,"); Serial.print(d); Serial.print(","); Serial.println(ir);
    checkDone();
  }
}

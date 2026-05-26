#define ML_PWM 5
#define MR_PWM 6
#define ML_DIR 4
#define MR_DIR 7

void drive(bool ld, int ls, bool rd, int rs) {
  digitalWrite(ML_DIR, ld);
  digitalWrite(MR_DIR, rd);
  analogWrite(ML_PWM, ls);
  analogWrite(MR_PWM, rs);
}

void ahead(int spd)       { drive(LOW,  spd, LOW,  spd); }
void back(int spd)        { drive(HIGH, spd, HIGH, spd); }
void spin_left(int spd)   { drive(HIGH, spd, LOW,  spd); }
void spin_right(int spd)  { drive(LOW,  spd, HIGH, spd); }
void halt()               { drive(LOW,  0,   LOW,  0);   }

void arc_left(int spd, int diff) {
  int inner = spd - diff;
  if (inner < 0) inner = 0;
  drive(LOW, inner, LOW, spd);
}

void arc_right(int spd, int diff) {
  int inner = spd - diff;
  if (inner < 0) inner = 0;
  drive(LOW, spd, LOW, inner);
}

void setup() {
  int pins[] = { ML_PWM, MR_PWM, ML_DIR, MR_DIR };
  for (int p : pins) pinMode(p, OUTPUT);

  ahead(150);          delay(2000);
  back(150);           delay(2000);
  arc_left(255, 255);  delay(2000);
  arc_right(255, 255); delay(2000);
  spin_left(150);      delay(1000);
  spin_right(150);     delay(1000);
  halt();
}

void loop() {}

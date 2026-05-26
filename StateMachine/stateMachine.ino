#define ML_PWM  5
#define MR_PWM  6
#define ML_DIR  4
#define MR_DIR  7

#define FWD_L  LOW
#define BWD_L  HIGH
#define FWD_R  LOW
#define BWD_R  HIGH

#define TRIG_F  8
#define ECHO_F  9
#define TRIG_L  10
#define ECHO_L  11

const float WALL_DIST   = 15.0;
const float OPEN_THRESH = 300.0;
const int   BASE_SPD    = 150;
const int   TURN_SPD    = 150;

const unsigned long T90  = 1250;
const unsigned long TDRIVE = 500;

float Kp = 6.0, Ki = 0.0, Kd = 3.0;
float pid_i = 0, pid_e = 0;

enum State { SEARCH_WALL, FORWARD, TURN_LEFT, ROTATE_RIGHT, STOP };
State st = SEARCH_WALL;
unsigned long t0 = 0;

void drive(bool ld, int ls, bool rd, int rs) {
  ls = constrain(ls, 0, 255);
  rs = constrain(rs, 0, 255);
  digitalWrite(ML_DIR, ld); digitalWrite(MR_DIR, rd);
  analogWrite(ML_PWM, ls);  analogWrite(MR_PWM, rs);
}

void fwd(int s)          { drive(FWD_L, s, FWD_R, s); }
void bwd(int s)          { drive(BWD_L, s, BWD_R, s); }
void rot_left(int s)     { drive(BWD_L, s, FWD_R, s); }
void rot_right(int s)    { drive(FWD_L, s, BWD_R, s); }
void halt()              { drive(FWD_L, 0, FWD_R, 0); }

void fwd_pid(int spd, int cor) {
  drive(FWD_L, spd + cor, FWD_R, spd - cor);
}

float sonar(int trig, int echo) {
  digitalWrite(trig, LOW);  delayMicroseconds(2);
  digitalWrite(trig, HIGH); delayMicroseconds(10);
  digitalWrite(trig, LOW);
  long d = pulseIn(echo, HIGH, 25000);
  return d == 0 ? OPEN_THRESH : d * 0.0343f / 2.0f;
}

int pid(float ld) {
  float e = ld - WALL_DIST;
  pid_i = constrain(pid_i + e, -50, 50);
  float der = e - pid_e; pid_e = e;
  return constrain((int)(-(Kp*e + Ki*pid_i + Kd*der)), -BASE_SPD, BASE_SPD);
}

void reset_pid() { pid_i = 0; pid_e = 0; }

void setup() {
  Serial.begin(9600);
  int out[] = { ML_PWM, MR_PWM, ML_DIR, MR_DIR, TRIG_F, TRIG_L };
  for (int p : out) pinMode(p, OUTPUT);
  pinMode(ECHO_F, INPUT); pinMode(ECHO_L, INPUT);
  halt();
  delay(1000);
}

void loop() {
  float fd = sonar(TRIG_F, ECHO_F);
  float ld = sonar(TRIG_L, ECHO_L);

  Serial.print("st="); Serial.print(st);
  Serial.print(" fd="); Serial.print(fd);
  Serial.print(" ld="); Serial.println(ld);

  switch (st) {

    case SEARCH_WALL:
      fwd(BASE_SPD);
      if (ld <= OPEN_THRESH) { st = FORWARD; reset_pid(); }
      break;

    case FORWARD:
      if (ld > OPEN_THRESH)       { t0 = millis(); st = TURN_LEFT;   }
      else if (fd < WALL_DIST)    { t0 = millis(); st = ROTATE_RIGHT; }
      else                        { fwd_pid(BASE_SPD, pid(ld)); }
      break;

    case TURN_LEFT: {
      unsigned long dt = millis() - t0;
      if      (dt < TDRIVE)         fwd(BASE_SPD);
      else if (dt < TDRIVE + T90)   rot_left(TURN_SPD);
      else                          { st = FORWARD; reset_pid(); }
      break;
    }

    case ROTATE_RIGHT:
      if (millis() - t0 < T90) rot_right(TURN_SPD);
      else                     { st = FORWARD; reset_pid(); }
      break;

    case STOP:
      halt();
      break;
  }

  delay(30);
}

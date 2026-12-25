// Teasing Santa gift box v4  (28BYJ-48 + ULN2003 + HC-SR04; the Arduino stays outside the box)
// The lid is open by default. An ultrasonic sensor inside the box looks up and forward;
// when a hand approaches, it shuts the lid: slowly if the hand is far, fast if it is near.
// The motor's crank pin holds the lid fork, so the motor both opens and closes the lid.
// If the hand backs off while closing, it reopens; if the hand returns, it closes again.
//
// No switch. The lid only moves "so many degrees from where it is now".
//   Close: go down CLOSE_DEG (30 deg).  Open: go up OPEN_DEG (50 deg).
//   Because of backlash, going up by the same amount leaves it less open, so the opening move is larger.
//   It never pushes further on the closing side (the pin would slide out of the fork slot).
// Zero = lid fully open. The position at power-on is taken as zero, so power on with the lid open.
//
// Wiring
//   HC-SR04 : VCC-5V, GND-GND, TRIG-D2, ECHO-D3
//   ULN2003 : IN1-D8, IN2-D9, IN3-D10, IN4-D11, +5V / GND
//
// At power-on: closes once, then opens step by step while measuring the surroundings. Keep hands away for about 8 s.
//
// Setting zero (Serial Monitor, 115200)
//   + : up 1 deg   - : down 1 deg   (several at once is fine, e.g. ++++)
//   z : make this position zero (fully open). It closes and reopens to re-measure, then runs by itself again
//   +, -, j, a pause the automatic behaviour. Send z or b to resume.
//
// Other commands
//   p : show angle   b : re-measure surroundings (close -> open)
//   o : open   c : close   d : distance print on/off
//   a-10 : go to 10 deg below zero (0 = fully open; a10 means the same)
//   j-10 : just turn -10 deg from here (to line up the pin during assembly)

// ---------------- Tunables ----------------
const int   DIR       = 1;      // set to -1 if "+" makes the lid go down (motor runs backwards)
const float CLOSE_DEG = 30;     // closing: go down this much from fully open (crank deg)
const float OPEN_DEG  = 50;     // opening: go up this much from closed. Larger than CLOSE_DEG by the backlash
const int   FAR_CM    = 30;     // start closing when a hand comes within this distance (slowest here)
const int   NEAR_CM   = 9;      // closer than this = shut at top speed
const float W_SLOW    = 8;      // lid speed when the hand is at FAR_CM (deg/s)
const float W_FAST    = 200;    // lid speed when the hand is at NEAR_CM (deg/s)
const float W_OPEN    = 45;     // lid speed when reopening
const bool  HOLD_OPEN = false;  // true if the open lid sags by itself (the motor stays powered and gets warm)
const int   MERCY_AFTER = 0;    // 0 = never lets you have it. e.g. 8 = after 8 teases it lets you take it once
const unsigned int WAIT_MIN = 1000, WAIT_MAX = 1000;   // wait before reopening (ms). Now exactly 1 s; two different values = random in between
const unsigned int GONE_MS = 400;                      // hand unseen for this long = it has backed off

// Time between half-steps (us). Smaller = faster. If the motor only hums and does not turn, raise the number.
const unsigned int SP_MIN_DN = 1100;   // top speed when closing
const unsigned int SP_MIN_UP = 1700;   // top speed when opening (slower: it has to lift the lid)
const unsigned int START_US  = 2200;   // when starting from rest
const unsigned int JOG_US    = 2500;   // manual jog (+, -, j)

// Design values (computed from the CAD model). Used only to set the speed. Crank angles are measured from the closed position.
const byte  NLID = 19;
const int   LID10[NLID] = {0, 8, 18, 30, 45, 63, 85, 110, 140, 175, 215, 261, 311, 367, 425, 485, 544, 601, 654};   // lid angle x10 for every 2 deg of crank
const float LID_PEEK = 18, LID_LAUGH = 12;   // peek: open just enough for the eyes to show through the gap / laugh: rattle by this much
// -----------------------------------------

const byte PIN_TRIG = 2, PIN_ECHO = 3;
const byte PIN_IN[4] = {8, 9, 10, 11};
const float STEPS_PER_DEG = 4076.0 / 360.0;   // in half-steps
const byte SEQ[8] = {0b1000, 0b1100, 0b0100, 0b0110, 0b0010, 0b0011, 0b0001, 0b1001};
const byte PING_MS = 50;                       // time between ultrasonic pings
const byte NB = 17;                            // crank 0, 2, ... 30 deg from closed, plus zero (open)

long posStep = 0;       // lid position (half-steps). 0 = zero = fully open. Closing is negative. Closed = stepClosed
long stepClosed = 0;    // closed position = -CLOSE_DEG (computed in setup)
long extraSteps = 0;    // extra travel when opening = OPEN_DEG - CLOSE_DEG (backlash)
long slack = 0;         // backlash still to take up in the opening direction. Any step in the closing direction refills it to extraSteps
bool manual = false;    // manual adjustment in progress; no automatic moves
float manDeg = 0;       // target angle during manual adjustment (from zero)
byte phase = 0;
int  lastDir = 0;
unsigned int curUs = START_US;
unsigned long lastStepUs = 0;
int  baseCm[NB];        // distance seen at each position with nothing there (at some positions the sensor sees the lid itself)
int  farCm = FAR_CM, nearCm = NEAR_CM;
int  catches = 0;       // number of teases
bool showDist = false;
bool lidOpen = false;
unsigned long closedAt = 0, waitMs = 1500;

void coils(byte b) { for (byte i = 0; i < 4; i++) digitalWrite(PIN_IN[i], (b >> (3 - i)) & 1); }
void motorOff() { coils(0); }
float zeroDeg() { return posStep / STEPS_PER_DEG; }                   // angle from zero (closing is negative)
float thNow()   { return (posStep - stepClosed) / STEPS_PER_DEG; }    // angle from the closed position (0 to CLOSE_DEG)

// ---- crank angle <-> lid angle (crank angle is measured from the closed position) ----
float ratioAt(float th) {                      // lid angular speed / crank angular speed
  int i = constrain((int)(th / 2.0), 0, NLID - 2);
  return (LID10[i + 1] - LID10[i]) / 20.0;
}
float thForLid(float b) {
  for (byte i = 0; i < NLID - 1; i++)
    if (b * 10 <= LID10[i + 1]) return 2.0 * (i + (b * 10 - LID10[i]) / (float)(LID10[i + 1] - LID10[i]));
  return 2.0 * (NLID - 1);
}
// half-step period needed at this position to move the lid at w (deg/s)
unsigned int periodFor(float th, float w, unsigned int fastest) {
  float us = 1e6 * ratioAt(th) / (w * STEPS_PER_DEG);
  if (us < fastest) us = fastest;
  if (us > 30000) us = 30000;
  return (unsigned int)us;
}

// ---- motor ----
// Turn the motor one step. dir +1 = up (open), -1 = down (close).
// When starting from rest or reversing, it starts slowly and speeds up over a few steps.
void pulse(int dir, unsigned int us) {
  unsigned long gap = micros() - lastStepUs;
  if (dir != lastDir || gap > 2UL * curUs + 500) curUs = START_US;
  if (us >= curUs) curUs = us;
  else { unsigned int dec = curUs / 14 + 1; curUs = (curUs - us > dec) ? curUs - dec : us; }
  while ((unsigned long)(micros() - lastStepUs) < curUs) {}
  phase = (phase + (dir * DIR > 0 ? 1 : 7)) & 7;
  coils(SEQ[phase]);
  lastStepUs = micros();
  lastDir = dir;
}
// One step, while keeping count of the lid position.
// Going down counts directly. After any downward step, the next upward move first takes up the backlash (OPEN_DEG - CLOSE_DEG) and only then counts.
// So a full close and reopen turns CLOSE_DEG down and OPEN_DEG up.
void stepAt(int dir, unsigned int us) {
  pulse(dir, us);
  if (dir < 0) { posStep--; slack = extraSteps; }
  else if (slack > 0) slack--;
  else posStep++;
}
void moveTo(float th, float w) {               // go to th deg from the closed position (CLOSE_DEG = zero). Lid speed w (deg/s)
  th = constrain(th, 0, CLOSE_DEG);
  long target = stepClosed + lround(th * STEPS_PER_DEG);
  if (target > 0) target = 0;
  int dir = (target > posStep) ? 1 : -1;
  while (posStep != target) stepAt(dir, periodFor(thNow(), w, dir > 0 ? SP_MIN_UP : SP_MIN_DN));
}
// Fully closed. Do not push further; just rest.
void settle() {
  motorOff();
  lidOpen = false;
  closedAt = millis();
  waitMs = random(WAIT_MIN, WAIT_MAX);
}

// ---- sensor ----
int readCm() {
  digitalWrite(PIN_TRIG, LOW);  delayMicroseconds(3);
  digitalWrite(PIN_TRIG, HIGH); delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  unsigned long us = pulseIn(PIN_ECHO, HIGH, 4000UL);    // sees only up to about 60 cm
  int cm = (us == 0) ? 999 : (int)(us / 58);
  if (showDist) Serial.println(cm);
  return cm;
}
// At this position, anything closer than this is a hand
int thrAt(float th) {
  int i = constrain((int)(th / 2.0 + 0.5), 0, NB - 1);
  int t = baseCm[i] - 4;
  return (t > farCm) ? farCm : t;
}
// -1: the lid blocks the view at this position / 999: no hand / otherwise: distance to the hand (cm)
int seen(float th) {
  int t = thrAt(th);
  if (t < 6) return -1;
  int c = readCm();
  return (c < t) ? c : 999;
}
// far hand = slow, near hand = fast (lid speed, deg/s)
float speedFor(int cm) {
  if (cm <= nearCm) return 9999;
  float t = (float)(farCm - cm) / (float)(farCm - nearCm);
  t = constrain(t, 0.0, 1.0);
  return W_SLOW + (W_FAST - W_SLOW) * t * t;
}

// From zero (fully open) close by CLOSE_DEG, then open step by step, recording the distance seen at each position with nothing there. Ends at zero.
void calibrate() {
  for (byte i = 0; i < NB; i++) {
    float th = (i == NB - 1 || 2.0 * i > CLOSE_DEG) ? CLOSE_DEG : 2.0 * i;
    moveTo(th, 30);
    delay(70);
    int m = 999;
    for (byte k = 0; k < 3; k++) { int c = readCm(); if (c < m) m = c; delay(PING_MS); }
    baseCm[i] = m;
  }
  if (!HOLD_OPEN) motorOff();
  lidOpen = true;
  farCm = min(FAR_CM, baseCm[NB - 1] - 4);
  nearCm = min(NEAR_CM, farCm - 3);
  Serial.print(F("base:"));
  for (byte i = 0; i < NB; i++) { Serial.print(' '); Serial.print(baseCm[i]); }
  Serial.print(F("  far ")); Serial.print(farCm); Serial.print(F(" near ")); Serial.println(nearCm);
  if (farCm < 12) Serial.println(F("! something is right above the box. remove it and send b"));
}

// Move the lid while watching the hand. dir -1 = closing, +1 = opening. cm = distance at which the hand was first seen.
// While a hand is seen, close at the speed for that distance; if it is gone for a while, reopen.
// Returns true when fully open, false when fully closed.
bool track(int dir, int cm, float wOpen) {
  unsigned long lastPing = 0, lastSeen = millis();
  if (dir > 0) lastSeen -= (GONE_MS + 1);
  while (true) {
    float th = thNow();
    bool slam = (dir < 0 && cm <= nearCm);            // at top closing speed, stop looking and go all the way
    if (!slam && millis() - lastPing >= PING_MS) {
      int s = seen(th);
      lastPing = millis();
      if (s >= 0 && s < 999) {
        cm = (dir < 0 && s > cm) ? (3 * cm + s) / 4 : s;   // follow a nearing hand at once, a retreating hand slowly
        lastSeen = lastPing;
        dir = -1;
      } else if (s == 999 && lastPing - lastSeen > GONE_MS) dir = 1;
    }
    if (dir < 0) {
      if (posStep <= stepClosed) break;                    // went down CLOSE_DEG. No further
      stepAt(-1, periodFor(th, speedFor(cm), SP_MIN_DN));
    } else {
      if (posStep >= 0) { if (!HOLD_OPEN) motorOff(); lidOpen = true; return true; }   // zero = fully open
      stepAt(1, periodFor(th, wOpen, SP_MIN_UP));
    }
  }
  settle();
  return false;
}

// ---------------- ways to reopen ----------------
bool openNormal() { return track(1, 999, W_OPEN); }
bool openCreepy() { return track(1, 999, W_OPEN / 4); }           // creep open slowly
bool openPeek() {                                                 // open a crack, wait and watch, then open
  moveTo(thForLid(LID_PEEK), 20);
  delay(random(700, 1600));
  if (random(100) < 35) {                                         // sometimes it closes again and waits once more
    moveTo(0, 150);
    delay(random(500, 1200));
    moveTo(thForLid(LID_PEEK), 20);
    delay(random(400, 900));
  }
  return track(1, 999, W_OPEN);
}
bool openLaugh() {                                                // rattle the lid, giggle, then open
  float b = thForLid(LID_LAUGH);
  for (int i = 0; i < 3; i++) { moveTo(b, 90); moveTo(0, 150); }
  delay(300);
  return track(1, 999, W_OPEN);
}

void caught() {
  catches++;
  if (MERCY_AFTER > 0 && catches >= MERCY_AFTER) {   // mercy: open and stay still for 8 s
    catches = 0;
    delay(1500);
    moveTo(CLOSE_DEG, W_OPEN / 2);
    if (!HOLD_OPEN) motorOff();
    lidOpen = true;
    delay(8000);
  }
}

void reopen() {
  bool ok;
  int r = random(100);
  if (catches > 0 && catches % 3 == 0 && r < 60) ok = openLaugh();
  else if (r < 40) ok = openNormal();
  else if (r < 70) ok = openPeek();
  else if (r < 85) ok = openCreepy();
  else             ok = openLaugh();
  if (!ok) caught();                    // a hand came while opening, so it closed again
}

// ---------------- manual adjust / zero ----------------
void showPos() {
  Serial.print(F("pos ")); Serial.print(zeroDeg(), 1);
  Serial.print(F("   (0 = open, closed = ")); Serial.print(-CLOSE_DEG, 1); Serial.println(')');
}
void enterManual() {
  if (!manual) Serial.println(F("manual: + up 1 deg, - down 1 deg, z = this is zero(open), b = run again"));
  manual = true;
}
// Just turn deg degrees from here (+ up, - down). No limits, no backlash take-up, exactly that much. Automatic behaviour pauses.
void jog(float deg) {
  if (!manual || lround(manDeg * STEPS_PER_DEG) != posStep) manDeg = zeroDeg();
  enterManual();
  manDeg += deg;                                   // accumulated in degrees, so many 1-deg moves do not drift
  long target = lround(manDeg * STEPS_PER_DEG);
  while (posStep != target) { int d = (target > posStep) ? 1 : -1; pulse(d, JOG_US); posStep += d; }
  slack = 0;
  if (!HOLD_OPEN) motorOff();
  lidOpen = false;
  showPos();
}
// close from zero -> measure the surroundings while opening -> run automatically again
void rescan() {
  calibrate();
  manual = false;
  Serial.println(F("ready"));
}
// Make the current position zero (fully open)
void setZero() {
  posStep = 0;
  slack = 0;
  Serial.println(F("zero = here (open)"));
  rescan();
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  for (byte i = 0; i < 4; i++) pinMode(PIN_IN[i], OUTPUT);
  randomSeed(analogRead(A0) + micros());
  for (byte i = 0; i < NB; i++) baseCm[i] = 0;
  stepClosed = -lround(CLOSE_DEG * STEPS_PER_DEG);
  extraSteps = lround((OPEN_DEG - CLOSE_DEG) * STEPS_PER_DEG);
  if (extraSteps < 0) extraSteps = 0;
  posStep = 0;                          // the position at power-on is zero (fully open)
  calibrate();                          // close, then measure the surroundings while opening. Keep hands away at first
  Serial.println(F("ready"));
}

void serialCmd() {
  if (!Serial.available()) return;
  char c = Serial.read();
  if (c == '+') jog(1);                                     // up 1 deg
  else if (c == '-') jog(-1);                               // down 1 deg
  else if (c == 'z') setZero();                             // this position = zero (open)
  else if (c == 'p') showPos();
  else if (c == 'b') rescan();
  else if (c == 'o') { moveTo(CLOSE_DEG, W_OPEN); if (!HOLD_OPEN) motorOff(); lidOpen = true; }
  else if (c == 'c') { moveTo(0, 150); settle(); }
  else if (c == 'd') showDist = !showDist;
  else if (c == 'a') {                                      // go to a deg below zero
    float a = -fabs(Serial.parseFloat());
    if (a < -CLOSE_DEG) a = -CLOSE_DEG;
    enterManual();
    moveTo(CLOSE_DEG + a, 30);
    if (!HOLD_OPEN) motorOff();
    lidOpen = false;
    showPos();
  }
  else if (c == 'j') jog(Serial.parseFloat());
}

void loop() {
  serialCmd();
  if (manual) {                         // no automatic moves during manual adjustment
    if (showDist) { readCm(); delay(PING_MS); }
    return;
  }
  if (lidOpen) {
    int s = seen(CLOSE_DEG);
    if (s >= 0 && s < 999) {            // must be seen twice in a row to count as a hand (avoids false triggers)
      delay(PING_MS);
      int s2 = seen(CLOSE_DEG);
      if (s2 >= 0 && s2 < 999) { if (!track(-1, min(s, s2), W_OPEN)) caught(); }
    }
    delay(PING_MS);
    return;
  }
  // When closed, the lid blocks the sensor. Reopen on time alone.
  if (millis() - closedAt > waitMs) reopen();
  delay(25);
}

// 약올리는 산타 선물상자 v4  (28BYJ-48 + ULN2003 + HC-SR04, 아두이노는 상자 밖)
// 뚜껑은 열려 있는 게 기본. 상자 안의 초음파 센서가 위-앞쪽을 올려다보고 있다가
// 손이 다가오면 뚜껑을 닫는다. 손이 멀면 천천히, 가까우면 빨리 닫는다.
// 모터의 크랭크 핀이 뚜껑 포크를 잡고 있어서 여는 것도 닫는 것도 모터가 한다.
// 닫는 도중 손이 물러나면 다시 열고, 다시 다가오면 또 닫는다.
//
// 스위치가 없다. 뚜껑은 "지금 자리에서 몇 도"로만 움직인다.
//   닫을 때: CLOSE_DEG(30도)만 내린다.      열 때: OPEN_DEG(50도) 올린다.
//   유격 때문에 내린 만큼만 올리면 덜 열린다. 그래서 여는 쪽이 더 크다.
//   닫는 쪽으로는 더 누르지 않는다(더 돌리면 핀이 포크 홈을 따라 미끄러져 포크 끝을 벗어난다).
// 0점 = 뚜껑이 다 열린 자리. 전원을 켠 순간의 자리를 0점으로 본다. 켤 때 뚜껑은 열려 있어야 한다.
//
// 배선
//   HC-SR04 : VCC-5V, GND-GND, TRIG-D2, ECHO-D3
//   ULN2003 : IN1-D8, IN2-D9, IN3-D10, IN4-D11, +5V / GND
//
// 전원을 켜면: 한 번 닫았다가 조금씩 열면서 주변 거리를 잰다. 그동안(약 8초)은 상자 위에 손을 대지 말 것.
//
// 0점 맞추기 (시리얼 모니터 115200)
//   + : 1도 올리기      - : 1도 내리기      (++++ 처럼 여러 개를 한 번에 보내도 된다)
//   z : 지금 자리를 0점(다 열림)으로 삼는다. 한 번 닫았다 열면서 주변 거리를 재고, 다시 스스로 움직인다
//   +, -, j, a 를 쓰면 스스로 움직이는 것을 멈추고 기다린다. z 나 b 를 보내면 다시 움직인다.
//
// 그 밖의 명령
//   p : 지금 각도 보기        b : 주변 거리 다시 재기(닫고 -> 열면서)
//   o : 열기      c : 닫기      d : 거리 출력 켜기/끄기
//   a-10 : 0점에서 10도 내린 자리로 (0 = 다 열림. a10 이라고 써도 같다)
//   j-10 : 지금 자리에서 -10도 만큼 그냥 돌리기 (조립할 때 핀 자리 맞추기용)

// ---------------- 맞출 값 ----------------
const int   DIR       = 1;      // + 를 보냈는데 뚜껑이 내려가면(거꾸로 도는 것) -1 로
const float CLOSE_DEG = 30;     // 닫을 때: 지금 자리(다 열림)에서 이만큼만 내린다 (크랭크 도)
const float OPEN_DEG  = 50;     // 열 때: 닫힌 자리에서 이만큼 올린다. 유격 몫만큼 CLOSE_DEG 보다 크다
const int   FAR_CM    = 30;     // 손이 이 거리 안에 들어오면 닫기 시작한다 (이때가 가장 느림)
const int   NEAR_CM   = 9;      // 이보다 가까우면 낼 수 있는 가장 빠른 속도로 닫는다
const float W_SLOW    = 8;      // 손이 FAR_CM 에 있을 때 뚜껑 속도 (도/초). 55도를 닫는 데 약 7초
const float W_FAST    = 200;    // 손이 NEAR_CM 에 있을 때 뚜껑 속도 (도/초)
const float W_OPEN    = 45;     // 다시 열 때 뚜껑 속도
const bool  HOLD_OPEN = false;  // 열어 둔 뚜껑이 저절로 내려오면 true (모터가 계속 힘을 줘서 따뜻해진다)
const int   MERCY_AFTER = 0;    // 0 = 절대 안 줌. 예) 8 이면 8번 약올린 뒤 한 번은 가져가게 둔다
const unsigned int WAIT_MIN = 1000, WAIT_MAX = 1000;   // 다 닫은 뒤 다시 열 때까지(밀리초). 지금은 딱 1초. 둘을 다르게 주면 그 사이에서 아무 때나
const unsigned int GONE_MS = 400;                      // 손이 이만큼 안 보이면 물러난 것으로 친다

// 반스텝 한 번 사이 시간(마이크로초). 작을수록 빠르다. 모터가 웅 소리만 내고 안 돌면 숫자를 키운다.
const unsigned int SP_MIN_DN = 1100;   // 닫을 때 가장 빠른 속도
const unsigned int SP_MIN_UP = 1700;   // 열 때 가장 빠른 속도 (뚜껑을 들어야 해서 더 느리게)
const unsigned int START_US  = 2200;   // 멈췄다 출발할 때
const unsigned int JOG_US    = 2500;   // 손으로 맞출 때(+, -, j)

// 설계 계산값 (CAD 모델에서 뽑은 값). 속도를 맞추는 데만 쓴다. 크랭크 각도는 닫힌 자리에서 잰 것.
const byte  NLID = 19;
const int   LID10[NLID] = {0, 8, 18, 30, 45, 63, 85, 110, 140, 175, 215, 261, 311, 367, 425, 485, 544, 601, 654};   // 크랭크 2도마다 뚜껑 각도 x10
const float LID_PEEK = 18, LID_LAUGH = 12;   // 엿보기: 뚜껑 틈으로 안쪽 눈이 보일 만큼만 연다 / 웃기: 이만큼 들썩인다
// -----------------------------------------

const byte PIN_TRIG = 2, PIN_ECHO = 3;
const byte PIN_IN[4] = {8, 9, 10, 11};
const float STEPS_PER_DEG = 4076.0 / 360.0;   // 반스텝 기준
const byte SEQ[8] = {0b1000, 0b1100, 0b0100, 0b0110, 0b0010, 0b0011, 0b0001, 0b1001};
const byte PING_MS = 50;                       // 초음파를 쏘는 간격
const byte NB = 17;                            // 닫힌 자리에서 크랭크 0, 2, ... 30도와 0점(열림)

long posStep = 0;       // 뚜껑 자리(반스텝). 0 = 0점 = 다 열림. 닫는 쪽이 -. 닫힌 자리 = stepClosed
long stepClosed = 0;    // 닫힌 자리 = -CLOSE_DEG (setup 에서 계산)
long extraSteps = 0;    // 열 때 더 돌리는 몫 = OPEN_DEG - CLOSE_DEG (유격)
long slack = 0;         // 지금 여는 쪽으로 더 돌려야 하는 남은 몫. 닫는 쪽으로 한 스텝이라도 가면 extraSteps 로 채워진다
bool manual = false;    // 손으로 맞추는 중. 스스로 움직이지 않는다
float manDeg = 0;       // 손으로 맞출 때 가려는 각도(0점 기준)
byte phase = 0;
int  lastDir = 0;
unsigned int curUs = START_US;
unsigned long lastStepUs = 0;
int  baseCm[NB];        // 아무것도 없을 때 각 자리에서 보이는 거리(뚜껑 자체가 보이는 자리도 있다)
int  farCm = FAR_CM, nearCm = NEAR_CM;
int  catches = 0;       // 약올린 횟수
bool showDist = false;
bool lidOpen = false;
unsigned long closedAt = 0, waitMs = 1500;

void coils(byte b) { for (byte i = 0; i < 4; i++) digitalWrite(PIN_IN[i], (b >> (3 - i)) & 1); }
void motorOff() { coils(0); }
float zeroDeg() { return posStep / STEPS_PER_DEG; }                   // 0점에서 잰 각도 (닫는 쪽이 -)
float thNow()   { return (posStep - stepClosed) / STEPS_PER_DEG; }    // 닫힌 자리에서 잰 각도 (0 ~ CLOSE_DEG)

// ---- 크랭크 각도 <-> 뚜껑 각도 (크랭크 각도는 닫힌 자리에서 잰 것) ----
float ratioAt(float th) {                      // 뚜껑 각속도 / 크랭크 각속도
  int i = constrain((int)(th / 2.0), 0, NLID - 2);
  return (LID10[i + 1] - LID10[i]) / 20.0;
}
float thForLid(float b) {
  for (byte i = 0; i < NLID - 1; i++)
    if (b * 10 <= LID10[i + 1]) return 2.0 * (i + (b * 10 - LID10[i]) / (float)(LID10[i + 1] - LID10[i]));
  return 2.0 * (NLID - 1);
}
// 뚜껑을 w(도/초)로 움직이려면 이 자리에서 반스텝 간격을 얼마로 해야 하나
unsigned int periodFor(float th, float w, unsigned int fastest) {
  float us = 1e6 * ratioAt(th) / (w * STEPS_PER_DEG);
  if (us < fastest) us = fastest;
  if (us > 30000) us = 30000;
  return (unsigned int)us;
}

// ---- 모터 ----
// 모터만 한 스텝 돌린다. dir +1 = 올리기(열기), -1 = 내리기(닫기).
// 멈췄다 출발하거나 방향을 바꿀 때는 천천히 시작해서 몇 스텝에 걸쳐 빨라진다.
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
// 뚜껑 자리를 세면서 한 스텝.
// 내릴 때는 그대로 센다. 한 번이라도 내렸으면, 다음에 올릴 때 유격 몫(OPEN_DEG - CLOSE_DEG)을 먼저 돌리고 나서 센다.
// 그래서 다 닫았다가 다 열면: 내릴 때 CLOSE_DEG, 올릴 때 OPEN_DEG 를 돈다.
void stepAt(int dir, unsigned int us) {
  pulse(dir, us);
  if (dir < 0) { posStep--; slack = extraSteps; }
  else if (slack > 0) slack--;
  else posStep++;
}
void moveTo(float th, float w) {               // 닫힌 자리에서 th 도인 곳으로 (CLOSE_DEG = 0점). 뚜껑 속도 w(도/초)
  th = constrain(th, 0, CLOSE_DEG);
  long target = stepClosed + lround(th * STEPS_PER_DEG);
  if (target > 0) target = 0;
  int dir = (target > posStep) ? 1 : -1;
  while (posStep != target) stepAt(dir, periodFor(thNow(), w, dir > 0 ? SP_MIN_UP : SP_MIN_DN));
}
// 다 닫혔다. 더 누르지 않고 그대로 쉰다.
void settle() {
  motorOff();
  lidOpen = false;
  closedAt = millis();
  waitMs = random(WAIT_MIN, WAIT_MAX);
}

// ---- 센서 ----
int readCm() {
  digitalWrite(PIN_TRIG, LOW);  delayMicroseconds(3);
  digitalWrite(PIN_TRIG, HIGH); delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  unsigned long us = pulseIn(PIN_ECHO, HIGH, 4000UL);    // 약 60cm 까지만 본다
  int cm = (us == 0) ? 999 : (int)(us / 58);
  if (showDist) Serial.println(cm);
  return cm;
}
// 이 자리에서 이보다 가까운 것이 보이면 손이다
int thrAt(float th) {
  int i = constrain((int)(th / 2.0 + 0.5), 0, NB - 1);
  int t = baseCm[i] - 4;
  return (t > farCm) ? farCm : t;
}
// -1: 이 자리에서는 뚜껑에 가려 못 본다 / 999: 손 없음 / 그 밖: 손까지 거리(cm)
int seen(float th) {
  int t = thrAt(th);
  if (t < 6) return -1;
  int c = readCm();
  return (c < t) ? c : 999;
}
// 손이 멀수록 천천히, 가까울수록 빨리 (뚜껑 속도, 도/초)
float speedFor(int cm) {
  if (cm <= nearCm) return 9999;
  float t = (float)(farCm - cm) / (float)(farCm - nearCm);
  t = constrain(t, 0.0, 1.0);
  return W_SLOW + (W_FAST - W_SLOW) * t * t;
}

// 0점(다 열림)에서 CLOSE_DEG 만큼 닫은 뒤, 조금씩 열면서 아무것도 없을 때 보이는 거리를 자리마다 적어 둔다. 끝나면 0점에 있다.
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

// 손을 보면서 뚜껑을 움직인다. dir -1 = 닫는 중, +1 = 여는 중. cm = 처음 본 손 거리.
// 손이 보이면 그 거리에 맞는 속도로 닫고, 한동안 안 보이면 다시 연다.
// 다 열리면 true, 다 닫히면 false.
bool track(int dir, int cm, float wOpen) {
  unsigned long lastPing = 0, lastSeen = millis();
  if (dir > 0) lastSeen -= (GONE_MS + 1);
  while (true) {
    float th = thNow();
    bool slam = (dir < 0 && cm <= nearCm);            // 가장 빠르게 닫는 중에는 더 볼 것 없이 끝까지 간다
    if (!slam && millis() - lastPing >= PING_MS) {
      int s = seen(th);
      lastPing = millis();
      if (s >= 0 && s < 999) {
        cm = (dir < 0 && s > cm) ? (3 * cm + s) / 4 : s;   // 가까워지는 건 바로, 멀어지는 건 천천히 반영
        lastSeen = lastPing;
        dir = -1;
      } else if (s == 999 && lastPing - lastSeen > GONE_MS) dir = 1;
    }
    if (dir < 0) {
      if (posStep <= stepClosed) break;                    // CLOSE_DEG 만큼 내렸다. 여기까지만
      stepAt(-1, periodFor(th, speedFor(cm), SP_MIN_DN));
    } else {
      if (posStep >= 0) { if (!HOLD_OPEN) motorOff(); lidOpen = true; return true; }   // 0점 = 다 열림
      stepAt(1, periodFor(th, wOpen, SP_MIN_UP));
    }
  }
  settle();
  return false;
}

// ---------------- 다시 여는 방법들 ----------------
bool openNormal() { return track(1, 999, W_OPEN); }
bool openCreepy() { return track(1, 999, W_OPEN / 4); }           // 슬금슬금
bool openPeek() {                                                 // 살짝 열고 눈치 보다가 연다
  moveTo(thForLid(LID_PEEK), 20);
  delay(random(700, 1600));
  if (random(100) < 35) {                                         // 가끔은 도로 닫고 한 번 더 뜸 들인다
    moveTo(0, 150);
    delay(random(500, 1200));
    moveTo(thForLid(LID_PEEK), 20);
    delay(random(400, 900));
  }
  return track(1, 999, W_OPEN);
}
bool openLaugh() {                                                // 뚜껑을 탁탁 들썩이며 낄낄 웃고 연다
  float b = thForLid(LID_LAUGH);
  for (int i = 0; i < 3; i++) { moveTo(b, 90); moveTo(0, 150); }
  delay(300);
  return track(1, 999, W_OPEN);
}

void caught() {
  catches++;
  if (MERCY_AFTER > 0 && catches >= MERCY_AFTER) {   // 봐주기: 열고 8초 동안 가만히 있는다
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
  if (!ok) caught();                    // 여는 도중에 손이 와서 또 닫았다
}

// ---------------- 손으로 맞추기 / 0점 ----------------
void showPos() {
  Serial.print(F("pos ")); Serial.print(zeroDeg(), 1);
  Serial.print(F("   (0 = open, closed = ")); Serial.print(-CLOSE_DEG, 1); Serial.println(')');
}
void enterManual() {
  if (!manual) Serial.println(F("manual: + up 1 deg, - down 1 deg, z = this is zero(open), b = run again"));
  manual = true;
}
// 지금 자리에서 deg 도 만큼 그냥 돌린다(+ 올리기, - 내리기). 한계도 유격 몫도 없이 딱 그만큼만. 스스로 움직이는 것은 멈춘다.
void jog(float deg) {
  if (!manual || lround(manDeg * STEPS_PER_DEG) != posStep) manDeg = zeroDeg();
  enterManual();
  manDeg += deg;                                   // 각도로 더해 두어서 1도씩 여러 번 가도 틀어지지 않는다
  long target = lround(manDeg * STEPS_PER_DEG);
  while (posStep != target) { int d = (target > posStep) ? 1 : -1; pulse(d, JOG_US); posStep += d; }
  slack = 0;
  if (!HOLD_OPEN) motorOff();
  lidOpen = false;
  showPos();
}
// 0점에서 닫았다가 -> 열면서 주변 거리를 잰 뒤 -> 다시 스스로 움직인다
void rescan() {
  calibrate();
  manual = false;
  Serial.println(F("ready"));
}
// 지금 자리를 0점(다 열림)으로 삼는다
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
  posStep = 0;                          // 켠 순간의 자리가 0점(다 열림)
  calibrate();                          // 닫았다가 열면서 주변 거리를 잰다. 처음에는 손을 대지 말 것
  Serial.println(F("ready"));
}

void serialCmd() {
  if (!Serial.available()) return;
  char c = Serial.read();
  if (c == '+') jog(1);                                     // 1도 올리기
  else if (c == '-') jog(-1);                               // 1도 내리기
  else if (c == 'z') setZero();                             // 지금 자리가 0점(열림)
  else if (c == 'p') showPos();
  else if (c == 'b') rescan();
  else if (c == 'o') { moveTo(CLOSE_DEG, W_OPEN); if (!HOLD_OPEN) motorOff(); lidOpen = true; }
  else if (c == 'c') { moveTo(0, 150); settle(); }
  else if (c == 'd') showDist = !showDist;
  else if (c == 'a') {                                      // 0점에서 a 도 내린 자리로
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
  if (manual) {                         // 손으로 맞추는 중에는 스스로 움직이지 않는다
    if (showDist) { readCm(); delay(PING_MS); }
    return;
  }
  if (lidOpen) {
    int s = seen(CLOSE_DEG);
    if (s >= 0 && s < 999) {            // 두 번 연달아 보여야 손으로 친다 (헛반응 막기)
      delay(PING_MS);
      int s2 = seen(CLOSE_DEG);
      if (s2 >= 0 && s2 < 999) { if (!track(-1, min(s, s2), W_OPEN)) caught(); }
    }
    delay(PING_MS);
    return;
  }
  // 닫혀 있을 때는 센서가 뚜껑에 가려 있다. 시간만 보고 다시 연다.
  if (millis() - closedAt > waitMs) reopen();
  delay(25);
}

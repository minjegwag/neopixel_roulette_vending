#include <Arduino.h>
#include <avr/interrupt.h>
#include <Adafruit_NeoPixel.h>
#include <EEPROM.h>
#include <DHT.h>

const int NEO_PIN = 2;
const int BUZZER_PIN = 3;
const int SW1_PIN = 4;
const int MOTOR_PWM = 5;

const int MOTOR_IN1 = 6;
const int MOTOR_IN2 = 7;
const bool HAS_REVERSE = true;
const unsigned long JAM_FWD_MS = 3000;
const unsigned long JAM_REV_MS = 400;
const unsigned long DIR_GAP_MS = 100;
const int RELAY_PIN = 12;
const int RELAY_ON = HIGH, RELAY_OFF = LOW;

const int POT_PIN = A1;
const int CDS_PIN = A2;
const int DHT_PIN = A3;
const int TRIG_PIN = A4;
const int ECHO_PIN = A5;
const bool HAS_RELAY = true;
const unsigned long RELAY_HOLD_MS = 3000;
const bool HAS_MOTOR = true;
const bool FREE_PLAY = false;
const bool HAS_STOCK_LED = false;
const int STOCK_LED = 7;
const int DIR_LEDS[4] = {8, 9, 10,
                         11};
const int STOCK_FULL = 12;
const int PAYOUT = 2;
const int EMPTY_N = STOCK_FULL + 3;
const bool INIT_ON_BOOT = true;
const int WITHDRAW_MAX = STOCK_FULL;
const bool DEBUG_LOG = false;

const int LED_COUNT = 16;

const int ASSIST[5] = {0, 3, 2, 1, 0};
int win_count = 1;
int target_pix = 0;
bool is_win(int i) {
  return i == target_pix;
}

const bool RING_MIRROR = true;
const int RING_OFS = -1;
class Ring : public Adafruit_NeoPixel {
public:
  Ring(uint16_t n, int16_t p, neoPixelType t) : Adafruit_NeoPixel(n, p, t) {}
  void setPixelColor(uint16_t n, uint32_t c) {
    int p = RING_MIRROR ? RING_OFS - (int)n : (int)n + RING_OFS;
    Adafruit_NeoPixel::setPixelColor((p + 2 * LED_COUNT) % LED_COUNT, c);
  }
};
Ring ring(LED_COUNT, NEO_PIN, NEO_GRBW + NEO_KHZ800);
DHT dht(DHT_PIN, DHT22);

class CsPrint : public Print {
public:
  byte cs = 0;
  size_t write(uint8_t c) override {
    cs ^= c;
    return Serial.write(c);
  }
};
CsPrint tx;

void pkt_begin(const __FlashStringHelper* type) {
  Serial.write('$');
  tx.cs = 0;
  tx.print(type);
}
template <typename T> void pkt_add(T v) {
  tx.write(',');
  tx.print(v);
}
void pkt_addf(float v) {
  tx.write(',');
  if (isnan(v))
    tx.print(F("NA"));
  else
    tx.print(v, 1);
}
void pkt_end() {
  Serial.write('*');
  if (tx.cs < 0x10)
    Serial.write('0');
  Serial.print(tx.cs, HEX);
  Serial.write('\n');
}
void evt_begin(const __FlashStringHelper* name) {
  pkt_begin(F("EVT"));
  pkt_add(name);
}

const int COIN_DROP = 60;
const float NEAR_CM = 60.0;
const unsigned long STAY_MS = 6000;
const unsigned long AWAY_MS = 30000;
const float COLD_C = 18.0, HOT_C = 26.0;
const unsigned int START_MS = 180;
const unsigned int STOP_MS = 450;

const unsigned int TOP_MS[5] = {0, 40, 34, 28, 22};
const int ACCEL[5] = {0, 90, 88, 86, 84};
const int DECEL[5] = {0, 112, 110, 108, 106};
const unsigned long AUTO_SLOW_MS = 10000;
const unsigned long MIN_SPIN_MS = 1500;
const int ANG_HOME = 0;
const int ANG_DROP = 180;
const unsigned long MOVE_MS = 500;
const int SHAKE_ANG = 6;
const unsigned int SHAKE_WAIT = 700;
const unsigned int SHAKE_STEP = 150;
const float DAMP_ON = 80.0, DAMP_OFF = 75.0;
const unsigned long DHT_MS = 2500;
const int INTAKE_PWM = 150;
const int DIR_PIX[4] = {
    0, 4, 8, 12};

volatile unsigned int pulse_ticks = 1000;
bool servo_on = false;

ISR(TIMER1_COMPA_vect) {
  PORTC |= (1 << PORTC0);
  OCR1B = pulse_ticks;
}
ISR(TIMER1_COMPB_vect) {
  PORTC &= ~(1 << PORTC0);
}

void servo_write(int angle) {
  unsigned int us = 500 + (long)angle * 1900 / 180;
  noInterrupts();
  pulse_ticks = us * 2;
  interrupts();
}

void servo_attach() {
  DDRC |= (1 << DDC0);
  noInterrupts();
  TCCR1A = 0;
  TCCR1B = (1 << WGM12) | (1 << CS11);
  TCNT1 = 0;
  OCR1A = 39999;
  OCR1B = pulse_ticks;
  TIFR1 = (1 << OCF1A) | (1 << OCF1B);
  TIMSK1 = (1 << OCIE1A) | (1 << OCIE1B);
  interrupts();
  servo_on = true;
}

void servo_detach() {
  TIMSK1 = 0;
  PORTC &= ~(1 << PORTC0);
  servo_on = false;
}

void ring_show() {
  if (servo_on) {
    while (true) {
      noInterrupts();
      unsigned int t = TCNT1;
      unsigned int end = pulse_ticks + 200;
      interrupts();
      if (t > end && t < 37000)
        break;
    }
  }
  ring.show();
}

struct Note {
  unsigned int hz;
  unsigned int ms;
};

const Note MEL_HELLO[] PROGMEM = {{784, 90}, {988, 90}, {1175, 160}};
const Note MEL_COIN[] PROGMEM = {{988, 70}, {1319, 260}};
const Note MEL_START[] PROGMEM = {{659, 70}, {784, 70}, {1047, 140}};
const Note MEL_WIN[] PROGMEM = {{523, 110}, {659, 110}, {784, 110}, {1047, 220},
                        {0, 60},    {784, 110}, {1047, 450}};
const Note MEL_ERR[] PROGMEM = {{220, 150}, {0, 60}, {220, 300}};
const Note MEL_FILL[] PROGMEM = {{1047, 80}, {1319, 80}, {1568, 80}, {2093, 200}};
const Note MEL_LOSE[] PROGMEM = {{392, 240}, {370, 240}, {349, 240}, {330, 600}};
const Note MEL_DAMP[] PROGMEM = {{1760, 80}, {0, 80}, {1760, 80}, {0, 80}, {1760, 80}};
const Note MEL_HI_COLD[] PROGMEM = {{523, 180}, {659, 180}, {784, 360}};
const Note MEL_HI_HOT[] PROGMEM = {{1047, 60}, {1319, 60}, {1568, 60}, {2093, 60}, {1568, 60}, {2093, 160}};
const Note MEL_HI_HUMID[] PROGMEM = {{2093, 60}, {0, 60}, {1568, 60}, {0, 60}, {1175, 140}};

const bool HAS_CAROL = true;
const int CAROL_SONG = 1;
#define Q 240
const Note MEL_JINGLE[] PROGMEM = {
    {659, Q},     {659, Q},     {659, Q * 2}, {659, Q},     {659, Q},     {659, Q * 2},
    {659, Q},     {784, Q},     {523, Q * 3 / 2}, {587, Q / 2}, {659, Q * 4},
    {698, Q},     {698, Q},     {698, Q * 3 / 2}, {698, Q / 2}, {698, Q}, {659, Q}, {659, Q},
    {659, Q / 2}, {659, Q / 2}, {659, Q},     {587, Q},     {587, Q},     {659, Q},
    {587, Q * 2}, {784, Q * 2},
    {659, Q},     {659, Q},     {659, Q * 2}, {659, Q},     {659, Q},     {659, Q * 2},
    {659, Q},     {784, Q},     {523, Q * 3 / 2}, {587, Q / 2}, {659, Q * 4},
    {698, Q},     {698, Q},     {698, Q * 3 / 2}, {698, Q / 2}, {698, Q}, {659, Q}, {659, Q},
    {659, Q / 2}, {659, Q / 2}, {784, Q},     {784, Q},     {698, Q},     {587, Q},
    {523, Q * 4}, {0, Q * 4}};
#undef Q

#define Q 420
#define E (Q / 2)
const Note MEL_WISH[] PROGMEM = {
    {294, Q},
    {392, Q}, {392, E}, {440, E}, {392, E}, {370, E},
    {330, Q}, {330, Q}, {330, Q},
    {440, Q}, {440, E}, {494, E}, {440, E}, {392, E},
    {370, Q}, {294, Q}, {294, Q},
    {494, Q}, {494, E}, {523, E}, {494, E}, {440, E},
    {392, Q}, {330, Q}, {294, E}, {294, E},
    {330, Q}, {440, Q}, {370, Q},
    {392, Q * 3},
    {0, Q * 6}};
#undef E
#undef Q

const Note* const MEL_CAROL = CAROL_SONG == 1 ? MEL_WISH : MEL_JINGLE;
const int CAROL_LEN = CAROL_SONG == 1 ? sizeof(MEL_WISH) / sizeof(Note) : sizeof(MEL_JINGLE) / sizeof(Note);

const Note* mel = nullptr;
int mel_len = 0, mel_idx = 0;
unsigned long mel_t = 0;
byte mel_gate = 90;

void start_note() {
  mel_t = millis();
  unsigned int hz = pgm_read_word(&mel[mel_idx].hz);
  if (hz)
    tone(BUZZER_PIN, hz, pgm_read_word(&mel[mel_idx].ms) * (unsigned long)mel_gate / 100);
  else
    noTone(BUZZER_PIN);
}
void play(const Note* m, int n) {
  mel = m;
  mel_len = n;
  mel_idx = 0;
  mel_gate = (m == MEL_WISH) ? 75 : 90;
  start_note();
}
#define PLAY(m) play(m, sizeof(m) / sizeof(m[0]))

void melody_update() {
  if (!mel)
    return;
  if (millis() - mel_t >= pgm_read_word(&mel[mel_idx].ms)) {
    mel_idx++;
    if (mel_idx >= mel_len) {
      mel = nullptr;
      noTone(BUZZER_PIN);
      return;
    }
    start_note();
  }
}

void tick(unsigned int hz) {
  if (!mel)
    tone(BUZZER_PIN, hz, 6);
}

volatile bool sw1_irq = false;
ISR(PCINT2_vect) {
  sw1_irq = true;
}

int sw1_last = HIGH;
unsigned long sw1_t = 0;
bool sw1_check = false;
bool sw1_pressed() {
  if (sw1_irq) {
    noInterrupts();
    sw1_irq = false;
    interrupts();
    sw1_check = true;
    sw1_t = millis();
  }
  if (!sw1_check)
    return false;
  int now = (PIND & (1 << PIND4)) ? HIGH : LOW;
  if (now == sw1_last) {
    sw1_check = false;
    return false;
  }
  if (millis() - sw1_t < 40)
    return false;
  sw1_last = now;
  sw1_check = false;
  return now == LOW;
}
bool ser_sw1 = false;

extern unsigned long coin_mute_until;
long cds_base16 = 0;
bool coin_dark = false;
unsigned long cds_t = 0, dark_t = 0;
int cds_now = 0;
int cds_min = 1023;
int cds_max = 0;
bool rigged = false;

bool coin_check() {
  unsigned long now = millis();
  if (now - cds_t < 2)
    return false;
  cds_t = now;
  cds_now = analogRead(CDS_PIN);

  if ((long)(coin_mute_until - now) > 0 || servo_on) {
    cds_base16 = (long)cds_now * 16;
    coin_dark = false;
    return false;
  }
  if (cds_now < cds_min)
    cds_min = cds_now;
  if (cds_now > cds_max)
    cds_max = cds_now;
  int base = cds_base16 / 16;

  if (!coin_dark) {
    if (cds_now < base - COIN_DROP) {
      coin_dark = true;
      dark_t = now;
      return true;
    }
    static byte slow_k = 0;
    if (++slow_k >= 16) {
      slow_k = 0;
      cds_base16 += cds_now - base;
    }
  } else if (cds_now > base - COIN_DROP / 2
             || now - dark_t > 2000) {
    if (now - dark_t > 2000)
      cds_base16 = (long)cds_now * 16;
    coin_dark = false;
  }
  return false;
}

float read_distance() {
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  unsigned long t = pulseIn(ECHO_PIN, HIGH, 12000);
  return t ? t / 58.0 : -1;
}

int stock = 0;

void stock_set(int n) {
  stock = constrain(n, 0, 250);
  EEPROM.update(0, stock);
}

void draw_dirs(byte mask) {
  for (int d = 0; d < 4; d++)
    digitalWrite(DIR_LEDS[d], (mask >> d) & 1 ? LOW : HIGH);
}

int pix_dir(int p) {
  return ((p + 2) % LED_COUNT) / 4;
}

void draw_stock() {
  if (!HAS_STOCK_LED)
    return;
  bool on = stock >= PAYOUT || (millis() / 250) % 2;
  digitalWrite(STOCK_LED, on ? LOW : HIGH);
}

unsigned long pot_t = 0, preview_until = 0;
unsigned long pot_move_until = 0;
int pot_ref = -1;
int pot_raw = -1;
int level_fix = 0;

void pot_update() {
  if (millis() - pot_t < 50)
    return;
  pot_t = millis();
  int raw = 0;
  for (int k = 0; k < 4; k++)
    raw += analogRead(POT_PIN);
  raw = 1023 - raw / 4;
  pot_raw = raw;
  static byte pot_hits = 0;
  if (pot_ref < 0)
    pot_ref = raw;
  else if (abs(raw - pot_ref) > 40) {
    if (++pot_hits >= 2) {
      pot_hits = 0;
      pot_ref = raw;
      pot_move_until = millis() + 1500;
      Serial.print(F("[POT] turning raw="));
      Serial.println(raw);
    }
  } else
    pot_hits = 0;
  if (level_fix)
    return;
  int lo = (win_count - 1) * 256, hi = win_count * 256;
  if (raw < lo - 20 || raw >= hi + 20) {
    win_count = raw / 256 + 1;
    preview_until = millis() + 1500;
    tone(BUZZER_PIN, 600 + win_count * 200, 40);
    Serial.print(F("[LEVEL] win slots="));
    Serial.println(win_count);
    evt_begin(F("LEVEL"));
    pkt_add(win_count);
    pkt_end();
  }
}

void draw_preview() {
  ring.clear();
  for (int d = 0; d < win_count; d++)
    ring.setPixelColor(DIR_PIX[d], ring.Color(200, 130, 0, 30));
  ring_show();
}

enum Disp { D_IDLE, D_OUT, D_BACK, D_REST, D_SHAKE };
Disp ds = D_IDLE;
int disp_left = 0, shake_left = 0;
unsigned long ds_t = 0;
unsigned int ds_wait = MOVE_MS;

void dispense(int n) {
  disp_left = n;
  servo_attach();
  servo_write(ANG_DROP);
  ds = D_OUT;
  ds_t = millis();
  ds_wait = MOVE_MS;
}

void shake() {
  if (ds != D_IDLE)
    return;
  shake_left = 6;
  servo_write(ANG_HOME);
  servo_attach();
  ds = D_SHAKE;
  ds_t = millis();
  ds_wait = SHAKE_WAIT;
}

void dispense_update() {
  unsigned long now = millis();
  if (ds == D_IDLE || now - ds_t < ds_wait)
    return;
  ds_t = now;
  if (ds == D_SHAKE) {
    shake_left--;
    servo_write(shake_left % 2 ? ANG_HOME + SHAKE_ANG : ANG_HOME);
    ds_wait = SHAKE_STEP;
    if (shake_left <= 0)
      ds = D_REST;
  } else if (ds == D_OUT) {
    servo_write(ANG_HOME);
    ds = D_BACK;
  } else if (ds == D_BACK) {
    disp_left--;
    stock_set(stock - 1);
    Serial.print(F("[PAY] 100  stock="));
    Serial.println(stock);
    evt_begin(F("PAY"));
    pkt_add(stock);
    pkt_end();
    if (disp_left > 0) {
      servo_write(ANG_DROP);
      ds = D_OUT;
    } else
      ds = D_REST;
  } else {
    servo_detach();
    coin_mute_until = now + 300;
    ds = D_IDLE;
  }
}

float temp_c = NAN, rh = NAN;
bool damp = false, damp_test = false;
unsigned long dht_t = 0;

void dht_update(unsigned long now, bool quiet) {
  if (!quiet || now - dht_t < DHT_MS)
    return;
  dht_t = now;
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  if (isnan(h) || isnan(t))
    return;
  rh = h + (damp_test ? 30 : 0);
  temp_c = t;
  if (!damp && rh >= DAMP_ON) {
    damp = true;
    PLAY(MEL_DAMP);
    Serial.print(F("[DAMP] rh="));
    Serial.print(rh, 1);
    Serial.println(F(" condensation risk"));
    evt_begin(F("DAMP"));
    pkt_addf(rh);
    pkt_end();
  } else if (damp && rh < DAMP_OFF) {
    damp = false;
    Serial.print(F("[DRY] rh="));
    Serial.println(rh, 1);
    evt_begin(F("DRY"));
    pkt_addf(rh);
    pkt_end();
  }
}

uint32_t temp_color(int div) {
  int k = isnan(temp_c) ? 0 : constrain((int)((temp_c - 18.0) * 256 / 12), 0, 256);
  return ring.Color(220L * k / 256 / div, (40 + 50L * k / 256) / div, 200L * (256 - k) / 256 / div,
                    0);
}

int mot_pwm = 0;
unsigned long mot_t = 0, motor_test_until = 0, coin_mute_until = 0;
bool open_state = false;
bool shop_on = true;

unsigned long relay_t = 0;
void relay_update(bool open_now) {
  if (!HAS_RELAY || open_now == open_state || millis() - relay_t < RELAY_HOLD_MS)
    return;
  open_state = open_now;
  relay_t = millis();
  digitalWrite(RELAY_PIN, open_now ? RELAY_ON : RELAY_OFF);
  coin_mute_until = millis() + 500;
  Serial.println(open_now ? F("[OPEN] relay on") : F("[CLOSED] relay off"));
  evt_begin(open_now ? F("OPEN") : F("CLOSE"));
  pkt_end();
}

bool mot_rev = false;
unsigned long dir_t = 0;
unsigned long gap_until = 0;
void motor_update(unsigned long now, bool want) {
  if (!HAS_MOTOR || now - mot_t < 20)
    return;
  mot_t = now;
  if ((long)(motor_test_until - now) > 0)
    want = true;
  int target = want ? INTAKE_PWM : 0;
  if (mot_pwm != target)
    coin_mute_until = now + 300;
  if (mot_pwm < target)
    mot_pwm = min(mot_pwm + 10, target);
  else if (mot_pwm > target)
    mot_pwm = max(mot_pwm - 20, target);

  if (mot_pwm == 0) {
    mot_rev = false;
    dir_t = now;
    gap_until = now;
  } else if (!mot_rev && now - dir_t >= JAM_FWD_MS + DIR_GAP_MS) {
    mot_rev = true;
    dir_t = now;
    gap_until = now + DIR_GAP_MS;
  } else if (mot_rev && now - dir_t >= JAM_REV_MS + DIR_GAP_MS) {
    mot_rev = false;
    dir_t = now;
    gap_until = now + DIR_GAP_MS;
  }
  bool gap = (long)(gap_until - now) > 0;
  if (mot_rev || gap)
    coin_mute_until = now + 300;
  digitalWrite(MOTOR_IN1, mot_pwm > 0 && !mot_rev && !gap ? HIGH : LOW);
  if (HAS_REVERSE)
    digitalWrite(MOTOR_IN2, mot_pwm > 0 && mot_rev && !gap ? HIGH : LOW);
  analogWrite(MOTOR_PWM, mot_pwm);
}

uint32_t slot_color(int i, int div) {
  if (is_win(i))
    return ring.Color(200 / div, 130 / div, 0, 0);
  if (i % 2)
    return ring.Color(160 / div, 0, 20 / div, 0);
  return ring.Color(0, 30 / div, 160 / div, 0);
}

void draw_board(int pos, bool ball) {
  for (int i = 0; i < LED_COUNT; i++)
    ring.setPixelColor(i, slot_color(i, 8));
  if (ball)
    ring.setPixelColor(pos, ring.Color(40, 40, 40, 200));
  ring_show();
}

enum Mood { COLD, MILD, HOT, HUMID };
Mood mood = MILD;
const unsigned int GREET_MS[4] = {120, 80, 45, 100};

Mood pick_mood() {
  if (damp)
    return HUMID;
  if (isnan(temp_c))
    return MILD;
  if (temp_c < COLD_C)
    return COLD;
  if (temp_c >= HOT_C)
    return HOT;
  return MILD;
}

const __FlashStringHelper* mood_name(Mood m) {
  switch (m) {
  case COLD: return F("COLD");
  case HOT: return F("HOT");
  case HUMID: return F("HUMID");
  default: return F("MILD");
  }
}

uint32_t greet_color(Mood m) {
  switch (m) {
  case COLD: return ring.Color(0, 60, 255, 40);
  case HOT: return ring.Color(255, 90, 0, 20);
  case HUMID: return ring.Color(0, 180, 200, 40);
  default: return ring.Color(40, 40, 40, 200);
  }
}

void play_greet(Mood m) {
  switch (m) {
  case COLD: PLAY(MEL_HI_COLD); break;
  case HOT: PLAY(MEL_HI_HOT); break;
  case HUMID: PLAY(MEL_HI_HUMID); break;
  default: PLAY(MEL_HELLO); break;
  }
}

void draw_greet(unsigned long now) {
  for (int i = 0; i < LED_COUNT; i++)
    ring.setPixelColor(i, slot_color(i, 8));
  ring.setPixelColor((now / GREET_MS[mood]) % LED_COUNT, greet_color(mood));
  ring_show();
}

enum State { IDLE, READY, SPIN, SLOW, RESULT };
State st = IDLE;
unsigned long st_t = 0, frame_t = 0, step_t = 0, sonar_t = 0, near_t = 0, away_t = 0;

const unsigned long COIN_FX_MS = 1400;
unsigned long coin_fx_t = 0;
bool coin_fx = false;
int credits = 0, pos = 0, slow_left = 0;
unsigned int step_ms = START_MS;
bool near = false, win = false;
float dist = -1;

int steps_to_stop() {
  unsigned int m = step_ms;
  int n = 0;
  do {
    n++;
    m = m * DECEL[win_count] / 100 + 1;
  } while (m <= STOP_MS);
  return n;
}

int target_dir = 0;
int start_dir = 0;
void new_start() {
  start_dir = random(0, 4);
  pos = DIR_PIX[start_dir];
}

void go(State s) {
  st = s;
  st_t = millis();
  away_t = st_t;
  if (s == READY)
    new_start();
}

int init_phase = 0;

char rx_buf[64];
byte rx_n = 0;
bool rx_long = false;
bool rx_line() {
  while (Serial.available()) {
    char ch = Serial.read();
    if (ch == '\r')
      continue;
    if (ch == '\n') {
      if (rx_n == 0 && !rx_long)
        continue;
      rx_buf[rx_n] = 0;
      rx_n = 0;
      return true;
    }
    if (rx_n < sizeof(rx_buf) - 1)
      rx_buf[rx_n++] = ch;
    else
      rx_long = true;
  }
  return false;
}
bool is_cmd(const char* w) {
  return strcmp(rx_buf, w) == 0;
}

bool init_update(unsigned long now) {
  if (init_phase == 0)
    return false;
  coin_mute_until = now + 300;
  static bool init_skip = false;
  if (init_phase == 1 && !init_skip && (sw1_pressed() || ser_sw1)) {
    ser_sw1 = false;
    init_skip = true;
    if (disp_left > 1)
      disp_left = 1;
    Serial.println(F("[INIT] skip -> main"));
  }
  if (init_phase == 1 && init_skip && ds == D_IDLE) {
    init_skip = false;
    init_phase = 0;
    stock_set(STOCK_FULL);
    PLAY(MEL_FILL);
    Serial.print(F("[FILL] stock="));
    Serial.println(stock);
    evt_begin(F("FILL"));
    pkt_add(stock);
    pkt_end();
    return false;
  }
  if (init_phase == 1 && ds == D_IDLE) {
    stock_set(0);
    init_phase = 2;
    PLAY(MEL_HELLO);
    Serial.print(F("[INIT] empty. put "));
    Serial.print(STOCK_FULL);
    Serial.println(F(" coins in the hopper, then press SW1"));
  }
  if (init_phase == 3) {
    draw_dirs(1 << ((now / 150) % 4));
    if (now - frame_t >= 30) {
      frame_t = now;
      ring.clear();
      for (int k = 0; k < 3; k++)
        ring.setPixelColor((now / 60 + k * 5) % LED_COUNT, ring.Color(200, 20, 0, 0));
      ring_show();
    }
    if ((sw1_pressed() || ser_sw1) && disp_left > 1) {
      ser_sw1 = false;
      disp_left = 1;
      Serial.println(F("[OUT] stop"));
    }
    ser_sw1 = false;
    if (ds == D_IDLE) {
      init_phase = 0;
      PLAY(MEL_FILL);
      Serial.print(F("[OUT] done  stock="));
      Serial.println(stock);
      evt_begin(F("OUTEND"));
      pkt_add(stock);
      pkt_end();
    }
  }
  if (init_phase == 2) {
    draw_dirs((now / 300) % 2 ? 0x0F : 0);
    if (now - frame_t >= 30) {
      frame_t = now;
      uint32_t c = (now / 300) % 2 ? ring.Color(0, 0, 0, 120) : 0;
      for (int i = 0; i < LED_COUNT; i++)
        ring.setPixelColor(i, c);
      ring_show();
    }
    if (sw1_pressed() || ser_sw1) {
      ser_sw1 = false;
      stock_set(STOCK_FULL);
      init_phase = 0;
      PLAY(MEL_FILL);
      Serial.print(F("[FILL] stock="));
      Serial.println(stock);
      evt_begin(F("FILL"));
      pkt_add(stock);
      pkt_end();
    }
  }
  return true;
}

unsigned int stream_ms = 1000;
unsigned long sta_t = 0;
int coin_add = 0;

const __FlashStringHelper* state_name() {
  if (init_phase == 3)
    return F("OUT");
  if (init_phase)
    return F("INIT");
  switch (st) {
  case IDLE: return F("IDLE");
  case READY: return F("READY");
  case SPIN: return F("SPIN");
  case SLOW: return F("SLOW");
  default: return F("RESULT");
  }
}

void send_sta() {
  pkt_begin(F("STA"));
  pkt_add(state_name());
  pkt_add(credits);
  pkt_add(stock);
  pkt_add(win_count);
  pkt_add("URDL"[target_dir]);
  if (dist < 0)
    pkt_add(-1);
  else
    pkt_addf(dist);
  pkt_addf(temp_c);
  pkt_addf(rh);
  pkt_add(cds_now);
  pkt_add(pot_raw);
  pkt_add(mot_rev ? -mot_pwm : mot_pwm);
  pkt_add(open_state ? 1 : 0);
  pkt_add(shop_on ? 1 : 0);
  pkt_end();
}

void nak(const char* cmd, const __FlashStringHelper* code) {
  pkt_begin(F("NAK"));
  pkt_add(cmd);
  pkt_add(code);
  pkt_end();
}
void ack(const char* cmd) {
  pkt_begin(F("ACK"));
  pkt_add(cmd);
}

void run_cmd(unsigned long now) {
  char* star = strchr(rx_buf, '*');
  if (!star || strlen(star) != 3 || !isxdigit(star[1]) || !isxdigit(star[2])) {
    nak("?", F("FMT"));
    return;
  }
  *star = 0;
  char* c = rx_buf + 1;
  byte sum = 0;
  for (char* q = c; *q; q++)
    sum ^= *q;
  if (sum != strtol(star + 1, nullptr, 16)) {
    nak("?", F("CS"));
    return;
  }
  long arg = -1;
  char* comma = strchr(c, ',');
  if (comma) {
    *comma = 0;
    char* end;
    arg = strtol(comma + 1, &end, 10);
    if (end == comma + 1 || *end || arg < 0) {
      nak(c, F("ARG"));
      return;
    }
  }
  bool idle = init_phase == 0 && (st == IDLE || st == READY);

  if (!strcmp(c, "PING")) {
    ack(c);
    pkt_add(now / 1000);
    pkt_end();
  } else if (!strcmp(c, "GET")) {
    send_sta();
  } else if (!strcmp(c, "STREAM")) {
    if (!(arg == 0 || (arg >= 200 && arg <= 5000)))
      return nak(c, F("ARG"));
    stream_ms = arg;
    ack(c);
    pkt_add(arg);
    pkt_end();
  } else if (!strcmp(c, "COIN")) {
    if (arg == -1)
      arg = 1;
    if (arg < 1 || arg > 9)
      return nak(c, F("ARG"));
    if (init_phase)
      return nak(c, F("BUSY"));
    coin_add += arg;
    ack(c);
    pkt_add(credits + coin_add);
    pkt_end();
  } else if (!strcmp(c, "START")) {
    bool ok = init_phase == 1 || init_phase == 2 ||
              (init_phase == 0 && ((st == READY && !coin_fx) || st == SPIN || st == SLOW));
    if (arg != -1)
      return nak(c, F("ARG"));
    if (!ok)
      return nak(c, F("BUSY"));
    ser_sw1 = true;
    ack(c);
    pkt_end();
  } else if (!strcmp(c, "STOP")) {
    if (init_phase != 3)
      return nak(c, F("BUSY"));
    ser_sw1 = true;
    ack(c);
    pkt_end();
  } else if (!strcmp(c, "OUT")) {
    if (arg == -1)
      arg = WITHDRAW_MAX;
    if (arg < 1 || arg > WITHDRAW_MAX)
      return nak(c, F("ARG"));
    if (!idle || ds != D_IDLE || stock == 0)
      return nak(c, F("BUSY"));
    init_phase = 3;
    dispense(arg);
    ack(c);
    pkt_add(arg);
    pkt_end();
  } else if (!strcmp(c, "LEVEL")) {
    if (arg < 0 || arg > 4)
      return nak(c, F("ARG"));
    if (!idle)
      return nak(c, F("BUSY"));
    level_fix = arg;
    if (arg) {
      win_count = arg;
      preview_until = now + 1500;
    }
    ack(c);
    pkt_add(arg);
    pkt_end();
  } else if (!strcmp(c, "SHOP")) {
    if (arg != 0 && arg != 1)
      return nak(c, F("ARG"));
    shop_on = arg;
    ack(c);
    pkt_add(arg);
    pkt_end();
  } else
    nak(c, F("CMD"));
}

void text_cmd(unsigned long now) {
  for (char* q = rx_buf; *q; q++)
    if (*q >= 'A' && *q <= 'Z')
      *q += 32;
  if (init_phase) {
    if (is_cmd("s"))
      ser_sw1 = true;
    return;
  }
  char cmd = rx_buf[1] ? 0 : rx_buf[0];
  if (cmd == 'c' || is_cmd("coin")) {
    coin_add++;
    Serial.println(F("[TEST] coin (serial)"));
  }
  if ((is_cmd("out") || is_cmd("인출")) && ds == D_IDLE && (st == IDLE || st == READY)) {
    init_phase = 3;
    dispense(WITHDRAW_MAX);
    Serial.print(F("[OUT] withdraw up to "));
    Serial.print(WITHDRAW_MAX);
    Serial.println(F("  (SW1 or s = stop)"));
  }
  if (cmd == 'p' && ds == D_IDLE)
    dispense(1);
  if (cmd == 'j') {
    shake();
    Serial.println(F("[TEST] shake"));
  }
  if (cmd == 'f') {
    stock_set(STOCK_FULL);
    Serial.println(F("[TEST] stock=12"));
  }
  if (cmd == 'e') {
    stock_set(0);
    Serial.println(F("[TEST] stock=0"));
  }
  if (cmd == 'h') {
    servo_write(ANG_HOME);
    servo_attach();
    Serial.println(F("[TEST] servo HOME"));
  }
  if (cmd == 'o') {
    servo_write(ANG_DROP);
    servo_attach();
    Serial.println(F("[TEST] servo DROP"));
  }
  if (cmd == 'x') {
    servo_detach();
    Serial.println(F("[TEST] servo off"));
  }
  if (cmd == 'd') {
    damp_test = !damp_test;
    dht_t = 0;
    Serial.println(damp_test ? F("[TEST] rh +30") : F("[TEST] rh normal"));
  }
  if (cmd == 's')
    ser_sw1 = true;
  if (cmd == 'm') {
    motor_test_until = now + 2000;
    Serial.println(HAS_MOTOR ? F("[TEST] intake 2s") : F("[TEST] HAS_MOTOR=false"));
  }
}

void serial_poll(unsigned long now) {
  if (stream_ms && now - sta_t >= stream_ms) {
    sta_t = now;
    send_sta();
  }
  if (!rx_line())
    return;
  if (rx_long) {
    rx_long = false;
    nak("?", F("LONG"));
  } else if (rx_buf[0] == '$')
    run_cmd(now);
  else
    text_cmd(now);
}

void setup() {
  Serial.begin(9600);
  pinMode(SW1_PIN, INPUT_PULLUP);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  if (HAS_STOCK_LED)
    pinMode(STOCK_LED, OUTPUT);
  for (int i = 0; i < 4; i++) {
    pinMode(DIR_LEDS[i], OUTPUT);
    digitalWrite(DIR_LEDS[i], HIGH);
  }
  if (HAS_RELAY) {
    digitalWrite(RELAY_PIN, RELAY_OFF);
    pinMode(RELAY_PIN, OUTPUT);
  }
  if (HAS_MOTOR) {
    pinMode(MOTOR_IN1, OUTPUT);
    digitalWrite(MOTOR_IN1, LOW);
    if (HAS_REVERSE) {
      pinMode(MOTOR_IN2, OUTPUT);
      digitalWrite(MOTOR_IN2, LOW);
    }
    pinMode(MOTOR_PWM, OUTPUT);
    analogWrite(MOTOR_PWM, 0);
  }
  stock = EEPROM.read(0);
  if (stock == 255)
    stock_set(0);
  delay(50);
  bool refill = INIT_ON_BOOT || digitalRead(SW1_PIN) == LOW;
  sw1_last = digitalRead(SW1_PIN);

  PCMSK2 |= (1 << PCINT20);
  PCIFR = (1 << PCIF2);
  PCICR |= (1 << PCIE2);
  draw_stock();
  dht.begin();

  ring.begin();
  ring.clear();
  ring.show();

  servo_write(ANG_HOME);
  servo_attach();
  delay(600);
  servo_detach();

  delay(100);
  cds_base16 = (long)analogRead(CDS_PIN) * 16;
  win_count = (1023 - analogRead(POT_PIN)) / 256 + 1;
  randomSeed(analogRead(CDS_PIN) * 31 + micros());
  target_dir = random(0, 4);
  target_pix = DIR_PIX[target_dir];
  Serial.print(F("ROULETTE READY  target="));
  Serial.println("URDL"[target_dir]);
  if (refill) {
    init_phase = 1;
    PLAY(MEL_FILL);
    Serial.println(F("[INIT] emptying..."));
    dispense(EMPTY_N);
  }
  dht_t = millis() - DHT_MS + 1000;
}

void loop() {
  unsigned long now = millis();
  serial_poll(now);
  melody_update();
  dispense_update();
  if (init_update(now)) {
    motor_update(now, false);
    if (mel == MEL_CAROL) {
      mel = nullptr;
      noTone(BUZZER_PIN);
    }
    draw_stock();
    return;
  }
  relay_update(shop_on);
  bool m_person = near || (near_t && now - near_t < STAY_MS);
  bool m_pot = (long)(pot_move_until - now) > 0;
  bool m_state = st == IDLE || st == READY;
  bool m_open = shop_on && (open_state || !HAS_RELAY) && credits == 0;
  bool m_want = m_person && !m_pot && m_state && m_open;
  static bool m_last = false;
  if (m_want != m_last) {
    m_last = m_want;
    Serial.print(m_want ? F("[MOTOR] on") : F("[MOTOR] off :"));
    if (!m_want) {
      if (!m_person) Serial.print(F(" no person"));
      if (m_pot) Serial.print(F(" pot"));
      if (!m_state) Serial.print(F(" spinning"));
      if (!m_open) Serial.print(F(" coin in/closed"));
    }
    Serial.print(F("  dist="));
    Serial.println(dist, 1);
  }
  motor_update(now, m_want);
  if (HAS_CAROL) {
    if (mot_pwm > 0 && !mel)
      play(MEL_CAROL, CAROL_LEN);
    else if (mot_pwm == 0 && mel == MEL_CAROL) {
      mel = nullptr;
      noTone(BUZZER_PIN);
    }
  }

  bool coin = coin_check();
  coin = coin || coin_add > 0;

  if (coin) {
    away_t = now;
    int n = max(coin_add, 1);
    coin_add = 0;
    stock_set(stock + n);
    credits += n;
    PLAY(MEL_COIN);
    coin_fx = true;
    coin_fx_t = now;
    shake();
    Serial.print(F("[COIN] credits="));
    Serial.print(credits);
    Serial.print(F(" stock="));
    Serial.println(stock);
    evt_begin(F("COIN"));
    pkt_add(n);
    pkt_add(credits);
    pkt_end();
    if (st == IDLE)
      go(READY);
  }
  if (FREE_PLAY) {
    if (credits == 0)
      credits = 1;
    if (stock < PAYOUT)
      stock_set(STOCK_FULL);
    if (st == IDLE)
      go(READY);
  }
  draw_stock();
  bool sw1 = sw1_pressed() || ser_sw1;
  ser_sw1 = false;
  if (st == IDLE || st == READY)
    pot_update();
  dht_update(now, (st == IDLE || st == READY) && (!mel || mel == MEL_CAROL) && !servo_on);

  if ((st == IDLE || st == READY) && now - sonar_t >= 150) {
    sonar_t = now;
    dist = read_distance();
    bool n = dist > 0 && dist < NEAR_CM;
    if (n && !near) {
      mood = pick_mood();
      if (st == IDLE)
        play_greet(mood);
    }
    if (n != near) {
      Serial.print(n ? F("[NEAR] dist=") : F("[GONE] dist="));
      Serial.print(dist, 1);
      if (n) {
        Serial.print(F(" mood="));
        Serial.print(mood_name(mood));
      }
      Serial.println();
      evt_begin(n ? F("NEAR") : F("GONE"));
      pkt_addf(dist);
      if (n)
        pkt_add(mood_name(mood));
      pkt_end();
    }
    near = n;
    if (n)
      near_t = away_t = now;
  }

  switch (st) {
  case IDLE:
    draw_dirs(1 << target_dir);
    if (now - frame_t >= 30) {
      frame_t = now;
      if (now < preview_until) {
        draw_preview();
      } else if (damp) {
        for (int i = 0; i < LED_COUNT; i++) {
          int w = (now / 6 + i * 32) % 512;
          if (w > 255)
            w = 511 - w;
          ring.setPixelColor(i, ring.Color(0, w / 4, w / 2, 0));
        }
        ring_show();
      } else if (near) {
        draw_greet(now);
      } else {
        int b = (now / 8) % 512;
        if (b > 255)
          b = 511 - b;
        for (int i = 0; i < LED_COUNT; i++)
          ring.setPixelColor(i, is_win(i) ? ring.Color(b * 3 / 10 + 2, b / 5 + 1, 0, 0)
                                          : temp_color(24));
        ring_show();
      }
    }
    break;

  case READY:
    if (!coin_fx && !near && now - away_t >= AWAY_MS) {
      Serial.print(F("[TIMEOUT] credits="));
      Serial.println(credits);
      evt_begin(F("TIMEOUT"));
      pkt_add(credits);
      pkt_end();
      credits = 0;
      go(IDLE);
      break;
    }
    if (coin_fx) {
      unsigned long t = now - coin_fx_t;
      if (t >= COIN_FX_MS) {
        coin_fx = false;
        Serial.println(F("[READY] press SW1"));
      } else if (now - frame_t >= 30) {
        frame_t = now;
        ring.clear();
        if (t < 800) {
          int n = t * LED_COUNT / 800 + 1;
          for (int k = 0; k < n; k++)
            ring.setPixelColor((pos + k) % LED_COUNT, ring.Color(200, 130, 0, 30));
        } else if ((t - 800) / 150 % 2 == 0) {
          for (int i = 0; i < LED_COUNT; i++)
            ring.setPixelColor(i, ring.Color(255, 170, 0, 120));
        }
        ring_show();
      }
      draw_dirs((now / 100) % 4 == 0 ? 0x0F : 0);
      break;
    }
    draw_dirs(1 << target_dir);
    if (now - frame_t >= 30) {
      frame_t = now;
      if (now < preview_until)
        draw_preview();
      else {
        for (int i = 0; i < LED_COUNT; i++)
          ring.setPixelColor(i, slot_color(i, 8));
        for (int d = 0; d < 4; d++)
          ring.setPixelColor(DIR_PIX[d], slot_color(DIR_PIX[d], 8) | ((uint32_t)20 << 24));
        if ((now / 250) % 2)
          ring.setPixelColor(pos, ring.Color(40, 40, 40, 200));
        ring_show();
      }
    }
    if (sw1) {
      credits--;
      rigged = stock < PAYOUT;
      if (rigged) {
        Serial.println(F("[EMPTY] stock low -> this game loses"));
        evt_begin(F("EMPTY"));
        pkt_add(stock);
        pkt_end();
      }
      PLAY(MEL_START);
      step_ms = START_MS;
      step_t = now;
      go(SPIN);
      Serial.print(F("[SPIN] from "));
      Serial.print("URDL"[start_dir]);
      Serial.print(F(" -> target "));
      Serial.println("URDL"[target_dir]);
      evt_begin(F("GAME"));
      pkt_add(win_count);
      pkt_add("URDL"[start_dir]);
      pkt_end();
    }
    break;

  case SPIN:
  case SLOW:
    draw_dirs(1 << target_dir);
    if (sw1 && now - st_t < MIN_SPIN_MS)
      sw1 = false;
    if (sw1)
      Serial.println(F("[SW1] stop"));
    if (st == SPIN && (sw1 || now - st_t > AUTO_SLOW_MS)) {
      if (!sw1)
        Serial.println(F("[AUTO] 10s -> slow"));
      int left = steps_to_stop() + random(0, 3);
      int d = (target_pix - (pos + left) % LED_COUNT + LED_COUNT) % LED_COUNT;
      if (d > LED_COUNT / 2)
        d -= LED_COUNT;
      if (rigged) {
        if (d == 0)
          left++;
      } else if (d != 0 && abs(d) <= ASSIST[win_count] && left + d >= 1) {
        left += d;
        Serial.print(F("[ASSIST] "));
        Serial.println(d);
      }
      slow_left = left;
      go(SLOW);
    }
    if (now - step_t >= step_ms) {
      step_t = now;
      pos = (pos + 1) % LED_COUNT;
      draw_board(pos, true);
      tick(1800 - min(step_ms, STOP_MS) * 2);
      if (st == SPIN && step_ms > TOP_MS[win_count]) {
        step_ms = step_ms * ACCEL[win_count] / 100;
        if (step_ms < TOP_MS[win_count])
          step_ms = TOP_MS[win_count];
      }
      if (st == SLOW) {
        step_ms = step_ms * DECEL[win_count] / 100 + 1;
        if (step_ms > STOP_MS)
          step_ms = STOP_MS + 1;
        if (--slow_left <= 0) {
          win = is_win(pos) && !rigged;
          if (win) {
            PLAY(MEL_WIN);
            dispense(PAYOUT);
          } else
            PLAY(MEL_LOSE);
          Serial.print(F("[STOP] pos="));
          Serial.print(pos);
          Serial.println(win ? F(" WIN 200") : F(" LOSE"));
          evt_begin(F("RESULT"));
          pkt_add(win ? F("WIN") : F("LOSE"));
          pkt_add(pos);
          pkt_end();
          go(RESULT);
        }
      }
    }
    break;

  case RESULT:
    if (now - frame_t >= 30) {
      frame_t = now;
      bool on = (now / 150) % 2;
      draw_dirs(on ? (win ? 0x0F : 1 << target_dir) : 0);
      if (win) {
        for (int i = 0; i < LED_COUNT; i++)
          ring.setPixelColor(i, on ? ring.Color(200, 130, 0, 40) : slot_color(i, 8));
      } else {
        for (int i = 0; i < LED_COUNT; i++)
          ring.setPixelColor(i, slot_color(i, 12));
        ring.setPixelColor(pos, on ? ring.Color(255, 0, 0, 0) : 0);
      }
      ring_show();
    }
    if (now - st_t > 3500 && !mel && ds == D_IDLE)
      go(credits > 0 ? READY : IDLE);
    break;
  }

  static unsigned long log_t = 0;
  if (DEBUG_LOG && now - log_t >= 1000) {
    log_t = now;
    Serial.print(F("cds="));
    Serial.print(cds_now);
    Serial.print(F(" min="));
    Serial.print(cds_min);
    Serial.print(F(" max="));
    Serial.print(cds_max);
    cds_min = 1023;
    cds_max = 0;
    Serial.print(F(" base="));
    Serial.print(cds_base16 / 16);
    Serial.print(F(" dist="));
    Serial.print(dist, 1);
    Serial.print(F(" stock="));
    Serial.print(stock);
    Serial.print(F(" level="));
    Serial.print(win_count);
    Serial.print(F(" pot="));
    Serial.print(pot_raw);
    Serial.print(F(" t="));
    Serial.print(temp_c, 1);
    Serial.print(F(" rh="));
    Serial.println(rh, 1);
  }
}

/*
  NeoPixel 룰렛 자판기 (마이크로컨트롤러응용 기말, Arduino UNO R3)
  100원을 넣고 SW1 로 룰렛을 돌려 세운다. 금색 도착 칸에 서면 100원 배출 (난이도 1·2단계 1개, 3단계 2개, 4단계 3개).

  핀
    D2 NeoPixel 링 16칸 RGBW   D3 수동 부저(Timer2 tone)   D4 SW1 (PCINT20 핀 변화 인터럽트)
    D5 TB6612 PWMA(Timer0 PWM) D6 AIN1  D7 AIN2 -> N20 투입 바퀴
    D8 ↑ D9 → D10 ← D11 ↓ 방향 LED (Active Low)   D12 릴레이 IN (영업 스위치)
    A0 서보 SG90 (Timer1)   A1 가변저항(난이도)   A2 CDS(동전 감지)   A3 DHT22   A4 Trig  A5 Echo
    경사로 조명 LED 는 UNO 5V-220옴-LED-GND 직결이라 항상 켜짐. 릴레이는 투입 모터 VM 만 끊는다

  구조
    - delay 없는 millis() 비블로킹. 룰렛·멜로디·서보 배출·투입 바퀴가 동시에 돈다
    - 게임 FSM : IDLE -> (동전) READY -> (SW1) SPIN -> (SW1/10초) SLOW -> (정지) RESULT -> IDLE/READY
    - 초기화 FSM init_phase : 1 통 비우기 -> 2 리필 대기(SW1) -> 0 평소,  3 = 인출(OUT)
    - ISR 은 짧게 : PCINT2 = SW1 플래그만,  TIMER1_COMPA/B = 서보 펄스 시작/끝.  나머지는 전부 loop()
    - 타이머 분담 : Timer0 millis + 모터 PWM(D5), Timer1 서보, Timer2 tone
    - UART 9600 8N1 PC 연동 : $TYPE,필드*XOR\n  (docs/protocol.md, pc/dashboard.html)
*/

#include <Arduino.h>
#include <avr/interrupt.h>
#include <Adafruit_NeoPixel.h>
#include <DHT.h>

// ── 핀 ─────────────────────────────────────────
const int NEO_PIN = 2;  // NeoPixel 링 DIN
const int BUZZER_PIN = 3;  // 수동 부저 (tone = Timer2)
const int SW1_PIN = 4;  // INPUT_PULLUP, 누르면 LOW
const int MOTOR_PWM = 5;  // D5/D6 만 Timer0 PWM (Timer1 = 서보, Timer2 = tone)

const int MOTOR_IN1 = 6;  // TB6612 AIN1 (정방향)
const int MOTOR_IN2 = 7;  // TB6612 AIN2 (역방향)
const bool HAS_REVERSE = true;  // AIN2 로 역회전 가능
const unsigned long JAM_FWD_MS = 3000;  // 정방향 3초마다
const unsigned long JAM_REV_MS = 400;  // 0.4초 역회전 = 걸린 동전 빼기
const unsigned long DIR_GAP_MS = 100;  // 방향 바꿀 때 잠깐 정지 (H브리지 보호)
// 방향이 바뀌는 순간 앞뒤만 동전 감지 쉼 (예전엔 역회전 내내 + 0.3초 = 3.6초 중 약 0.9초를 못 봐서 동전을 놓침)
const unsigned long COIN_MUTE_DIR = 80;  // 바퀴 출발·정지·방향 전환 순간 CDS 안 보는 시간(ms)
const int RELAY_PIN = 12;  // 영업 릴레이 IN (NO -> 투입 모터 VM)
const int RELAY_ON = HIGH, RELAY_OFF = LOW;  // 점퍼 H : HIGH = ON

const int POT_PIN = A1;  // 난이도 다이얼 (가변저항)
const int CDS_PIN = A2;  // 동전 감지 CDS (가려지면 값 변화)
const int DHT_PIN = A3;  // DHT22 온습도
const int TRIG_PIN = A4;  // 초음파 Trig
const int ECHO_PIN = A5;  // 초음파 Echo
const bool HAS_RELAY = true;  // 부품 유무 플래그
const unsigned long RELAY_HOLD_MS = 3000;  // 릴레이 바꾼 뒤 최소 유지 (접점 보호)
const bool HAS_MOTOR = true;  // 투입 바퀴(DC 모터) 사용
const bool FREE_PLAY = false;  // true = 동전 없이 시험
const int DIR_LEDS[4] = {8, 9, 11, 10};  // 위 오른쪽 아래 왼쪽 (실물 배선: D11 = 아래, D10 = 왼쪽)
const int STOCK_FULL = 5;  // 리필 개수
const int PAYOUT[5] = {0, 1, 1, 2, 3};  // 난이도별 당첨 반환 개수 (1·2단계 1개, 3단계 2개, 4단계 3개)
const int EMPTY_N = STOCK_FULL + 3;  // 켤 때 통 비우기 배출 횟수
const bool INIT_ON_BOOT = true;  // 켤 때마다 통 비우기 -> 리필
const int WITHDRAW_MAX = STOCK_FULL;  // $OUT 한 번에 꺼낼 수 있는 최대 개수
const bool DEBUG_LOG = false;  // true = 1초마다 튜닝 로그

// ── 룰렛 ────────────────────────────────────────
const int LED_COUNT = 16;  // 링 칸 수

const int ASSIST[5] = {0, 3, 2, 1, 0};  // 난이도별 보정 칸 수 (1단계 ±3 ~ 4단계 0)
// 보정 범위를 딱 한 칸 넘긴 판은 금색 칸 바로 옆에 세움 (아슬아슬한 꽝)
int win_count = 1;  // 난이도 단계 1~4
int target_pix = 0;  // 도착(금색) 칸 = 켜진 방향 LED 쪽
bool is_win(int i) {  // i 칸이 금색(당첨) 칸인가
  return i == target_pix;
}

// 링 실물 보정 : 코드 칸 번호(위=0, 시계방향) -> 실물 번호
// 실물이 반시계 번호라 MIRROR, 달린 각도만큼 RING_OFS (금색 칸을 방향 LED 에 맞춤)
// 2026-12-13 사진: OFS -5 일 때 위 도착(코드 0번)이 3시에 켜짐 -> 실물 11번이 3시, 반시계 번호라 실물 15번이 12시 -> OFS -1
// 시리얼 r = 4방향 확인, < > = OFS -1/+1, v = MIRROR 뒤집기 (바로 적용, 맞는 값을 여기 적는다)
bool RING_MIRROR = true;
int RING_OFS = -1;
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

// ── UART 송신 : $본문*CS\n  (본문 = TYPE,필드,필드...) ─────
// 1) pkt 문자 배열에 본문을 이어 붙인다 (strcpy / strcat / sprintf)
// 2) pkt_end() 에서 for 문으로 본문 글자를 전부 XOR -> 체크섬
// 3) Serial.print 로 '$' + 본문 + '*' + 체크섬 16진 2자리 + '\n'
char pkt[64];  // 보낼 한 줄의 본문 ('$' 와 '*' 사이)

void pkt_begin(const char* type) {  // 본문 시작 = TYPE
  strcpy(pkt, type);
}
void pkt_str(const char* s) {  // ",글자열"
  strcat(pkt, ",");
  strcat(pkt, s);
}
void pkt_char(char ch) {  // ",글자 하나"  (방향 U R D L)
  char t[3] = {',', ch, 0};
  strcat(pkt, t);
}
void pkt_int(long v) {  // ",정수"
  char t[12];
  sprintf(t, ",%ld", v);
  strcat(pkt, t);
}
void pkt_float(float v) {  // ",소수 1자리"  센서 읽기 실패(NaN)면 ",NA"
  if (isnan(v)) {
    strcat(pkt, ",NA");
    return;
  }
  char t[12];
  dtostrf(v, 0, 1, t);  // AVR 의 sprintf 는 %f 를 못 써서 dtostrf 로 변환
  strcat(pkt, ",");
  strcat(pkt, t);
}
void pkt_end() {  // 체크섬 계산해서 한 줄 보내기
  byte cs = 0;
  for (int i = 0; pkt[i] != 0; i++)
    cs ^= pkt[i];  // XOR 체크섬
  Serial.print('$');
  Serial.print(pkt);
  Serial.print('*');
  if (cs < 0x10)
    Serial.print('0');  // 항상 2자리
  Serial.print(cs, HEX);
  Serial.print('\n');
}
void evt_begin(const char* name) {  // $EVT,이름,...
  pkt_begin("EVT");
  pkt_str(name);
}

// ── 튜닝 값 ────────────────────────────────────
const int COIN_DROP = 60;  // CDS 가 기준보다 이만큼 떨어지면 동전
const float NEAR_CM = 50.0;  // 손님 왔다 = 이 안으로 들어옴
const float GONE_CM = 70.0;  // 손님 갔다 = 이 밖(또는 측정 실패)이 GONE_MS 동안 계속
const unsigned long GONE_MS = 1000;  // 50~70cm 사이는 그대로 둬서 경계에서 NEAR/GONE 이 깜빡이지 않게
const unsigned long SONAR_FAIL_MS = 3000;  // 측정 실패(-1)는 3초 넘게 이어져야 "없음"으로 봄 (모터 도는 중 실패가 잦음)
const unsigned long STAY_MS = 6000;  // 손님이 떠나도 바퀴·캐롤 6초 더
const unsigned long AWAY_MS = 30000;  // 동전 넣고 떠난 뒤 30초면 크레딧 비움
const float COLD_C = 18.0, HOT_C = 26.0;  // 손님 있을 때 링 배경색 구간
const unsigned int START_MS = 180;  // 출발 속도 (한 칸 ms)
const unsigned int STOP_MS = 450;  // 한 칸이 이보다 느려지면 정지

const unsigned int TOP_MS[5] = {0, 40, 34, 28, 22};  // 난이도별 최고 속도 (높을수록 빠름)
const int ACCEL[5] = {0, 90, 88, 86, 84};  // 가속 : 한 칸마다 x0.90 ~ x0.84
const int DECEL[5] = {0, 112, 110, 108, 106};  // 감속 : 한 칸마다 x1.12 ~ x1.06
const unsigned long AUTO_SLOW_MS = 10000;  // 안 눌러도 10초 뒤 자동 감속 (그 판은 무조건 꽝)
const unsigned long MIN_SPIN_MS = 1500;  // 출발 후 1.5초는 정지 무시 (버튼 튐)
const int ANG_HOME = 0;  // 원판 구멍이 동전 통 아래
const int ANG_DROP = 180;  // 원판 구멍이 배출구 위
const unsigned int DROP_WAIT = 800;  // 배출구 위로 돌린 뒤 기다리는 시간 (동전 떨어질 시간)
const unsigned int HOME_WAIT = 1000;  // 통 아래로 돌린 뒤 기다리는 시간 (다음 동전이 구멍에 들어갈 시간)
const int SHAKE_ANG = 6;  // 동전 들어온 뒤 원판 흔들기 (선 동전 눕히기)
const unsigned int SHAKE_WAIT = 700;  // 동전 들어오고 흔들기 시작까지(ms)
const unsigned int SHAKE_STEP = 150;  // 흔들기 한 번 이동 간격(ms)
const float DAMP_ON = 80.0, DAMP_OFF = 75.0;  // 결로 경고 켜기/끄기 습도
const unsigned long DHT_MS = 2500;  // DHT22 읽기 간격
const int INTAKE_PWM = 150;  // 투입 바퀴 PWM
const unsigned long KICK_MS = 150;  // 출발·방향 바꿀 때 잠깐 최대 PWM (동전 무게로 안 도는 것 방지)
// 12·3·6·9시 칸 (위 오른쪽 아래 왼쪽)
const int DIR_PIX[4] = {
    0, 4, 8, 12};

// ── 1. 서보 : Timer1 CTC, 8분주(0.5us), OCR1A = 20ms 주기 (10차시) ──
// COMPA 에서 핀 HIGH, COMPB(펄스 폭) 에서 LOW
volatile unsigned int pulse_ticks = 1000;  // 펄스 폭 (0.5us 단위). ISR 과 같이 쓰므로 volatile
bool servo_on = false;

ISR(TIMER1_COMPA_vect) {  // 20ms 마다 : 펄스 시작
  PORTC |= (1 << PORTC0);
  OCR1B = pulse_ticks;
}
ISR(TIMER1_COMPB_vect) {  // 펄스 폭 끝 : 펄스 끝
  PORTC &= ~(1 << PORTC0);
}

void servo_write(int angle) {  // 각도 -> 펄스 0.5~2.4ms
  unsigned int us = 500 + (long)angle * 1900 / 180;
  noInterrupts();
  pulse_ticks = us * 2;
  interrupts();
}

void servo_attach() {  // Timer1 켜기 (펄스 시작)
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

void servo_detach() {  // 펄스 끊기 (쉬는 동안 떨림 없음)
  TIMSK1 = 0;
  PORTC &= ~(1 << PORTC0);
  servo_on = false;
}

// ── 2. NeoPixel 출력 : show() 는 인터럽트를 약 0.6ms 끈다 ──
// 서보 펄스 끝(COMPB)이 밀리면 서보가 튀므로 펄스가 끝난 조용한 구간에서만 show()
void ring_show() {  // 서보 펄스와 안 겹치게 링 갱신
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

// ── 3. 부저 : 비블로킹 멜로디 (Timer2 tone, 멜로디는 PROGMEM 플래시에) ──
struct Note {
  unsigned int hz;
  unsigned int ms;
};

const Note MEL_HELLO[] PROGMEM = {{784, 90}, {988, 90}, {1175, 160}};  // 손님 인사
const Note MEL_COIN[] PROGMEM = {{988, 70}, {1319, 260}};  // 동전 들어옴
const Note MEL_START[] PROGMEM = {{659, 70}, {784, 70}, {1047, 140}};  // 출발
const Note MEL_WIN[] PROGMEM = {{523, 110}, {659, 110}, {784, 110}, {1047, 220},  // 당첨
                        {0, 60},    {784, 110}, {1047, 450}};
const Note MEL_ERR[] PROGMEM = {{220, 150}, {0, 60}, {220, 300}};  // 오류 (지금은 안 씀)
const Note MEL_FILL[] PROGMEM = {{1047, 80}, {1319, 80}, {1568, 80}, {2093, 200}};  // 리필·인출 끝
const Note MEL_LOSE[] PROGMEM = {{392, 240}, {370, 240}, {349, 240}, {330, 600}};  // 꽝
const Note MEL_DAMP[] PROGMEM = {{1760, 80}, {0, 80}, {1760, 80}, {0, 80}, {1760, 80}};  // 결로 경고

const bool HAS_CAROL = true;  // 손님 있는 동안 캐롤 반복
const int CAROL_SONG = 1;  // 0 = Jingle Bells, 1 = We Wish You a Merry Christmas
#define Q 240
const Note MEL_JINGLE[] PROGMEM = {  // 캐롤 0 : Jingle Bells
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

// We Wish You a Merry Christmas (3/4박자, G장조, 4분음표 420ms = 잔잔하게)
// 1절 "We wish you a merry Christmas ..." + 후렴 "Good tidings we bring ..." 을 이어서 반복
#define Q 420
#define E (Q / 2)
const Note MEL_WISH[] PROGMEM = {  // 캐롤 1 : We Wish You a Merry Christmas (75% 울림)
    {294, Q},
    {392, Q}, {392, E}, {440, E}, {392, E}, {370, E},
    {330, Q}, {330, Q}, {330, Q},
    {440, Q}, {440, E}, {494, E}, {440, E}, {392, E},
    {370, Q}, {294, Q}, {294, Q},
    {494, Q}, {494, E}, {523, E}, {494, E}, {440, E},
    {392, Q}, {330, Q}, {294, E}, {294, E},
    {330, Q}, {440, Q}, {370, Q},
    {392, Q * 2},                                      // year (1절 끝)
    {294, Q},                                          // Good  (후렴)
    {392, Q}, {392, Q}, {392, Q},                      // ti-dings we
    {370, Q * 2}, {370, Q},                            // bring to
    {392, Q}, {370, Q}, {330, Q},                      // you and your
    {294, Q * 2}, {440, Q},                            // kin, good
    {494, Q}, {440, Q}, {392, Q},                      // ti-dings for
    {587, Q}, {294, Q}, {294, E}, {294, E},            // Christ-mas and a
    {330, Q}, {440, Q}, {370, Q},                      // hap-py new
    {392, Q * 3},                                      // year
    {0, Q}};                                           // 한 박 쉬고 바로 처음부터 (예전 두 마디 쉼은 끊긴 것처럼 들려서 줄임)
#undef E
#undef Q

const Note* const MEL_CAROL = CAROL_SONG == 1 ? MEL_WISH : MEL_JINGLE;
const int CAROL_LEN = CAROL_SONG == 1 ? sizeof(MEL_WISH) / sizeof(Note) : sizeof(MEL_JINGLE) / sizeof(Note);

const Note* mel = NULL;
int mel_len = 0, mel_idx = 0;
unsigned long mel_t = 0;
byte mel_gate = 90;  // 음 길이 중 실제로 울리는 비율 %

void start_note() {  // 지금 음 울리기
  mel_t = millis();
  unsigned int hz = pgm_read_word(&mel[mel_idx].hz);
  if (hz)
    tone(BUZZER_PIN, hz, pgm_read_word(&mel[mel_idx].ms) * (unsigned long)mel_gate / 100);
  else
    noTone(BUZZER_PIN);
}
void play(const Note* m, int n) {  // 멜로디 시작
  mel = m;
  mel_len = n;
  mel_idx = 0;
  mel_gate = (m == MEL_WISH) ? 75 : 90;
  start_note();
}
#define PLAY(m) play(m, sizeof(m) / sizeof(m[0]))

void melody_update() {  // loop 마다 : 음 길이가 지나면 다음 음
  if (!mel)
    return;
  if (millis() - mel_t >= pgm_read_word(&mel[mel_idx].ms)) {
    mel_idx++;
    if (mel_idx >= mel_len) {
      mel = NULL;
      noTone(BUZZER_PIN);
      return;
    }
    start_note();
  }
}

void tick(unsigned int hz) {  // 룰렛 한 칸 틱 (멜로디 없을 때만)
  if (!mel)
    tone(BUZZER_PIN, hz, 6);
}

// ── 4. SW1 : PCINT20 핀 변화 인터럽트 (3차시) ──
// ISR 은 "바뀜" 플래그만 세우고, 확인(디바운스)은 loop 의 sw1_pressed() 가 1ms 마다 읽어 카운터로 한다
volatile bool sw1_irq = false;
ISR(PCINT2_vect) {  // D4 핀 변화 -> 플래그만
  sw1_irq = true;
}

int sw1_last = HIGH;  // 확정된 버튼 상태
byte sw1_cnt = 0;  // 확정 상태와 다른 값을 읽은 횟수 (같으면 1 감소) -> 20 이면 바뀐 걸로 확정
unsigned long sw1_t = 0;
bool sw1_check = false;
bool sw1_pressed() {  // 눌린 순간이면 true
  if (sw1_irq) {
    noInterrupts();
    sw1_irq = false;
    interrupts();
    sw1_check = true;
  }
  if (!sw1_check)
    return false;
  unsigned long now = millis();
  if (now == sw1_t)  // 1ms 에 한 번만 읽기
    return false;
  sw1_t = now;
  int raw = (PIND & (1 << PIND4)) ? HIGH : LOW;
  // 잡음 한두 번은 카운터가 조금 올랐다 다시 내려가서 무시됨. 계속 다른 값이어야 20 에 도달
  if (raw != sw1_last)
    sw1_cnt++;
  else if (sw1_cnt > 0)
    sw1_cnt--;
  if (sw1_cnt == 0) {
    sw1_check = false;  // 원래 상태 그대로 = 잡음이었음
    return false;
  }
  if (sw1_cnt < 20)
    return false;
  sw1_cnt = 0;
  sw1_check = false;
  sw1_last = raw;
  return raw == LOW;
}
bool ser_sw1 = false;  // PC START / 시리얼 s 로 누른 SW1

extern unsigned long coin_mute_until;
// ── 5. 동전 감지 : CDS (5차시 ADC) ──
long cds_base16 = 0;  // 기준 밝기 x16 (천천히 따라감)
bool coin_dark = false;
unsigned long cds_t = 0, dark_t = 0;
int cds_now = 0;
int cds_min = 1023;
int cds_max = 0;
bool rigged = false;  // 이번 판 무조건 꽝 (재고 부족, 또는 안 눌러서 자동 정지)
int pay_n = 2;  // 이번 판 당첨 반환 개수

bool coin_check() {  // 2ms 마다 읽고, 갑자기 어두워지는 순간 true
  unsigned long now = millis();
  if (now - cds_t < 2)
    return false;
  cds_t = now;
  cds_now = analogRead(CDS_PIN);

  // 서보·모터·릴레이가 움직이는 동안은 전원 흔들림 -> 기준만 다시 잡음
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
    // 평소엔 주변 밝기를 천천히 따라감 (32ms 마다 1/16)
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

float read_distance() {  // 초음파 cm (9차시), 실패 -1. 최대 12ms 막힘
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  unsigned long t = pulseIn(ECHO_PIN, HIGH, 12000);
  return t ? t / 58.0 : -1;
}

// ── 6. 재고 · 방향 LED ──
int stock = 0;

void stock_set(int n) {  // 재고 개수 정하기 (0~250)
  stock = constrain(n, 0, 250);
}

void draw_dirs(byte mask) {  // 비트 0~3 = 위 오른쪽 아래 왼쪽, LOW = 켜짐
  for (int d = 0; d < 4; d++)
    digitalWrite(DIR_LEDS[d], (mask >> d) & 1 ? LOW : HIGH);
}

int pix_dir(int p) {  // 링 칸 -> 가까운 방향 0~3 (위 오른쪽 아래 왼쪽)
  return ((p + 2) % LED_COUNT) / 4;
}

// ── 7. 난이도 다이얼 : 가변저항 4구간 -> 1~4단계 (경계 ±20 여유) ──
unsigned long pot_t = 0, preview_until = 0;
unsigned long pot_move_until = 0;  // 다이얼 만지는 중 -> 투입 모터 잠깐 정지
unsigned long pot_quiet_until = 0;  // 투입 모터 출발·방향 전환(KICK) 직후 -> 다이얼 값이 튀므로 안 읽음
int pot_ref = -1;
int pot_raw = -1;
int level_fix = 0;  // PC LEVEL 명령으로 고정 (0 = 다이얼)

void pot_update() {  // 50ms 마다 다이얼 읽기 : 만지는 중 감지 + 단계 바꾸기
  if (millis() - pot_t < 50 || (long)(pot_quiet_until - millis()) > 0)
    return;
  pot_t = millis();
  int raw = 0;
  for (int k = 0; k < 4; k++)
    raw += analogRead(POT_PIN);
  raw = 1023 - raw / 4;
  pot_raw = raw;
  static byte pot_hits = 0;
  // 40 넘게 2번 연속 변하면 손으로 돌리는 중 (모터 잡음 무시)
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
  // 단계 경계 ±20 밖으로 4번 연속(200ms) 나가야 단계 바뀜 (투입 모터 잡음으로 다이얼 값이 튀어 단계가 저절로 바뀌던 것 막기)
  static byte lv_hits = 0;
  int lo = (win_count - 1) * 256, hi = win_count * 256;
  if (raw >= lo - 20 && raw < hi + 20) {
    lv_hits = 0;
    return;
  }
  if (++lv_hits < 4)
    return;
  lv_hits = 0;
  win_count = raw / 256 + 1;
  preview_until = millis() + 1500;
  tone(BUZZER_PIN, 600 + win_count * 200, 40);  // 단계 삑 (캐롤 중에도)
  Serial.print(F("[LEVEL] win slots="));
  Serial.println(win_count);
  evt_begin("LEVEL");
  pkt_int(win_count);
  pkt_end();
}

void draw_preview() {  // 단계 수만큼 금색 점
  ring.clear();
  for (int d = 0; d < win_count; d++)
    ring.setPixelColor(DIR_PIX[d], ring.Color(200, 130, 0, 30));
  ring_show();
}

// ── 8. 서보 배출기 FSM : DROP -> HOME 한 번 = 100원 1개 ──
enum Disp { D_IDLE, D_OUT, D_BACK, D_REST, D_SHAKE };
Disp ds = D_IDLE;
int disp_left = 0, shake_left = 0;
unsigned long ds_t = 0;
unsigned int ds_wait = DROP_WAIT;

void dispense(int n) {  // n개 배출 시작
  disp_left = n;
  servo_attach();
  servo_write(ANG_DROP);
  ds = D_OUT;
  ds_t = millis();
  ds_wait = DROP_WAIT;
}

void shake() {  // 원판 0<->6도 흔들기 (구멍은 아직 통 아래)
  if (ds != D_IDLE)
    return;
  shake_left = 6;
  servo_write(ANG_HOME);
  servo_attach();
  ds = D_SHAKE;
  ds_t = millis();
  ds_wait = SHAKE_WAIT;
}

void dispense_update() {  // loop 마다 : 기다린 시간이 되면 다음 단계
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
    ds_wait = HOME_WAIT;
  } else if (ds == D_BACK) {
    disp_left--;
    stock_set(stock - 1);
    Serial.print(F("[PAY] 100  stock="));
    Serial.println(stock);
    evt_begin("PAY");
    pkt_int(stock);
    pkt_end();
    if (disp_left > 0) {
      servo_write(ANG_DROP);
      ds = D_OUT;
      ds_wait = DROP_WAIT;
    } else {
      ds = D_REST;
      ds_wait = 100;  // 이미 통 아래에서 기다렸으니 바로 서보 끄고 동전 감지 재개
    }
  } else {
    servo_detach();  // 배출 끝 : 동전 감지 바로 다시 (쉼 없음)
    ds = D_IDLE;
  }
}

// ── 9. DHT22 (8차시) : 읽는 동안 인터럽트 약 5ms 꺼짐 -> 조용할 때만 ──
float temp_c = NAN, rh = NAN;
bool damp = false, damp_test = false;
unsigned long dht_t = 0;

bool dht_update(unsigned long now, bool quiet) {  // 온습도 읽기 + 결로 경고 켜고 끄기, 읽기 성공하면 true
  if (!quiet || now - dht_t < DHT_MS)
    return false;
  dht_t = now;
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  if (isnan(h) || isnan(t)) {
    Serial.println(F("[DHT] read fail"));
    return false;
  }
  rh = h + (damp_test ? 30 : 0);
  temp_c = t;
  if (!damp && rh >= DAMP_ON) {
    damp = true;
    PLAY(MEL_DAMP);
    Serial.print(F("[DAMP] rh="));
    Serial.print(rh, 1);
    Serial.println(F(" condensation risk"));
    evt_begin("DAMP");
    pkt_float(rh);
    pkt_end();
  } else if (damp && rh < DAMP_OFF) {
    damp = false;
    Serial.print(F("[DRY] rh="));
    Serial.println(rh, 1);
    evt_begin("DRY");
    pkt_float(rh);
    pkt_end();
  }
  return true;
}

void dht_log() {  // 마지막으로 읽은 온습도 한 줄
  Serial.print(F("[DHT] t="));
  Serial.print(temp_c, 1);
  Serial.print(F(" rh="));
  Serial.println(rh, 1);
}

uint32_t temp_color(int div) {  // 대기 화면 온도 색 : 18도 파랑 ~ 30도 주황
  int k = isnan(temp_c) ? 0 : constrain((int)((temp_c - 18.0) * 256 / 12), 0, 256);
  return ring.Color(220L * k / 256 / div, (40 + 50L * k / 256) / div, 200L * (256 - k) / 256 / div,
                    0);
}

// ── 10. 투입 바퀴 (TB6612 + N20, 11차시) · 영업 릴레이 (12차시) ──
int mot_pwm = 0;
unsigned long mot_t = 0, motor_test_until = 0, coin_mute_until = 0;
bool open_state = false;
bool shop_on = true;  // 영업 스위치. PC SHOP,1 / SHOP,0 으로만 바뀜

unsigned long relay_t = 0;
void relay_update(bool open_now) {  // 릴레이 ON = 투입 모터 VM 에 외부 5V. 바꾸면 3초 유지
  if (!HAS_RELAY || open_now == open_state || millis() - relay_t < RELAY_HOLD_MS)
    return;
  open_state = open_now;
  relay_t = millis();
  digitalWrite(RELAY_PIN, open_now ? RELAY_ON : RELAY_OFF);
  coin_mute_until = millis() + 500;
  Serial.println(open_now ? F("[OPEN] relay on") : F("[CLOSED] relay off"));
  evt_begin(open_now ? "OPEN" : "CLOSE");
  pkt_end();
}

bool mot_rev = false;
unsigned long dir_t = 0;
unsigned long gap_until = 0;
unsigned long kick_until = 0;
void motor_update(unsigned long now, bool want) {  // 20ms 마다 : 출발·정지는 바로, 걸림 방지 역회전
  if (!HAS_MOTOR || now - mot_t < 20)
    return;
  mot_t = now;
  if ((long)(motor_test_until - now) > 0)
    want = true;
  int target = want ? INTAKE_PWM : 0;
  if (mot_pwm != target)
    coin_mute_until = now + COIN_MUTE_DIR;  // 출발·정지 순간만 잠깐 쉼 (미리 올려 둔 동전 놓치지 않게)
  if (mot_pwm == 0 && target > 0) {
    kick_until = now + KICK_MS;  // 서 있다가 출발 : 처음엔 세게
    pot_quiet_until = kick_until + 150;
  }
  mot_pwm = target;  // 출발은 KICK 이 밀어 주므로 바로, 멈출 땐 바로 (다음 동전이 딸려 들어가지 않게)

  // 걸림 방지 : 정방향 3초 -> 역 0.4초, 바꿀 때마다 0.1초 정지
  if (mot_pwm == 0) {
    mot_rev = false;
    dir_t = now;
    gap_until = now;
  } else if (!mot_rev && now - dir_t >= JAM_FWD_MS + DIR_GAP_MS) {
    mot_rev = true;
    dir_t = now;
    gap_until = now + DIR_GAP_MS;
    kick_until = gap_until + KICK_MS;
    coin_mute_until = now + DIR_GAP_MS + COIN_MUTE_DIR;
    pot_quiet_until = kick_until + 150;
  } else if (mot_rev && now - dir_t >= JAM_REV_MS + DIR_GAP_MS) {
    mot_rev = false;
    dir_t = now;
    gap_until = now + DIR_GAP_MS;
    kick_until = gap_until + KICK_MS;
    coin_mute_until = now + DIR_GAP_MS + COIN_MUTE_DIR;
    pot_quiet_until = kick_until + 150;
  }
  bool gap = (long)(gap_until - now) > 0;
  digitalWrite(MOTOR_IN1, mot_pwm > 0 && !mot_rev && !gap ? HIGH : LOW);
  if (HAS_REVERSE)
    digitalWrite(MOTOR_IN2, mot_pwm > 0 && mot_rev && !gap ? HIGH : LOW);
  bool kick = mot_pwm > 0 && (long)(kick_until - now) > 0;
  analogWrite(MOTOR_PWM, kick ? 255 : mot_pwm);
}

// ── 11. 링 화면 ────────────────────────────────
uint32_t slot_color(int i, int div) {  // 금색 = 도착, 나머지 빨강·파랑 번갈아
  if (is_win(i))
    return ring.Color(200 / div, 130 / div, 0, 0);
  if (i % 2)
    return ring.Color(160 / div, 0, 20 / div, 0);
  return ring.Color(0, 30 / div, 160 / div, 0);
}

void draw_board(int pos, bool ball) {  // 판 + 흰 공
  for (int i = 0; i < LED_COUNT; i++)
    ring.setPixelColor(i, slot_color(i, 8));
  if (ball)
    ring.setPixelColor(pos, ring.Color(40, 40, 40, 200));
  ring_show();
}

// 손님이 있는 동안 링 배경색 = 온습도 (추움·보통·더움·결로)
enum Mood { COLD, MILD, HOT, HUMID };
Mood mood = MILD;

Mood pick_mood() {  // 지금 온습도 -> 손님 화면 분위기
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

const char* mood_name(Mood m) {  // 분위기 이름 (로그·EVT 용)
  switch (m) {
  case COLD: return "COLD";
  case HOT: return "HOT";
  case HUMID: return "HUMID";
  default: return "MILD";
  }
}

uint32_t near_color(int i) {  // 배경 종류별 칸 색
  if (is_win(i))
    return ring.Color(200, 130, 0, 0);
  bool odd = i % 2;
  switch (mood) {
  case COLD: return odd ? ring.Color(0, 110, 170, 20) : ring.Color(0, 20, 200, 0);
  case HOT: return odd ? ring.Color(200, 0, 20, 0) : ring.Color(220, 70, 0, 0);
  case HUMID: return odd ? ring.Color(0, 60, 120, 30) : ring.Color(0, 150, 170, 0);
  default: return slot_color(i, 1);
  }
}

void draw_greet(unsigned long now) {  // 손님 화면 : 온습도 배경 + 흰 공이 80ms 마다 한 칸
  for (int i = 0; i < LED_COUNT; i++) {
    uint32_t c = near_color(i);
    ring.setPixelColor(i, ring.Color(((c >> 16) & 0xFF) / 8, ((c >> 8) & 0xFF) / 8, (c & 0xFF) / 8, (c >> 24) / 8));
  }
  ring.setPixelColor((now / 80) % LED_COUNT, ring.Color(40, 40, 40, 200));
  ring_show();
}

// ── 12. 게임 상태 기계 ──────────────────────────
enum State { IDLE, READY, SPIN, SLOW, RESULT };
State st = IDLE;
unsigned long st_t = 0, frame_t = 0, step_t = 0, sonar_t = 0, near_t = 0, away_t = 0;  // away_t = 손님·동전 마지막 시각

const unsigned long COIN_FX_MS = 1400;  // 동전 투입 이펙트 (이 동안 SW1 무시)
unsigned long coin_fx_t = 0;
bool coin_fx = false;
int credits = 0, pos = 0, slow_left = 0;  // pos = 공 칸, slow_left = 감속 후 남은 칸
byte res_dht = 0;  // 이번 결과 화면 온습도 : 0 아직, 1 한 번 실패(재시도 대기), 2 끝
unsigned long res_quiet_t = 0;  // 결과 화면에서 멜로디·배출·서보가 모두 쉬기 시작한 시각
int spin_dir = 1;  // 공 도는 방향 : 1 = 시계, -1 = 반시계 (판마다 랜덤)
unsigned int step_ms = START_MS;
bool near = false, win = false;
float dist = -1;

int steps_to_stop() {  // 지금 감속하면 몇 칸 뒤 서는지 (감속 비율이 고정이라 계산됨)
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
void new_start() {  // 판마다 : 도착(금색 칸 + 켜진 방향 LED) 4방향 중 랜덤, 출발(흰 공 깜빡)은 나머지 3방향 중 랜덤
  target_dir = random(0, 4);
  target_pix = DIR_PIX[target_dir];
  start_dir = (target_dir + 1 + random(0, 3)) % 4;
  pos = DIR_PIX[start_dir];
}

void go(State s) {  // 상태 바꾸기
  st = s;
  st_t = millis();
  away_t = st_t;
  if (s == READY)
    new_start();
}

int init_phase = 0;  // 0 평소, 1 통 비우기, 2 리필 대기, 3 인출

// ── 13. UART 수신 : 한 줄 모으기 (\r 무시, 63자 넘으면 LONG) ──
char rx_buf[64];
byte rx_n = 0;
bool rx_long = false;
bool rx_line() {  // 받은 글자를 rx_buf 에 모으고 한 줄이 끝나면 true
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
bool is_cmd(const char* w) {  // 받은 줄의 명령어가 w 인가
  return strcmp(rx_buf, w) == 0;
}

bool init_update(unsigned long now) {  // 초기화·인출 중이면 true (평소 FSM 건너뜀)
  if (init_phase == 0)
    return false;
  if (init_phase != 2)  // 리필 대기(2)는 투입구로 넣는 동전을 세야 하므로 감지 켬
    coin_mute_until = now + 300;
  // 비우는 중 SW1 = 지금 동전까지만 내고 리필 대기로 (바로 메인으로 넘어가지 않음)
  if (init_phase == 1 && (sw1_pressed() || ser_sw1)) {
    ser_sw1 = false;
    if (disp_left > 1) {
      disp_left = 1;
      Serial.println(F("[INIT] skip -> refill"));
    }
  }
  if (init_phase == 1 && ds == D_IDLE) {
    stock_set(0);
    init_phase = 2;
    PLAY(MEL_HELLO);
    Serial.print(F("[INIT] empty. put "));
    Serial.print(STOCK_FULL);
    Serial.println(F(" coins in the intake, then press SW1"));
  }
  // 인출 : 빨간 점 3개 회전, SW1/STOP 이면 지금 동전까지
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
      evt_begin("OUTEND");
      pkt_int(stock);
      pkt_end();
    }
  }
  // 리필 대기 : 흰색 깜빡 + 투입 바퀴 돎. 투입구로 넣은 동전을 세서 재고로 (크레딧 아님), SW1 = 끝
  if (init_phase == 2) {
    if (coin_check()) {
      stock_set(stock + 1);
      PLAY(MEL_COIN);
      shake();
      Serial.print(F("[REFILL] "));
      Serial.print(stock);
      Serial.print('/');
      Serial.println(STOCK_FULL);
    }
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
      init_phase = 0;
      PLAY(MEL_FILL);
      Serial.print(F("[FILL] stock="));
      Serial.println(stock);
      evt_begin("FILL");
      pkt_int(stock);
      pkt_end();
    }
  }
  return true;
}

// ── 14. PC 프로토콜 : 상태 STA, 명령 처리 (docs/protocol.md) ──
unsigned int stream_ms = 1000;  // STA 자동 전송 주기 (0 = 끔)
unsigned long sta_t = 0;
int coin_add = 0;  // PC COIN·시리얼 coin 으로 넣은 동전 (loop 에서 처리)

bool coin_ok() {  // 크레딧 0 이고 대기(IDLE) 중일 때만 동전 1개를 받는다
  return init_phase == 0 && st == IDLE && credits == 0 && coin_add == 0;
}

const char* state_name() {  // STA 에 보낼 상태 이름 (초기화·인출 포함)
  if (init_phase == 3)
    return "OUT";
  if (init_phase)
    return "INIT";
  switch (st) {
  case IDLE: return "IDLE";
  case READY: return "READY";
  case SPIN: return "SPIN";
  case SLOW: return "SLOW";
  default: return "RESULT";
  }
}

void send_sta() {  // $STA, 13필드
  pkt_begin("STA");
  pkt_str(state_name());
  pkt_int(credits);
  pkt_int(stock);
  pkt_int(win_count);
  pkt_char("URDL"[target_dir]);
  if (dist < 0)
    pkt_int(-1);
  else
    pkt_float(dist);
  pkt_float(temp_c);
  pkt_float(rh);
  pkt_int(cds_now);
  pkt_int(pot_raw);
  pkt_int(mot_rev ? -mot_pwm : mot_pwm);
  pkt_int(open_state ? 1 : 0);
  pkt_int(shop_on ? 1 : 0);
  pkt_end();
}

void nak(const char* cmd, const char* code) {  // 거부 응답 $NAK,명령,이유
  pkt_begin("NAK");
  pkt_str(cmd);
  pkt_str(code);
  pkt_end();
}
void ack(const char* cmd) {  // 뒤에 pkt_int 등으로 값 붙이고 pkt_end
  pkt_begin("ACK");
  pkt_str(cmd);
}

// '$' 줄 : 형식 -> 체크섬 -> 이름·인자 -> 상태 검사 -> 실행, 반드시 ACK 또는 NAK
void run_cmd(unsigned long now) {  // $ 패킷 명령 처리 (체크섬 확인 뒤)
  char* star = strchr(rx_buf, '*');
  if (!star || strlen(star) != 3 || !isxdigit(star[1]) || !isxdigit(star[2])) {
    nak("?", "FMT");
    return;
  }
  *star = 0;
  char* c = rx_buf + 1;
  byte sum = 0;
  for (char* q = c; *q; q++)
    sum ^= *q;
  if (sum != strtol(star + 1, NULL, 16)) {
    nak("?", "CS");
    return;
  }
  long arg = -1;
  char* comma = strchr(c, ',');
  if (comma) {
    *comma = 0;
    char* end;
    arg = strtol(comma + 1, &end, 10);
    if (end == comma + 1 || *end || arg < 0) {
      nak(c, "ARG");
      return;
    }
  }
  bool idle = init_phase == 0 && (st == IDLE || st == READY);  // 룰렛이 쉬는 중

  if (!strcmp(c, "PING")) {
    ack(c);
    pkt_int(now / 1000);
    pkt_end();
  } else if (!strcmp(c, "GET")) {
    send_sta();
  } else if (!strcmp(c, "STREAM")) {
    if (!(arg == 0 || (arg >= 200 && arg <= 5000))) {
      nak(c, "ARG");
      return;
    }
    stream_ms = arg;
    ack(c);
    pkt_int(arg);
    pkt_end();
  } else if (!strcmp(c, "COIN")) {  // 동전 1개 = 1판 : 인자 없음(또는 1), 크레딧 있거나 게임 중이면 거절
    if (arg != -1 && arg != 1) {
      nak(c, "ARG");
      return;
    }
    if (!coin_ok()) {
      nak(c, "BUSY");
      return;
    }
    coin_add = 1;
    ack(c);
    pkt_int(credits + coin_add);
    pkt_end();
  } else if (!strcmp(c, "START")) {  // SW1 과 같은 플래그 -> 버튼과 같은 경로
    bool ok = init_phase == 1 || init_phase == 2 ||
              (init_phase == 0 && ((st == READY && !coin_fx) || st == SPIN || st == SLOW));
    if (arg != -1) {
      nak(c, "ARG");
      return;
    }
    if (!ok) {
      nak(c, "BUSY");
      return;
    }
    ser_sw1 = true;
    ack(c);
    pkt_end();
  } else if (!strcmp(c, "STOP")) {  // 인출 중단, 또는 도는 룰렛 멈추기 (SW1 과 같음)
    bool spin_stop = init_phase == 0 && st == SPIN && millis() - st_t >= MIN_SPIN_MS;
    if (init_phase != 3 && !spin_stop) {
      nak(c, "BUSY");
      return;
    }
    ser_sw1 = true;
    ack(c);
    pkt_end();
  } else if (!strcmp(c, "OUT")) {
    if (arg == -1)
      arg = WITHDRAW_MAX;
    if (arg < 1 || arg > WITHDRAW_MAX) {
      nak(c, "ARG");
      return;
    }
    if (!idle || ds != D_IDLE || stock == 0) {
      nak(c, "BUSY");
      return;
    }
    init_phase = 3;
    dispense(arg);
    ack(c);
    pkt_int(arg);
    pkt_end();
  } else if (!strcmp(c, "LEVEL")) {
    if (arg < 0 || arg > 4) {
      nak(c, "ARG");
      return;
    }
    if (!idle) {
      nak(c, "BUSY");
      return;
    }
    level_fix = arg;
    if (arg) {
      win_count = arg;
      preview_until = now + 1500;
    }
    ack(c);
    pkt_int(arg);
    pkt_end();
  } else if (!strcmp(c, "SHOP")) {  // 영업 시작/종료 = 릴레이
    if (arg != 0 && arg != 1) {
      nak(c, "ARG");
      return;
    }
    shop_on = arg;
    ack(c);
    pkt_int(arg);
    pkt_end();
  } else
    nak(c, "CMD");
}

// '$' 없는 줄 = 시리얼 모니터 테스트 명령 (응답 없음)
// coin 동전, out 인출, p 배출 1, j 흔들기, f/e 재고 가득(5)/0, h/o/x 서보, d 습도+30, s SW1, m 바퀴 2초
// r 링 방향 확인, < > 링 OFS -1/+1, v 링 MIRROR 뒤집기
void ring_test() {  // 위·오른쪽·아래·왼쪽 차례로 금색 칸 + 그 방향 LED, 끝에 공이 위에서 시계방향 한 바퀴
  Serial.print(F("[RING] mirror="));
  Serial.print(RING_MIRROR);
  Serial.print(F(" ofs="));
  Serial.println(RING_OFS);
  int keep = target_pix;
  for (int d = 0; d < 4; d++) {
    target_pix = DIR_PIX[d];
    draw_dirs(1 << d);
    draw_board(0, false);
    delay(1500);
  }
  target_pix = keep;
  draw_dirs(1 << target_dir);
  for (int i = 0; i < LED_COUNT; i++) {
    draw_board(i, true);
    delay(150);
  }
}

void text_cmd(unsigned long now) {  // $ 없는 줄 = 시리얼 모니터용 글자 명령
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
    if (coin_ok()) {
      coin_add = 1;
      Serial.println(F("[TEST] coin (serial)"));
    } else {
      Serial.println(F("[TEST] coin busy (credit 1 max)"));
    }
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
    Serial.print(F("[TEST] stock="));
    Serial.println(STOCK_FULL);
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
  if (cmd == '<')
    RING_OFS--;
  if (cmd == '>')
    RING_OFS++;
  if (cmd == 'v')
    RING_MIRROR = !RING_MIRROR;
  if (cmd == 'r' || cmd == '<' || cmd == '>' || cmd == 'v')
    ring_test();
}

void serial_poll(unsigned long now) {  // loop 맨 앞 : STA 주기 전송 + 한 줄 받으면 처리
  if (stream_ms && now - sta_t >= stream_ms) {
    sta_t = now;
    send_sta();
  }
  if (!rx_line())
    return;
  if (rx_long) {
    rx_long = false;
    nak("?", "LONG");
  } else if (rx_buf[0] == '$')
    run_cmd(now);
  else
    text_cmd(now);
}

// ── 15. setup / loop ───────────────────────────
void setup() {  // 핀·타이머·인터럽트 설정, 서보 원위치, 첫 온습도
  Serial.begin(9600);
  pinMode(SW1_PIN, INPUT_PULLUP);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  for (int i = 0; i < 4; i++) {
    pinMode(DIR_LEDS[i], OUTPUT);
    digitalWrite(DIR_LEDS[i], HIGH);
  }
  if (HAS_RELAY) {
    // OFF 를 먼저 쓰고 출력으로 (켤 때 딸깍 방지, 12차시)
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
  delay(50);
  bool refill = INIT_ON_BOOT || digitalRead(SW1_PIN) == LOW;
  sw1_last = digitalRead(SW1_PIN);

  // SW1 핀 변화 인터럽트 : PCMSK2 에서 D4 만, PCICR 에서 그룹 2 허용
  PCMSK2 |= (1 << PCINT20);
  PCIFR = (1 << PCIF2);
  PCICR |= (1 << PCIE2);
  dht.begin();

  ring.begin();
  ring.clear();
  ring.show();

  servo_write(ANG_HOME);
  servo_attach();
  delay(600);
  servo_detach();

  // 첫 온습도는 켤 때 꼭 읽어 둠 (DHT22 는 켜고 1초 뒤부터 응답, 손님이 오면 캐롤·모터 때문에 한동안 안 읽음)
  delay(400);
  for (int k = 0; k < 2 && isnan(temp_c); k++) {
    if (k > 0)
      delay(2000);  // 라이브러리 최소 간격 2초
    dht_t = millis() - DHT_MS;
    dht_update(millis(), true);
  }
  if (!isnan(temp_c))
    dht_log();

  delay(100);
  cds_base16 = (long)analogRead(CDS_PIN) * 16;
  win_count = (1023 - analogRead(POT_PIN)) / 256 + 1;
  randomSeed(analogRead(CDS_PIN) * 31 + micros());
  target_dir = 0;  // 첫 판 전까지는 위. 판마다 new_start() 가 도착·출발을 새로 정함
  target_pix = DIR_PIX[target_dir];
  Serial.print(F("ROULETTE READY  target="));
  Serial.println("URDL"[target_dir]);
  if (refill) {
    init_phase = 1;
    PLAY(MEL_FILL);
    Serial.println(F("[INIT] emptying..."));
    dispense(EMPTY_N);
  }
  dht_t = millis() - DHT_MS + 1000;  // 첫 측정은 1초 뒤
}

void loop() {  // 매번 : 초기화 -> 수신 -> 센서 -> 모터·캐롤 -> 동전 -> 상태 기계
  unsigned long now = millis();
  // loop 한 바퀴가 60ms 넘게 걸리면 로그 (부저·링이 멈칫하는 원인 찾기용)
  static unsigned long loop_t = 0;
  if (loop_t && now - loop_t > 60) {
    Serial.print(F("[SLOW] loop="));
    Serial.print(now - loop_t);
    Serial.print(F("ms st="));
    Serial.println(st);
  }
  loop_t = now;
  // loop : 매번 위에서 아래로 한 바퀴. 막히는 코드 없음
  serial_poll(now);
  melody_update();
  dispense_update();
  if (init_update(now)) {  // 초기화·인출 중 : 캐롤 끄고 아래 게임 FSM 건너뜀. 바퀴는 리필 대기 때만
    relay_update(shop_on);
    motor_update(now, init_phase == 2 && ds == D_IDLE && shop_on);
    if (mel == MEL_CAROL) {
      mel = NULL;
      noTone(BUZZER_PIN);
    }
    return;
  }
  // 릴레이는 PC 영업 명령으로만
  relay_update(shop_on);
  // 투입 바퀴 조건 : 손님(떠나고 6초까지) + 다이얼 안 만짐 + 룰렛 쉼 + 영업 중 + 크레딧 0 + 배출 안 함
  // (동전 1개 들어오면 판이 끝날 때까지 멈춤 = 추가 투입 차단)
  bool m_person = near || (near_t && now - near_t < STAY_MS);
  bool m_pot = (long)(pot_move_until - now) > 0;
  bool m_state = st == IDLE || st == READY;
  bool m_open = shop_on && (open_state || !HAS_RELAY) && credits == 0;
  bool m_servo = ds != D_IDLE;  // 배출·흔들기 중엔 동전 감지가 쉬니까 바퀴도 멈춤 (그사이 동전 먹힘 방지)
  bool m_want = m_person && !m_pot && m_state && m_open && !m_servo;
  static bool m_last = false;
  if (m_want != m_last) {
    m_last = m_want;
    Serial.print(m_want ? F("[MOTOR] on") : F("[MOTOR] off :"));
    if (!m_want) {
      if (!m_person) Serial.print(F(" no person"));
      if (m_pot) Serial.print(F(" pot"));
      if (!m_state) Serial.print(F(" spinning"));
      if (!m_open) Serial.print(F(" coin in/closed"));
      if (m_servo) Serial.print(F(" servo"));
    }
    Serial.print(F("  dist="));
    Serial.println(dist, 1);
  }
  motor_update(now, m_want);
  // 캐롤 = 손님 있는 동안(GONE 뒤 6초까지) + 룰렛 쉼. 바퀴가 잠깐 서도(다이얼·역회전·동전) 끊기지 않음
  if (HAS_CAROL) {
    bool c_want = m_person && m_state;
    if (c_want && !mel)
      play(MEL_CAROL, CAROL_LEN);
    else if (!c_want && mel == MEL_CAROL) {
      mel = NULL;
      noTone(BUZZER_PIN);
    }
  }

  // 동전 : 어느 상태든 받는다 (넣은 동전은 배출 통으로 = 재고 +1)
  bool coin = coin_check();
  coin = coin || coin_add > 0;

  if (coin) {
    away_t = now;
    int n = 1;  // 한 번에 1개씩
    coin_add = 0;
    stock_set(stock + n);
    credits = 1;  // 크레딧은 1 을 넘지 않는다 (동전 1개 = 1판)
    PLAY(MEL_COIN);
    coin_fx = true;
    coin_fx_t = now;
    shake();
    Serial.print(F("[COIN] credits="));
    Serial.print(credits);
    Serial.print(F(" stock="));
    Serial.println(stock);
    evt_begin("COIN");
    pkt_int(n);
    pkt_int(credits);
    pkt_end();
    if (st == IDLE)
      go(READY);
  }
  if (FREE_PLAY) {
    if (credits == 0)
      credits = 1;
    if (stock < PAYOUT[win_count])
      stock_set(STOCK_FULL);
    if (st == IDLE)
      go(READY);
  }
  // SW1 = 버튼 또는 PC START
  bool sw1 = sw1_pressed() || ser_sw1;
  ser_sw1 = false;
  if (st == IDLE || st == READY)
    pot_update();  // 도는 중엔 난이도 잠금
  // DHT 는 멜로디(캐롤 포함)·투입 모터·서보가 모두 쉴 때만 읽음 : 읽는 동안 라이브러리가 인터럽트를 끄고,
  // 응답이 깨지면 최대 80ms 까지 꺼져 millis·tone 이 같이 멈춤 (= 캐롤 끊김·흰 공 멈칫). 손님 있는 동안은 마지막 값 사용
  dht_update(now, (st == IDLE || st == READY) && !mel && !servo_on && mot_pwm == 0);

  // 손님 감지 : 룰렛이 멈춰 있을 때만 150ms 마다
  if ((st == IDLE || st == READY) && now - sonar_t >= 150) {
    static unsigned long close_t = 0;  // 마지막으로 70cm 안에 보인 시각
    static unsigned long seen_t = 0;   // 마지막으로 측정에 성공한 시각
    if (now - sonar_t > 500)  // 룰렛 도는 동안 쉬었으면 다시 1초 기다려 줌
      close_t = seen_t = now;
    sonar_t = now;
    dist = read_distance();
    if (dist > 0)
      seen_t = now;
    // 70cm 안이거나, 잠깐(3초 미만) 측정 실패면 아직 손님 있음
    if ((dist > 0 && dist < GONE_CM) || (dist <= 0 && now - seen_t < SONAR_FAIL_MS))
      close_t = now;
    bool n = near;
    if (!near && dist > 0 && dist <= NEAR_CM)
      n = true;
    if (near && now - close_t >= GONE_MS)
      n = false;
    if (n && !near) {
      mood = pick_mood();
      // 떠난 지 6초 안에 돌아온 거면 인사 생략 (캐롤 안 끊기게)
      if (st == IDLE && !(near_t && now - near_t < STAY_MS))
        PLAY(MEL_HELLO);
    }
    if (n != near) {
      Serial.print(n ? F("[NEAR] dist=") : F("[GONE] dist="));
      Serial.print(dist, 1);
      if (n) {
        Serial.print(F(" mood="));
        Serial.print(mood_name(mood));
      }
      Serial.println();
      evt_begin(n ? "NEAR" : "GONE");
      pkt_float(dist);
      if (n)
        pkt_str(mood_name(mood));
      pkt_end();
    }
    near = n;
    if (n)
      near_t = away_t = now;
  }

  switch (st) {
  case IDLE:  // 대기 : 미리보기 > 결로 물결 > 손님 화면 > 금색 칸 숨쉬기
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
        mood = pick_mood();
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

  case READY:  // 크레딧 있음 : 출발 지점 깜빡 + SW1 기다림
    // 손님이 떠나고 30초 동안 출발 안 하면 크레딧 비우고 대기로
    if (!coin_fx && !near && now - away_t >= AWAY_MS) {
      Serial.print(F("[TIMEOUT] credits="));
      Serial.println(credits);
      evt_begin("TIMEOUT");
      pkt_int(credits);
      pkt_end();
      credits = 0;
      go(IDLE);
      break;
    }
    // 투입 이펙트 : 금색으로 한 바퀴 채우고 두 번 번쩍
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
    // 출발. 재고가 이번 단계 반환 개수보다 적으면 이번 판은 무조건 꽝 (줄 돈이 없음)
    if (sw1) {
      credits--;
      pay_n = PAYOUT[win_count];  // 이번 판 반환 개수 (도는 중엔 난이도 잠금이라 그대로)
      rigged = stock < pay_n;
      if (rigged) {
        Serial.println(F("[EMPTY] stock low -> this game loses"));
        evt_begin("EMPTY");
        pkt_int(stock);
        pkt_end();
      }
      PLAY(MEL_START);
      spin_dir = random(0, 2) ? 1 : -1;  // 이번 판 회전 방향
      step_ms = START_MS;
      step_t = now;
      go(SPIN);
      Serial.print(F("[SPIN] from "));
      Serial.print("URDL"[start_dir]);
      Serial.print(F(" -> target "));
      Serial.print("URDL"[target_dir]);
      Serial.println(spin_dir > 0 ? F(" CW") : F(" CCW"));
      evt_begin("GAME");
      pkt_int(win_count);
      pkt_char("URDL"[start_dir]);
      pkt_str(spin_dir > 0 ? "CW" : "CCW");
      pkt_end();
    }
    break;

  case SPIN:  // 최고 속도까지 가속
  case SLOW:  // 감속 -> 정지
    draw_dirs(1 << target_dir);
    if (sw1 && now - st_t < MIN_SPIN_MS)
      sw1 = false;
    if (sw1)
      Serial.println(F("[SW1] stop"));
    // 감속 시작 : 설 칸을 미리 계산(+0~2칸 랜덤)하고 도착 근처면 ASSIST 만큼 끌어당김
    if (st == SPIN && (sw1 || now - st_t > AUTO_SLOW_MS)) {
      if (!sw1) {
        Serial.println(F("[AUTO] 10s -> slow, lose"));
        rigged = true;  // 손님이 안 멈추고 저절로 서면 보정 없이 꽝
      }
      int left = steps_to_stop() + random(0, 3);
      int land = ((pos + spin_dir * left) % LED_COUNT + LED_COUNT) % LED_COUNT;  // 이대로 두면 설 칸
      int d = ((target_pix - land) * spin_dir % LED_COUNT + LED_COUNT) % LED_COUNT;  // 도는 방향으로 몇 칸 더 가야 금색 칸인지
      if (d > LED_COUNT / 2)
        d -= LED_COUNT;
      if (rigged) {
        if (d == 0)
          left++;  // 재고 부족 판 : 보정 없이, 금색 칸에 설 자리면 한 칸 더
      } else if (d != 0 && abs(d) <= ASSIST[win_count] && left + d >= 1) {
        left += d;
        Serial.print(F("[ASSIST] "));
        Serial.println(d);
      } else if (abs(d) == ASSIST[win_count] + 1 && ASSIST[win_count] > 0) {
        // 보정 범위를 한 칸 넘긴 판 : 금색 칸 바로 앞·뒤 칸에 세워 아깝게 빗나감 (결과는 꽝)
        int m = d > 0 ? d - 1 : d + 1;
        if (left + m >= 1) {
          left += m;
          Serial.print(F("[CLOSE] "));
          Serial.println(m);
        }
      }
      slow_left = left;
      go(SLOW);
    }
    // 한 칸 이동 : 가속(SPIN) 또는 감속(SLOW)
    if (now - step_t >= step_ms) {
      step_t = now;
      pos = (pos + spin_dir + LED_COUNT) % LED_COUNT;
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
            dispense(pay_n);
          } else
            PLAY(MEL_LOSE);
          Serial.print(F("[STOP] pos="));
          Serial.print(pos);
          if (win) {
            Serial.print(F(" WIN x"));
            Serial.println(pay_n);
          } else
            Serial.println(F(" LOSE"));
          evt_begin("RESULT");
          pkt_str(win ? "WIN" : "LOSE");
          pkt_int(pos);
          pkt_int(win ? pay_n : 0);  // 배출 개수
          pkt_end();
          res_dht = 0;
          res_quiet_t = now;
          go(RESULT);
        }
      }
    }
    break;

  case RESULT:  // 당첨 = 전체 금색 깜빡 + 배출, 꽝 = 멈춘 칸 빨강. 3.5초 뒤 다음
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
    // 결과 멜로디·배출·서보가 끝나고 1초 더 조용하면 온습도 읽기 (손님이 계속 있으면 여기서만 갱신됨)
    // 실패하면 2.5초 뒤 한 번 더 (DHT22 는 2초 안에 다시 못 읽음), 읽기가 끝날 때까지 결과 화면 유지
    if (mel || ds != D_IDLE || servo_on)
      res_quiet_t = now;
    if (res_dht < 2 && now - res_quiet_t >= 1000) {
      if (res_dht == 0)
        dht_t = now - DHT_MS;
      if (now - dht_t >= DHT_MS) {
        bool ok = dht_update(now, true);
        if (ok)
          dht_log();
        res_dht = ok ? 2 : res_dht + 1;
      }
    }
    if (now - st_t > 3500 && !mel && ds == D_IDLE && res_dht == 2)
      go(credits > 0 ? READY : IDLE);
    break;
  }

  // 튜닝용 1초 로그 (DEBUG_LOG)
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

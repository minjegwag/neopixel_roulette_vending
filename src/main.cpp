/*
  기말 개인 프로젝트 - NeoPixel 룰렛 자판기 (100원 넣고 당첨되면 200원)
  조건 : 학기 중 배운 I/O 전부 사용.  LED 스위치 가변저항 CDS 부저 NeoPixel DHT22 초음파 서보 (+
  14주차 DC모터·릴레이)

  핀 v5 (D0·D1 은 시리얼, 17개 사용, D13 여유) : 출력은 D2~D12, 센서는 A1~A5 로 묶음
    [출력]
    D2  NeoPixel 링 16개 RGBW IN             (7차시)
    D3  수동 부저 (+)          Timer2 tone   (6차시)
    D4  SW1 : 버튼 하나로 출발 / 정지.  PCINT20 (PCINT2_vect) 로 눌림 감지 (3차시).
          전원 켤 때 누르고 있으면 초기화 (운영자) :
          통 안 동전을 전부 배출 -> 링 흰색 깜빡 = 새 동전 STOCK_FULL 개 넣고 SW1 -> 재고 가득
    D5  TB6612 PWMA            Timer0 PWM    (11차시, 동전 투입 바퀴 N20)
    D6  TB6612 AIN1            (STBY=5V)
    D7  TB6612 AIN2 (2026-11-27 : 재고 LED 빼고 역회전용).  3초 정방향마다 0.4초 역방향 = 걸린 동전 빼기
    D8~D11 방향 LED 위 / 오른쪽 / 아래 / 왼쪽 : 링 둘레 4방 (Active Low).  출발 지점 + 공 위치 표시
    D12 릴레이 IN : 영업 스위치.  COM = 외부 5V, NO -> 투입 모터 VM (TB6612)
    A0  서보 SG90 신호         Timer1        (10차시, V+ 는 외부 5V, GND 공통)
    [센서]
    A1  가변저항 와이퍼        (5차시, 난이도 다이얼 : 당첨 칸 1~4)
    A2  CDS (GL5528) 분압      (5차시, 5V-CDS-A2-10k-GND, 밝을수록 큰 값)
    A3  DHT22 온습도 S         (8차시, 기계 상태 감시 : 온도 색 + 결로 경고)
    A4  초음파 Trig, A5 Echo   (9차시)
    경사로 조명 LED : CDS 맞은편.  핀 없이 외부 5V-220옴-LED-GND 직결 (릴레이와 무관, 항상 켜짐)
      -> HAS_RELAY = true (12차시 릴레이 제어, 2026-11-30).  모듈 SZH-EK093, 점퍼 H, DC+ 5V / DC- GND
         HAS_MOTOR : TB6612 헤더 납땜 전까지 false (D5·D6 을 안 건드림)

  동작
    재고   : 넣은 동전이 그대로 배출 통에 쌓인다.  넣으면 +1, 내보내면 -1, EEPROM 에 저장 (전원 꺼도
  유지).  2개 미만이면 게임은 하되 반드시 꽝 (당첨돼도 줄 돈이 없으니까.  보정·치트도 무시) 대기   : 사람 없음 =
  당첨칸만 은은하게 숨쉬기, 나머지 칸은 온도 색 (18도 이하 파랑 ~ 30도 이상 주황) 60cm 안에 사람 =
  밝게 회전 + 인사음 영업   : PC 대시보드 영업 시작(SHOP,1) = 릴레이 ON (딸깍), 영업 종료(SHOP,0) = OFF
             -> 종료하면 투입 모터 VM 전원이 물리적으로 끊겨 동전을 안 받는다 (켤 때는 영업 중, 경사로 조명은 항상 켜짐)
    투입   : 손님이 60cm 안에 있으면 투입 바퀴가 천천히 돈다.  투입구에 올린 동전을 물어 안으로 끌고
  간다 동전이 경사로를 굴러 LED-CDS 사이를 지나가면 빛이 가려져 값이 뚝 떨어짐 -> 크레딧 +1 감시   :
  기계 안 습도가 80% 넘으면 결로 경고음 + 대기 화면이 하늘색 물결로 바뀐다 (75% 밑으로 내려가면
  해제) 동전·CDS 가 젖으면 감지가 틀어지므로 운영자에게 알린다.  입김 한 번으로 시연 가능 출발   :
  도착 지점(금색 1칸)은 켤 때 12·3·6·9시 중 하나로 정해져 안 바뀐다.  출발 지점은 게임마다 4곳 중
  랜덤 (그쪽 방향 LED 와 공 깜빡).  SW1 을 누르면 180ms 간격으로 출발해 점점 빨라져(가속) 최고 속도로
  돈다.  한 칸마다 틱 소리.  난이도 1~4 : 보정 ±3·±2·±1·0칸 + 단계가 높을수록 빠름 (4단계 = 가장 어려움)
             도는 동안 방향 LED 4개 중 공이 있는 쪽(4칸씩 담당)이 켜져 공을 따라간다.
    SW1    : 도는 중에 누르면 감속.  한 칸마다 간격이 일정 비율로 길어지고 틱 소리도 낮아짐 -> 정지
             감속 비율은 난이도마다 고정이라 누르는 타이밍이 실력.  대신 마지막에 랜덤으로 0~2칸
             더 굴러서 같은 순간에 눌러도 결과가 ±1칸 흔들린다.
    난이도별 움직임 (당첨 칸이 적을수록 어렵다)
             당첨 칸   최고 속도   가속(한 칸마다)   감속(한 칸마다)
               4칸       40ms        x0.90            x1.12  (금방 선다 = 노리기 쉽다)
               3칸       34ms        x0.88            x1.10
               2칸       28ms        x0.86            x1.08
               1칸       22ms        x0.84            x1.06  (길게 미끄러진다 = 노리기 어렵다)
    난이도 : 가변저항을 돌리면 당첨 칸 수가 1 / 2 / 3 / 4 개로 바뀌고 링에 1.5초 동안 보여준다.
             돌고 있는 중에는 잠근다 (중간에 바꿔 치기 방지).
    결과   : 금색 칸이면 당첨 멜로디 + 서보 원판 2번 -> 200원 배출, 방향 LED 4개 같이 깜빡
             아니면 꽝 멜로디, 공이 선 쪽 방향 LED 만 깜빡
    치트   : (비밀) 룰렛이 도는 중에 뚜껑 "100" 의 0 속 구멍으로 폰 플래시를 비추면 CDS 값이
             출발 때보다 CHEAT_RISE 이상 뛴다 -> 감속이 끝나도 공이 금색 칸까지 한 칸씩 더 기어가서
  선다. 어두워지는 쪽은 동전 신호와 같아서 치트로 안 쓴다.  소리 없이 시리얼에만 [CHEAT]

  PC 연동 (UART 9600 8N1, 명세 docs/protocol.md, PC 프로그램 pc/dashboard.html)
    PC -> UNO 명령 : $PING  $GET  $STREAM,ms  $COIN,n  $START  $STOP  $OUT,n  $LEVEL,n  $SHOP,0|1   (*체크섬)
    UNO -> PC      : $STA (상태 1초마다)  $EVT (일이 생긴 순간)  $ACK / $NAK (명령 응답)
    '$' 로 시작하지 않는 줄은 아래 테스트 명령 / [태그] 디버그 로그 (시리얼 모니터용)

  시리얼 테스트 명령 (9600, 한 줄 입력 + Enter)
    coin = 동전 1개 넣은 것과 같음 (투입 이펙트 -> SW1 기다림)
    out (또는 인출) = 동전을 최대 WITHDRAW_MAX 개까지 계속 배출. SW1 (또는 s) 누르면 지금 것까지만 내고 멈춤
    c = 동전 1개   p = 배출 1회   f = 재고 가득(12)   e = 재고 0   d = 결로 경고 시험 (습도 +30
  켜기/끄기) j = 원판 흔들기   h = 서보 HOME 고정   o = 서보 DROP 고정   x = 서보 풀기   m = 투입
  바퀴 2초 (HAS_MOTOR 일 때) k = 치트 켜기 (도는 중에 보내기)   s = SW1 누르기 로그의 min / max =
  지난 1초 동안 CDS 가 가장 어두웠던 / 밝았던 값 (동전 = min 이 뚝, 플래시 = max 가 확)

  핵심 4가지 (조교 설명용)
    1. 전부 millis() 비블로킹 상태 기계. 룰렛, 멜로디, 서보 배출, 투입 바퀴가 동시에 돈다.
    2. 타이머 분담 : Timer0 millis + 모터 PWM(D5), Timer1 서보 펄스, Timer2 tone(). 서로 안 겹친다.
    3. NeoPixel show() 는 인터럽트를 약 0.6ms 끈다. 그 사이 서보 펄스 끝(COMPB)이 밀리면
       펄스가 길어져 서보가 튄다 -> ring_show() 는 Timer1 이 조용한 구간에서만 show() 한다.
    4. DHT22 읽기도 인터럽트를 약 5ms 끈다 -> 서보·멜로디·룰렛이 쉬는 대기 상태에서만 2.5초마다
  읽는다.
    5. SW1 은 핀 변화 인터럽트 (PCINT20, 3차시).  ISR 은 플래그만 세우고 40ms 유지 확인(디바운스)은
       loop 에서 한다.  ISR 을 짧게 둬야 서보 Timer1 ISR 이 안 밀린다.
*/

#include <Arduino.h>
#include <avr/interrupt.h>
#include <Adafruit_NeoPixel.h>
#include <EEPROM.h>
#include <DHT.h>

// ── 핀 ────────────────────────────────────────────────
// 출력 D2~D12
const int NEO_PIN = 2;    // NeoPixel 링
const int BUZZER_PIN = 3; // 수동 부저 (tone 은 Timer2 를 쓰지만 핀은 아무거나)
const int SW1_PIN = 4;    // 시작 / 정지 (앞 데크 START)
const int MOTOR_PWM = 5; // TB6612 PWMA  (Timer0 PWM.  D9·D10 은 Timer1 = 서보, D3·D11 은 Timer2 =
                         // tone 이라 D5·D6 만 된다)
const int MOTOR_IN1 = 6;  // TB6612 AIN1
const int MOTOR_IN2 = 7;  // TB6612 AIN2 (역회전).  빵판에서 AIN2 선을 GND 레일 -> D7 로 옮긴다
const bool HAS_REVERSE = true; // AIN2 를 아직 GND 에 꽂아 뒀으면 역회전 자리에서 0.4초 멈추기만 한다 (고장 X)
const unsigned long JAM_FWD_MS = 3000; // 정방향으로 이만큼 돌 때마다
const unsigned long JAM_REV_MS = 400;  // 이만큼 역방향 (걸린 동전 빼기)
const unsigned long DIR_GAP_MS = 100;  // 방향 바꿀 때 AIN1=AIN2=LOW 로 잠깐 멈춘다 (H브리지·기어 보호, 전류 튐 줄이기)
const int RELAY_PIN = 12; // 릴레이 IN (점퍼 H : HIGH = ON).  강의는 A0 지만 A0 = 서보라 D12
const int RELAY_ON = HIGH, RELAY_OFF = LOW; // 점퍼를 L 로 바꾸면 이 두 값만 뒤집는다
// 센서 A1~A5
const int POT_PIN = A1; // 난이도 다이얼
const int CDS_PIN = A2;
const int DHT_PIN = A3; // 온습도
const int TRIG_PIN = A4;
const int ECHO_PIN = A5;
const bool HAS_RELAY = true; // 릴레이 모듈 (점퍼 H, IN D12).  false 면 D12 안 씀, VM 은 외부 5V 직결
const unsigned long RELAY_HOLD_MS = 3000; // 바꾼 뒤 최소 유지 시간 (접점 보호, 12차시 예제3)
const bool HAS_MOTOR = true; // TB6612 납땜하고 배선하면 true
const bool FREE_PLAY = false; // true = 동전 없이 SW1 만으로 룰렛 시험 (크레딧 1 · 재고 자동 채움)
const bool HAS_STOCK_LED = false; // 재고 LED 는 뺐다 (D7 = 모터 AIN2).  재고는 링·시리얼로 본다
const int STOCK_LED = 7;
const int DIR_LEDS[4] = {8, 9, 10,
                         11}; // 방향 LED : 위, 오른쪽, 아래, 왼쪽 (시계 방향 순서, Active Low)
const int STOCK_FULL = 12;    // 리필할 때 통에 넣는 개수
const int PAYOUT = 2;         // 당첨 = 100원 2개
const int EMPTY_N = STOCK_FULL + 3; // 초기화 때 배출 횟수 (통에 남은 개수를 몰라도 넉넉히)
const bool INIT_ON_BOOT = true;      // 켤 때마다 통 비우기 -> 리필 (false 면 SW1 누르고 켤 때만)
const int WITHDRAW_MAX = STOCK_FULL; // 시리얼 out(인출) 한 번에 최대 배출 개수
const bool DEBUG_LOG = false; // true = 1초마다 cds·dist 튜닝 로그 (PC 대시보드는 STA 로 같은 값을 받는다)
const int CREDIT_MAX = 9; // 크레딧이 이만큼 쌓이면 투입 바퀴를 멈춘다 (넣은 동전은 그래도 다 센다)

// ── 룰렛 ──────────────────────────────────────────────
const int LED_COUNT = 16;
// 도착 지점 : 켤 때 위 오른쪽 아래 왼쪽 중 하나로 정하고 끝까지 안 바뀐다 (금색 1칸)
// 출발 지점 : 게임마다 4방향 중 랜덤
// 당첨 칸은 도착 지점 1칸뿐.  난이도 = 보정 : 그냥 두면 설 자리가 도착 지점에서 ASSIST 칸 안이면
// 몇 칸 덜/더 굴러가서 도착 지점에 세워 준다.  단계가 올라갈수록 보정이 줄어든다
const int ASSIST[5] = {0, 3, 2, 1, 0}; // 1단계 ±3칸(약 44%)  2단계 ±2(31%)  3단계 ±1(19%)  4단계 보정 없음(6%)
int win_count = 1;                     // 난이도 단계 1~4 (가변저항)
int target_pix = 0;                    // 도착 지점 칸 번호
bool is_win(int i) {
  return i == target_pix;
}
// 링 실물 보정 (코드 안의 칸 번호는 위=0 에서 시계방향 0~15)
//  - 이 링은 칸 번호가 반시계방향으로 붙어 있다 (동·서가 뒤바뀌어 보였음, 2026-11-27) -> RING_MIRROR
//  - 왼쪽으로 한 칸 돌려 달았음 -> RING_OFS = -1 (위 칸이 실물 15번)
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

// =====================================================
// 0. UART 프로토콜 송신 (UNO -> PC, 4차시 시리얼).  명세 : docs/protocol.md
//    한 줄 = $TYPE,필드,필드*CS\n    CS = '$' 와 '*' 사이 모든 바이트의 XOR (16진 대문자 2자리)
//    tx 로 print 하면 Serial 로 나가면서 XOR 도 같이 쌓인다 -> 체크섬을 따로 계산할 필요가 없다
//    '$' 로 시작하지 않는 줄([COIN] ... 같은 기존 로그)은 사람이 보는 디버그 로그. PC 는 해석 안 함
// =====================================================
class CsPrint : public Print {
public:
  byte cs = 0;
  size_t write(uint8_t c) override {
    cs ^= c;
    return Serial.write(c);
  }
};
CsPrint tx;

void pkt_begin(const __FlashStringHelper* type) { // "$TYPE"
  Serial.write('$');
  tx.cs = 0;
  tx.print(type);
}
template <typename T> void pkt_add(T v) { // ",값"
  tx.write(',');
  tx.print(v);
}
void pkt_addf(float v) { // 소수 1자리, 센서 읽기 실패(NaN)면 NA
  tx.write(',');
  if (isnan(v))
    tx.print(F("NA"));
  else
    tx.print(v, 1);
}
void pkt_end() { // "*CS\n"
  Serial.write('*');
  if (tx.cs < 0x10)
    Serial.write('0');
  Serial.print(tx.cs, HEX);
  Serial.write('\n');
}
void evt_begin(const __FlashStringHelper* name) { // 이벤트 : $EVT,이름,...
  pkt_begin(F("EVT"));
  pkt_add(name);
}

// ── 튜닝 값 ───────────────────────────────────────────
const int COIN_DROP = 60;          // CDS 값이 기준보다 이만큼 떨어지면 동전
const int CHEAT_RISE = 150;        // 룰렛 출발 때보다 이만큼 밝아지면 치트 (플래시)
const float NEAR_CM = 60.0;        // 이 안에 사람이 있으면 손님 모드
const unsigned int START_MS = 180; // 출발 속도 (한 칸 ms)
const unsigned int STOP_MS = 450;  // 한 칸 간격이 이보다 길어지면 정지
// 난이도(당첨 칸 수 1~4) 별 움직임.  [0] 은 안 씀
// 단계가 올라갈수록 빠르게 돌고 오래 미끄러진다 (4단계 = 가장 어려움)
const unsigned int TOP_MS[5] = {0, 40, 34, 28, 22}; // 최고 속도 (한 칸 ms)
const int ACCEL[5] = {0, 90, 88, 86, 84};           // 가속 : 한 칸마다 간격 x0.90 ~ x0.84
const int DECEL[5] = {0, 112, 110, 108, 106};       // 감속 : 한 칸마다 간격 x1.12 ~ x1.06
const unsigned long AUTO_SLOW_MS = 10000;           // 정지 안 눌러도 10초 뒤 자동 감속
const unsigned long MIN_SPIN_MS = 1500;             // 출발 후 1.5초 동안은 SW1 정지를 안 받는다 (출발 버튼 뗄 때 튐 방지)
const int ANG_HOME = 0;   // 원판 구멍이 동전 통 아래 (3D 설계 : 통과 배출구가 180도 반대편)
const int ANG_DROP = 180; // 원판 구멍이 배출구 위 (배출구는 ±15도 긴 구멍이라 조금 어긋나도 된다)
const unsigned long MOVE_MS = 500; // 서보가 이동하는 시간
const int SHAKE_ANG = 6; // 동전 들어온 뒤 원판 흔들기 각도 (통 안에서 기대 선 동전을 눕힌다)
const unsigned int SHAKE_WAIT = 700;         // CDS 통과 -> 동전통 바닥까지 기다리는 시간
const unsigned int SHAKE_STEP = 150;         // 흔들기 한 번 간격
const float DAMP_ON = 80.0, DAMP_OFF = 75.0; // 결로 경고 켜기 / 끄기 습도 (%)
const unsigned long DHT_MS = 2500;           // DHT22 는 2초에 한 번까지만 읽힌다
const int INTAKE_PWM = 150;                  // 투입 바퀴 PWM (0~255).  동전을 못 끌면 올린다
const int DIR_PIX[4] = {
    0, 4, 8, 12}; // 링에서 위 오른쪽 아래 왼쪽 칸 (출발 = 위, 도착 = 넷 중 랜덤)

// =====================================================
// 1. 서보 : Timer1 CTC, 8분주 (0.5us), OCR1A = 20ms, COMPA HIGH / COMPB LOW  (10차시 예제2)
// =====================================================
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

// 펄스를 끊는다. 쉬는 동안 서보가 떨거나 웅웅거리지 않는다
void servo_detach() {
  TIMSK1 = 0;
  PORTC &= ~(1 << PORTC0);
  servo_on = false;
}

// =====================================================
// 2. NeoPixel 안전 출력 : 서보 펄스와 안 겹치게
//    한 주기 40000칸 중  [펄스 끝 + 여유 ~ 18.5ms] 구간에서만 show()
// =====================================================
void ring_show() {
  if (servo_on) {
    while (true) {
      noInterrupts();
      unsigned int t = TCNT1;
      unsigned int end = pulse_ticks + 200; // 펄스 끝 + 100us
      interrupts();
      if (t > end && t < 37000)
        break; // show 0.6ms(1300칸) 해도 20ms 전에 끝남
    }
  }
  ring.show();
}

// =====================================================
// 3. 부저 : 비블로킹 멜로디 (tone 은 Timer2)
// =====================================================
struct Note {
  unsigned int hz;
  unsigned int ms;
}; // hz 0 = 쉼표

const Note MEL_HELLO[] PROGMEM = {{784, 90}, {988, 90}, {1175, 160}};
const Note MEL_COIN[] PROGMEM = {{988, 70}, {1319, 260}};
const Note MEL_START[] PROGMEM = {{659, 70}, {784, 70}, {1047, 140}};
const Note MEL_WIN[] PROGMEM = {{523, 110}, {659, 110}, {784, 110}, {1047, 220},
                        {0, 60},    {784, 110}, {1047, 450}};
const Note MEL_ERR[] PROGMEM = {{220, 150}, {0, 60}, {220, 300}};
const Note MEL_FILL[] PROGMEM = {{1047, 80}, {1319, 80}, {1568, 80}, {2093, 200}};
const Note MEL_LOSE[] PROGMEM = {{392, 240}, {370, 240}, {349, 240}, {330, 600}};
const Note MEL_DAMP[] PROGMEM = {{1760, 80}, {0, 80}, {1760, 80}, {0, 80}, {1760, 80}};

// 투입 모터가 도는 동안 반복하는 캐롤 (모터 소음 가리기).  끄려면 HAS_CAROL = false
// CAROL_SONG 으로 곡을 고른다 : 0 = Jingle Bells (후렴), 1 = We Wish You a Merry Christmas (잔잔하게)
const bool HAS_CAROL = true;
const int CAROL_SONG = 1;
#define Q 240 // 4분음표 ms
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

// We Wish You a Merry Christmas (영국 전래 캐롤, 3/4박자, G장조).  잔잔하게 : 느린 템포 + 낮은 음역 +
// 음을 75% 만 울리고 끊어서 음 사이에 여유, 프레이즈 끝마다 쉼표, 한 바퀴 돌면 길게 쉰다.
#define Q 420 // 4분음표 ms (Jingle Bells 240 보다 훨씬 느림)
#define E (Q / 2)
const Note MEL_WISH[] PROGMEM = {
    {294, Q},                                         // We
    {392, Q}, {392, E}, {440, E}, {392, E}, {370, E}, // wish you a mer-ry
    {330, Q}, {330, Q}, {330, Q},                     // Christ-mas, we
    {440, Q}, {440, E}, {494, E}, {440, E}, {392, E}, // wish you a mer-ry
    {370, Q}, {294, Q}, {294, Q},                     // Christ-mas, we
    {494, Q}, {494, E}, {523, E}, {494, E}, {440, E}, // wish you a mer-ry
    {392, Q}, {330, Q}, {294, E}, {294, E},           // Christ-mas and a
    {330, Q}, {440, Q}, {370, Q},                     // hap-py new
    {392, Q * 3},                                     // year
    {0, Q * 6}};                                      // 두 마디 쉬고 다시
#undef E
#undef Q

const Note* const MEL_CAROL = CAROL_SONG == 1 ? MEL_WISH : MEL_JINGLE;
const int CAROL_LEN = CAROL_SONG == 1 ? sizeof(MEL_WISH) / sizeof(Note) : sizeof(MEL_JINGLE) / sizeof(Note);

const Note* mel = nullptr;
int mel_len = 0, mel_idx = 0;
unsigned long mel_t = 0;
byte mel_gate = 90; // 음 길이 중 실제로 울리는 비율 (%).  나머지는 무음 = 음 사이 여유

void start_note() {
  mel_t = millis();
  unsigned int hz = pgm_read_word(&mel[mel_idx].hz); // 멜로디는 플래시(PROGMEM)에 있다 (RAM 절약)
  if (hz)
    tone(BUZZER_PIN, hz, pgm_read_word(&mel[mel_idx].ms) * (unsigned long)mel_gate / 100);
  else
    noTone(BUZZER_PIN);
}
void play(const Note* m, int n) {
  mel = m;
  mel_len = n;
  mel_idx = 0;
  mel_gate = (m == MEL_WISH) ? 75 : 90; // 잔잔한 캐롤만 더 끊어서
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

// 룰렛 틱 : 멜로디가 안 나올 때만 짧게 '틱'
void tick(unsigned int hz) {
  if (!mel)
    tone(BUZZER_PIN, hz, 6);
}

// =====================================================
// 4. 입력 : 버튼 (눌리는 순간만), 동전 (CDS), 사람 (초음파)
// =====================================================
// SW1 = D4 = PD4 = PCINT20 (그룹 2, PORTD).  3차시 핀 변화 인터럽트.
//   PCINT 는 엣지를 못 고른다 : 누를 때도 뗄 때도, 채터링으로 튈 때도 걸린다.
//   그래서 ISR 은 "바뀌었다" 플래그만 세우고, 진짜 눌림 판정은 loop 쪽 sw1_pressed() 가 한다.
//   (D2 링 · D3 부저도 PORTD 지만 PCMSK2 에 PCINT20 만 켜서 SW1 만 걸린다)
volatile bool sw1_irq = false;
ISR(PCINT2_vect) {
  sw1_irq = true;
}

// SW1 이 눌린 순간이면 true.  인터럽트가 알려 준 변화가 40ms 동안 유지돼야 인정
// (튀는 잡음 · 플런저 떨림 · 모터 잡음 무시).  튈 때마다 ISR 이 다시 걸려 40ms 를 새로 센다
int sw1_last = HIGH;      // 마지막으로 인정한 상태
unsigned long sw1_t = 0;  // 마지막 변화 시각
bool sw1_check = false;   // 변화가 와서 확인 중
bool sw1_pressed() {
  if (sw1_irq) { // 새 변화 : 40ms 다시 센다
    noInterrupts();
    sw1_irq = false;
    interrupts();
    sw1_check = true;
    sw1_t = millis();
  }
  if (!sw1_check)
    return false;
  int now = (PIND & (1 << PIND4)) ? HIGH : LOW;
  if (now == sw1_last) { // 튀었다 제자리 : 무시
    sw1_check = false;
    return false;
  }
  if (millis() - sw1_t < 40)
    return false;
  sw1_last = now; // 40ms 유지 = 진짜 변화
  sw1_check = false;
  return now == LOW; // 눌림 (HIGH -> LOW) 만 true
}
bool ser_sw1 = false; // 시리얼 s 로 누른 SW1 (시험용)

extern unsigned long coin_mute_until;
long cds_base16 = 0; // 기준 밝기 x16 (천천히 따라감)
bool coin_dark = false;
unsigned long cds_t = 0, dark_t = 0;
int cds_now = 0;
int cds_min = 1023; // 로그용 : 1초 동안 최저값
int cds_max = 0;    // 로그용 : 1초 동안 최고값
int cds_ref = 0;    // 룰렛 출발 순간의 밝기 (치트 기준)
int bright_n = 0;   // 연속으로 밝았던 횟수
bool cheat = false, stop_req = false, aimed = false;
bool rigged = false; // 출발할 때 재고 < PAYOUT -> 이번 판은 무조건 꽝 (줄 돈이 없다)

// 2ms 마다 CDS 를 읽고, 빛이 가려지는 순간 true
bool coin_check() {
  unsigned long now = millis();
  if (now - cds_t < 2)
    return false;
  cds_t = now;
  cds_now = analogRead(CDS_PIN);
  // 릴레이가 바뀐 직후, 서보가 움직이는 동안, 모터 속도가 바뀌는 동안 : 기준만 다시 잡는다
  //   (서보·모터가 외부 5V 를 끌어 쓰면 경사로 조명이 살짝 어두워져 동전으로 착각 -> 흔들기 -> 또 착각 반복)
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
    if (cds_now < base - COIN_DROP) { // 갑자기 어두워짐 = 동전
      coin_dark = true;
      dark_t = now;
      return true;
    }
    static byte slow_k = 0;                 // 평소엔 주변 밝기를 천천히 따라간다 : 32ms 마다 1/16
    if (++slow_k >= 16) {                   // 2ms 마다 따라가면 빠른 동전에 기준이 같이 내려가 놓친다
      slow_k = 0;
      cds_base16 += cds_now - base;
    }
  } else if (cds_now > base - COIN_DROP / 2 // 다시 밝아짐 = 동전 지나감
             || now - dark_t > 2000) {      // 2초 넘게 어두우면 조명 변화로 보고 기준 다시 잡기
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
  unsigned long t = pulseIn(ECHO_PIN, HIGH, 12000); // 2m 까지만 (최대 12ms 대기)
  return t ? t / 58.0 : -1;
}

// =====================================================
// 4-1. 재고 : EEPROM 0번지에 저장
// =====================================================
int stock = 0;

void stock_set(int n) {
  stock = constrain(n, 0, 250);
  EEPROM.update(0, stock); // 값이 바뀔 때만 실제로 쓴다 (수명 보호)
}

// 방향 LED : mask 비트 0~3 = 위 오른쪽 아래 왼쪽 (켜짐 = LOW)
void draw_dirs(byte mask) {
  for (int d = 0; d < 4; d++)
    digitalWrite(DIR_LEDS[d], (mask >> d) & 1 ? LOW : HIGH);
}
// 링 칸 -> 담당 방향 : 위 = 14 15 0 1, 오른쪽 = 2~5, 아래 = 6~9, 왼쪽 = 10~13
int pix_dir(int p) {
  return ((p + 2) % LED_COUNT) / 4;
}

// 재고 LED : 2개 이상 = 켜짐, 부족 = 깜빡
void draw_stock() {
  if (!HAS_STOCK_LED)
    return;
  bool on = stock >= PAYOUT || (millis() / 250) % 2;
  digitalWrite(STOCK_LED, on ? LOW : HIGH);
}

// =====================================================
// 4-2. 난이도 다이얼 : 0~1023 을 4구간으로.  경계에서 떨리지 않게 ±20 여유
// =====================================================
unsigned long pot_t = 0, preview_until = 0;
unsigned long pot_move_until = 0; // 다이얼을 만지는 중 -> 이때까지 투입 모터 정지
int pot_ref = -1;
int pot_raw = -1; // 마지막 다이얼 값 (로그용)
int level_fix = 0; // 0 = 다이얼로 난이도, 1~4 = PC 가 LEVEL 명령으로 고정                 // 마지막으로 움직였다고 본 값 (잡음은 여기 안 쌓인다)

void pot_update() {
  if (millis() - pot_t < 50)
    return;
  pot_t = millis();
  int raw = 0;
  for (int k = 0; k < 4; k++) // 4번 평균 (모터 잡음이 ADC 를 흔든다)
    raw += analogRead(POT_PIN);
  raw = 1023 - raw / 4; // 오른쪽으로 돌리면 단계가 올라가게 (설치 방향 반대)
  pot_raw = raw;
  static byte pot_hits = 0;
  if (pot_ref < 0)
    pot_ref = raw;
  else if (abs(raw - pot_ref) > 40) { // 40 넘게, 2번 연속 = 손으로 돌리는 중 (모터 잡음은 무시)
    if (++pot_hits >= 2) {
      pot_hits = 0;
      pot_ref = raw;
      pot_move_until = millis() + 1500; // 손 뗀 뒤 1.5초 지나면 모터 다시
      Serial.print(F("[POT] turning raw="));
      Serial.println(raw);
    }
  } else
    pot_hits = 0;
  if (level_fix)
    return; // PC 가 고정한 동안 다이얼은 무시
  int lo = (win_count - 1) * 256, hi = win_count * 256; // 지금 구간
  if (raw < lo - 20 || raw >= hi + 20) {
    win_count = raw / 256 + 1; // 1 ~ 4
    preview_until = millis() + 1500;
    tone(BUZZER_PIN, 600 + win_count * 200, 40);
    Serial.print(F("[LEVEL] win slots="));
    Serial.println(win_count);
    evt_begin(F("LEVEL"));
    pkt_add(win_count);
    pkt_end();
  }
}

// 난이도 미리보기 : 단계 수만큼 금색 점 (위부터 시계방향 12·3·6·9시)
void draw_preview() {
  ring.clear();
  for (int d = 0; d < win_count; d++)
    ring.setPixelColor(DIR_PIX[d], ring.Color(200, 130, 0, 30));
  ring_show();
}

// =====================================================
// 5. 서보 배출기 : 원판을 DROP -> HOME 한 번 = 100원 1개
// =====================================================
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

// 동전이 통에 떨어진 뒤 원판을 0 <-> 6도로 3번 흔든다.
// 세워진 채 벽에 기댄 동전이 있으면 쓰러져 눕는다 (6도면 원판 구멍이 아직 통 아래라 동전이 안
// 나간다)
void shake() {
  if (ds != D_IDLE)
    return; // 배출 중이면 생략 (배출 자체가 흔들기다)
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
    servo_write(shake_left % 2 ? ANG_HOME + SHAKE_ANG : ANG_HOME); // 마지막(0)은 제자리
    ds_wait = SHAKE_STEP;
    if (shake_left <= 0)
      ds = D_REST;
  } else if (ds == D_OUT) { // 동전 떨어짐 -> 돌아가서 다음 동전 받기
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
  } else { // D_REST : 다 왔으면 펄스 끊기
    servo_detach();
    coin_mute_until = now + 300; // 서보 멈춘 직후 전원 흔들림
    ds = D_IDLE;
  }
}

// =====================================================
// 5-1. DHT22 : 기계 상태 감시 (온도 색 + 결로 경고).  읽는 동안 인터럽트가 꺼지므로 조용할 때만
// =====================================================
float temp_c = NAN, rh = NAN;
bool damp = false, damp_test = false;
unsigned long dht_t = 0;

void dht_update(unsigned long now, bool quiet) {
  if (!quiet || now - dht_t < DHT_MS)
    return;
  dht_t = now;
  float h = dht.readHumidity();    // 여기서 실제로 읽는다 (약 5ms)
  float t = dht.readTemperature(); // 방금 읽은 값 재사용
  if (isnan(h) || isnan(t))
    return; // 선 빠짐 / 읽기 실패 -> 이전 값 유지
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

// 온도 색 : 18도 이하 파랑 ~ 30도 이상 주황
uint32_t temp_color(int div) {
  int k = isnan(temp_c) ? 0 : constrain((int)((temp_c - 18.0) * 256 / 12), 0, 256);
  return ring.Color(220L * k / 256 / div, (40 + 50L * k / 256) / div, 200L * (256 - k) / 256 / div,
                    0);
}

// =====================================================
// 5-2. 투입 바퀴 (N20 + TB6612) + 영업 릴레이 (12차시)
// =====================================================
int mot_pwm = 0;
unsigned long mot_t = 0, motor_test_until = 0, coin_mute_until = 0;
bool open_state = false;
bool shop_on = true; // 영업 스위치.  PC 의 SHOP,1 / SHOP,0 으로만 바뀐다 (켤 때 = 영업 중)

// 릴레이 = 영업 스위치.  영업 중 = ON (COM-NO 붙음 -> 투입 모터 VM 에 외부 5V.  경사로 조명은 따로 항상 켜짐)
// 바뀔 때 딸깍.  VM 이 붙고 떨어지며 외부 5V 가 흔들려 조명이 깜빡일 수 있어 0.5초 동안 동전 감지를 쉰다.  잦은 ON/OFF 는 금지라 3초 유지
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

// 투입 바퀴 : 목표 PWM 까지 부드럽게 올리고 내린다 (20ms 마다)
bool mot_rev = false;
unsigned long dir_t = 0;
unsigned long gap_until = 0; // 이 시각까지 방향 전환 정지 구간
void motor_update(unsigned long now, bool want) {
  if (!HAS_MOTOR || now - mot_t < 20)
    return;
  mot_t = now;
  if ((long)(motor_test_until - now) > 0)
    want = true;
  int target = want ? INTAKE_PWM : 0;
  if (mot_pwm != target)
    coin_mute_until = now + 300; // 모터 속도가 바뀌는 동안은 동전 감지 쉼
  if (mot_pwm < target)
    mot_pwm = min(mot_pwm + 10, target);
  else if (mot_pwm > target)
    mot_pwm = max(mot_pwm - 20, target);
  // 걸림 방지 : 정방향 JAM_FWD_MS 마다 JAM_REV_MS 동안 역방향.
  // 방향을 바꿀 때마다(정->역, 역->정) DIR_GAP_MS 동안 두 입력을 LOW (Stop) 로 두고 바꾼다.
  // 정지 구간은 각 구간 시간에 더해서, 실제로 도는 시간은 JAM_FWD_MS / JAM_REV_MS 그대로.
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
    coin_mute_until = now + 300; // 방향 바뀔 때 전원 흔들림
  digitalWrite(MOTOR_IN1, mot_pwm > 0 && !mot_rev && !gap ? HIGH : LOW);
  if (HAS_REVERSE)
    digitalWrite(MOTOR_IN2, mot_pwm > 0 && mot_rev && !gap ? HIGH : LOW);
  analogWrite(MOTOR_PWM, mot_pwm);
}

// =====================================================
// 6. 화면
// =====================================================
uint32_t slot_color(int i, int div) {
  if (is_win(i))
    return ring.Color(200 / div, 130 / div, 0, 0); // 금색 = 당첨
  if (i % 2)
    return ring.Color(160 / div, 0, 20 / div, 0); // 빨강
  return ring.Color(0, 30 / div, 160 / div, 0);   // 파랑
}

void draw_board(int pos, bool ball) {
  for (int i = 0; i < LED_COUNT; i++)
    ring.setPixelColor(i, slot_color(i, 8));
  if (ball)
    ring.setPixelColor(pos, ring.Color(40, 40, 40, 200)); // 공 = 흰색
  ring_show();
}

// =====================================================
// 7. 상태 기계
// =====================================================
enum State { IDLE, READY, SPIN, SLOW, RESULT };
State st = IDLE;
unsigned long st_t = 0, frame_t = 0, step_t = 0, sonar_t = 0, near_t = 0;
// 동전 투입 이펙트 : 금색이 링을 한 바퀴 채운 뒤 두 번 번쩍.  이 동안 SW1 은 무시 (바로 시작 안 함)
const unsigned long COIN_FX_MS = 1400;
unsigned long coin_fx_t = 0;
bool coin_fx = false;
int credits = 0, pos = 0, slow_left = 0; // slow_left = 감속 시작 후 남은 칸 수
unsigned int step_ms = START_MS;
bool near = false, win = false;
float dist = -1;

// 지금 감속을 시작하면 몇 칸 뒤에 서는지 (덤 칸 0 기준).  감속은 정해진 비율이라 미리 계산된다
int steps_to_stop() {
  unsigned int m = step_ms;
  int n = 0;
  do {
    n++;
    m = m * DECEL[win_count] / 100 + 1;
  } while (m <= STOP_MS);
  return n;
}

// ── 출발 지점 : 위 오른쪽 아래 왼쪽 4곳 중 하나 ──
int target_dir = 0; // 도착 방향 0~3 = 위 오른쪽 아래 왼쪽 (켤 때 한 번 정함)
int start_dir = 0;  // 출발 방향 (게임마다 랜덤)
void new_start() {
  start_dir = random(0, 4);
  pos = DIR_PIX[start_dir]; // 공을 그 지점으로 옮긴다
}

void go(State s) {
  st = s;
  st_t = millis();
  if (s == READY)
    new_start(); // 준비 상태가 될 때마다 새 출발 지점
}

// 초기화 단계 : 0 = 평소, 1 = 통 비우는 중, 2 = 새 동전 넣고 SW1 기다림
int init_phase = 0;

// 시리얼 한 줄 읽기 : '\n' 이 오면 true, 내용은 rx_buf ('\r' 은 버림 = CR LF 도 OK)
// 64바이트($ ~ \n) 넘는 줄은 \n 까지 버리고 rx_long 표시 -> NAK LONG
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
        continue; // 빈 줄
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

// 초기화 중이면 true (평소 상태 기계를 건너뛴다)
// init_phase 3 = 인출 : 최대 WITHDRAW_MAX 개 배출, SW1 누르면 지금 동전까지만
bool init_update(unsigned long now) {
  if (init_phase == 0)
    return false;
  coin_mute_until = now + 300; // 초기화 중엔 동전 감지 안 함
  static bool init_skip = false;
  if (init_phase == 1 && !init_skip && (sw1_pressed() || ser_sw1)) {
    ser_sw1 = false;
    init_skip = true; // 비우는 중 SW1 : 지금 동전까지만 내고 바로 메인으로
    if (disp_left > 1)
      disp_left = 1;
    Serial.println(F("[INIT] skip -> main"));
  }
  if (init_phase == 1 && init_skip && ds == D_IDLE) {
    init_skip = false;
    init_phase = 0;
    stock_set(STOCK_FULL); // 리필 단계도 건너뜀 = 통이 찼다고 본다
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
    draw_dirs(1 << ((now / 150) % 4)); // 방향 LED 가 빙글빙글
    if (now - frame_t >= 30) {      // 링 = 빨간 점 3개가 돈다
      frame_t = now;
      ring.clear();
      for (int k = 0; k < 3; k++)
        ring.setPixelColor((now / 60 + k * 5) % LED_COUNT, ring.Color(200, 20, 0, 0));
      ring_show();
    }
    if ((sw1_pressed() || ser_sw1) && disp_left > 1) {
      ser_sw1 = false;
      disp_left = 1; // 지금 나가는 동전까지만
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

// =====================================================
// 8. UART 프로토콜 수신 (PC -> UNO) + 상태 주기 전송.  명세 : docs/protocol.md
//    loop() 맨 앞에서 serial_poll() 한 번.  ISR 안에서는 시리얼을 안 쓴다
// =====================================================
unsigned int stream_ms = 1000; // STA 자동 전송 주기 (0 = 끔)
unsigned long sta_t = 0;
int coin_add = 0; // PC(COIN 명령)·시리얼(coin)로 넣은 동전 수 -> loop 에서 진짜 동전과 같이 처리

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

// $STA,상태,크레딧,재고,단계,도착,거리,온도,습도,CDS,다이얼,모터,릴레이,영업*CS
void send_sta() {
  pkt_begin(F("STA"));
  pkt_add(state_name());
  pkt_add(credits);
  pkt_add(stock);
  pkt_add(win_count);
  pkt_add("URDL"[target_dir]);
  if (dist < 0)
    pkt_add(-1); // 측정 실패
  else
    pkt_addf(dist);
  pkt_addf(temp_c);
  pkt_addf(rh);
  pkt_add(cds_now);
  pkt_add(pot_raw);
  pkt_add(mot_rev ? -mot_pwm : mot_pwm); // 역회전 중이면 음수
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
void ack(const char* cmd) { // 뒤에 pkt_add(...) 로 값 붙이고 pkt_end()
  pkt_begin(F("ACK"));
  pkt_add(cmd);
}

// '$' 로 시작한 줄 : 형식 -> 체크섬 -> 명령 이름·인자 -> 상태 검사 -> 실행, 반드시 ACK 또는 NAK
void run_cmd(unsigned long now) {
  char* star = strchr(rx_buf, '*');
  if (!star || strlen(star) != 3 || !isxdigit(star[1]) || !isxdigit(star[2])) {
    nak("?", F("FMT"));
    return;
  }
  *star = 0; // 몸통 끝
  char* c = rx_buf + 1; // '$' 다음 = 명령 이름
  byte sum = 0;
  for (char* q = c; *q; q++)
    sum ^= *q;
  if (sum != strtol(star + 1, nullptr, 16)) {
    nak("?", F("CS"));
    return;
  }
  long arg = -1; // -1 = 인자 없음
  char* comma = strchr(c, ',');
  if (comma) { // 인자는 정수 하나
    *comma = 0;
    char* end;
    arg = strtol(comma + 1, &end, 10);
    if (end == comma + 1 || *end || arg < 0) {
      nak(c, F("ARG"));
      return;
    }
  }
  bool idle = init_phase == 0 && (st == IDLE || st == READY); // 룰렛이 쉬는 중

  if (!strcmp(c, "PING")) {
    ack(c);
    pkt_add(now / 1000); // 켜진 뒤 초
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
  } else if (!strcmp(c, "COIN")) { // 동전 n개 넣은 것과 같음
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
  } else if (!strcmp(c, "START")) { // SW1 한 번 = 출발 / 감속 / 초기화 건너뛰기·리필 확인
    bool ok = init_phase == 1 || init_phase == 2 ||
              (init_phase == 0 && ((st == READY && !coin_fx) || st == SPIN || st == SLOW));
    if (arg != -1)
      return nak(c, F("ARG"));
    if (!ok)
      return nak(c, F("BUSY"));
    ser_sw1 = true;
    ack(c);
    pkt_end();
  } else if (!strcmp(c, "STOP")) { // 인출 멈춤 (지금 나가는 동전까지)
    if (init_phase != 3)
      return nak(c, F("BUSY"));
    ser_sw1 = true;
    ack(c);
    pkt_end();
  } else if (!strcmp(c, "OUT")) { // 동전 n개 인출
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
  } else if (!strcmp(c, "LEVEL")) { // 난이도 고정 1~4, 0 = 다이얼로 돌아감
    if (arg < 0 || arg > 4)
      return nak(c, F("ARG"));
    if (!idle)
      return nak(c, F("BUSY"));
    level_fix = arg;
    if (arg) {
      win_count = arg;
      preview_until = now + 1500; // 링에 단계 미리보기
    }
    ack(c);
    pkt_add(arg);
    pkt_end();
  } else if (!strcmp(c, "SHOP")) { // 영업 1 = 시작(릴레이 ON), 0 = 종료(릴레이 OFF)
    if (arg != 0 && arg != 1)
      return nak(c, F("ARG"));
    shop_on = arg;
    ack(c);
    pkt_add(arg);
    pkt_end();
  } else
    nak(c, F("CMD"));
}

// '$' 없는 줄 = 시리얼 모니터용 테스트 명령 (예전 그대로, 응답 없음)
void text_cmd(unsigned long now) {
  for (char* q = rx_buf; *q; q++) // 영문은 소문자로
    if (*q >= 'A' && *q <= 'Z')
      *q += 32;
  if (init_phase) { // 초기화 · 인출 중엔 s(SW1) 만
    if (is_cmd("s"))
      ser_sw1 = true;
    return;
  }
  char cmd = rx_buf[1] ? 0 : rx_buf[0]; // 한 글자 명령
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
  if (cmd == 'k' && (st == SPIN || st == SLOW)) {
    cheat = true;
    Serial.println(F("[CHEAT] test"));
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
    digitalWrite(RELAY_PIN, RELAY_OFF); // OFF 값을 먼저 쓰고 출력으로 (반대면 켤 때 딸깍, 12차시)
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
    stock_set(0); // 처음 쓰는 보드 (빈 EEPROM = 255)
  delay(50);
  bool refill = INIT_ON_BOOT || digitalRead(SW1_PIN) == LOW; // 켤 때 초기화 (INIT_ON_BOOT 또는 SW1 누르고 켬)
  sw1_last = digitalRead(SW1_PIN);
  // SW1 핀 변화 인터럽트 켜기 : PCMSK2 에서 PCINT20(D4) 만, PCICR 에서 그룹 2 허용
  PCMSK2 |= (1 << PCINT20);
  PCIFR = (1 << PCIF2);  // 켜기 전에 쌓인 플래그 지우기 (1 을 써야 지워진다)
  PCICR |= (1 << PCIE2);
  draw_stock();
  dht.begin();

  ring.begin();
  ring.clear();
  ring.show();

  servo_write(ANG_HOME); // 원판 제자리
  servo_attach();
  delay(600);
  servo_detach();

  delay(100);
  cds_base16 = (long)analogRead(CDS_PIN) * 16;
  win_count = (1023 - analogRead(POT_PIN)) / 256 + 1;
  randomSeed(analogRead(CDS_PIN) * 31 + micros());
  target_dir = random(0, 4); // 도착 지점은 여기서 한 번만 정한다
  target_pix = DIR_PIX[target_dir];
  Serial.print(F("ROULETTE READY  target="));
  Serial.println("URDL"[target_dir]);
  if (refill) { // 초기화 : 먼저 통을 비운다
    init_phase = 1;
    PLAY(MEL_FILL);
    Serial.println(F("[INIT] emptying..."));
    dispense(EMPTY_N);
  }
  dht_t = millis() - DHT_MS + 1000; // 첫 측정은 1초 뒤 (센서 깨어나는 시간)
}

void loop() {
  unsigned long now = millis();
  serial_poll(now); // PC 명령 받기 + 상태 주기 전송
  melody_update();
  dispense_update();
  if (init_update(now)) {
    motor_update(now, false); // 초기화 · 인출 중엔 투입 바퀴 정지
    if (mel == MEL_CAROL) {
      mel = nullptr;
      noTone(BUZZER_PIN);
    }
    draw_stock();
    return;
  }
  relay_update(shop_on); // 릴레이는 PC 영업 시작/종료 명령으로만 (재고와 무관)
  bool m_person = near || (near_t && now - near_t < 3000); // 손님 (떠나고 3초까지, 켜자마자는 아님)
  bool m_pot = (long)(pot_move_until - now) > 0;             // 다이얼 돌리는 중
  bool m_state = st == IDLE || st == READY;                  // 룰렛 안 도는 중
  bool m_open = shop_on && (open_state || !HAS_RELAY) && credits < CREDIT_MAX;
  bool m_want = m_person && !m_pot && m_state && m_open;
  static bool m_last = false;
  if (m_want != m_last) { // 모터가 켜지고 꺼지는 이유를 로그로
    m_last = m_want;
    Serial.print(m_want ? F("[MOTOR] on") : F("[MOTOR] off :"));
    if (!m_want) {
      if (!m_person) Serial.print(F(" no person"));
      if (m_pot) Serial.print(F(" pot"));
      if (!m_state) Serial.print(F(" spinning"));
      if (!m_open) Serial.print(F(" credits/closed"));
    }
    Serial.print(F("  dist="));
    Serial.println(dist, 1);
  }
  motor_update(now, m_want);
  if (HAS_CAROL) { // 모터가 돌면 캐롤 (다른 효과음이 끝나면 처음부터 다시), 멈추면 끈다
    if (mot_pwm > 0 && !mel)
      play(MEL_CAROL, CAROL_LEN);
    else if (mot_pwm == 0 && mel == MEL_CAROL) {
      mel = nullptr;
      noTone(BUZZER_PIN);
    }
  }

  // ── 동전 : 어느 상태든 받는다 ──
  bool coin = coin_check();
  coin = coin || coin_add > 0;

  // ── 치트 : 도는 중에 플래시 (2ms 샘플 5번 연속 = 10ms 이상 밝음) ──
  if ((st == SPIN || st == SLOW) && !cheat) {
    bright_n = (cds_now > cds_ref + CHEAT_RISE) ? bright_n + 1 : 0;
    if (bright_n >= 5) {
      cheat = true;
      Serial.print(F("[CHEAT] cds="));
      Serial.print(cds_now);
      Serial.print(F(" ref="));
      Serial.println(cds_ref);
      evt_begin(F("CHEAT"));
      pkt_add(cds_now);
      pkt_end();
    }
  }

  if (coin) {
    int n = max(coin_add, 1); // 진짜 동전 1개 또는 PC 가 넣은 n개
    coin_add = 0;
    stock_set(stock + n); // 넣은 동전은 배출 통으로 들어간다
    credits += n;         // 넣은 돈은 절대 버리지 않는다
    PLAY(MEL_COIN);
    coin_fx = true; // 투입 이펙트 먼저, 시작은 SW1 을 눌러야
    coin_fx_t = now;
    shake(); // 통 안 동전 눕히기
    Serial.print(F("[COIN] credits="));
    Serial.print(credits);
    Serial.print(F(" stock="));
    Serial.println(stock);
    evt_begin(F("COIN"));
    pkt_add(n); // 이번에 들어온 동전 수
    pkt_add(credits);
    pkt_end();
    if (st == IDLE)
      go(READY);
  }
  if (FREE_PLAY) { // 시험 모드 : 늘 크레딧 1, 재고가 모자라면 채운다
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
    pot_update(); // 도는 중엔 잠금
  dht_update(now, (st == IDLE || st == READY) && (!mel || mel == MEL_CAROL) && !servo_on);

  // ── 사람 감지 : 룰렛이 멈춰 있을 때만 (pulseIn 이 최대 12ms 막으므로) ──
  if ((st == IDLE || st == READY) && now - sonar_t >= 150) {
    sonar_t = now;
    dist = read_distance();
    bool n = dist > 0 && dist < NEAR_CM; // 한 번만 들어와도 손님 (원래 방식)
    if (n && !near && st == IDLE)
      PLAY(MEL_HELLO);
    if (n != near) {
      Serial.print(n ? F("[NEAR] dist=") : F("[GONE] dist="));
      Serial.println(dist, 1);
      evt_begin(n ? F("NEAR") : F("GONE"));
      pkt_addf(dist);
      pkt_end();
    }
    near = n;
    if (n)
      near_t = now;
  }

  switch (st) {
  case IDLE: // 대기 화면
    draw_dirs(1 << target_dir); // 방향 LED = 도착 방향 하나만 켜 둔다
    if (now - frame_t >= 30) {
      frame_t = now;
      if (now < preview_until) {
        draw_preview();
      } else if (damp) { // 결로 경고 : 하늘색 물결
        for (int i = 0; i < LED_COUNT; i++) {
          int w = (now / 6 + i * 32) % 512;
          if (w > 255)
            w = 511 - w;
          ring.setPixelColor(i, ring.Color(0, w / 4, w / 2, 0));
        }
        ring_show();
      } else if (near) { // 손님 : 공이 천천히 돈다
        draw_board((now / 80) % LED_COUNT, true);
      } else { // 아무도 없음 : 금색 칸만 숨쉬기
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

  case READY: // 크레딧 있음 : 출발 지점 깜빡 + SW1 기다림
    if (coin_fx) { // 투입 이펙트 중 : 버튼 무시
      unsigned long t = now - coin_fx_t;
      if (t >= COIN_FX_MS) {
        coin_fx = false;
        Serial.println(F("[READY] press SW1"));
      } else if (now - frame_t >= 30) {
        frame_t = now;
        ring.clear();
        if (t < 800) { // 0.8초 동안 출발 지점부터 한 칸씩 금색으로 채움
          int n = t * LED_COUNT / 800 + 1;
          for (int k = 0; k < n; k++)
            ring.setPixelColor((pos + k) % LED_COUNT, ring.Color(200, 130, 0, 30));
        } else if ((t - 800) / 150 % 2 == 0) { // 그다음 번쩍 번쩍
          for (int i = 0; i < LED_COUNT; i++)
            ring.setPixelColor(i, ring.Color(255, 170, 0, 120));
        }
        ring_show();
      }
      draw_dirs((now / 100) % 4 == 0 ? 0x0F : 0); // 방향 LED 4개도 같이 반짝
      break;
    }
    draw_dirs(1 << target_dir); // 방향 LED = 도착 방향 (출발 지점은 링의 공 깜빡)
    if (now - frame_t >= 30) {
      frame_t = now;
      if (now < preview_until)
        draw_preview();
      else {
        for (int i = 0; i < LED_COUNT; i++)
          ring.setPixelColor(i, slot_color(i, 8));
        for (int d = 0; d < 4; d++) // 방위 4곳 = 흰빛 살짝 (W 채널만 더함)
          ring.setPixelColor(DIR_PIX[d], slot_color(DIR_PIX[d], 8) | ((uint32_t)20 << 24));
        if ((now / 250) % 2)
          ring.setPixelColor(pos, ring.Color(40, 40, 40, 200)); // 출발 지점 = 공 깜빡
        ring_show();
      }
    }
    if (sw1) { // 출발 지점에서 출발
      credits--;
      rigged = stock < PAYOUT; // 당첨돼도 줄 돈이 없다 -> 게임은 하되 반드시 꽝
      if (rigged) {
        Serial.println(F("[EMPTY] stock low -> this game loses"));
        evt_begin(F("EMPTY"));
        pkt_add(stock);
        pkt_end();
      }
      PLAY(MEL_START);
      step_ms = START_MS; // 천천히 출발
      step_t = now;
      cds_ref = cds_base16 / 16; // 치트 기준 밝기
      bright_n = 0;
      cheat = stop_req = aimed = false;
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

  case SPIN:                      // 최고 속도로 회전
  case SLOW:                      // 감속
    draw_dirs(1 << target_dir); // 도는 중에도 도착 방향만 켜 둔다 (공 따라가기 X)
    if (sw1 && now - st_t < MIN_SPIN_MS)
      sw1 = false;
    if (sw1)
      Serial.println(F("[SW1] stop"));
    if (st == SPIN && !stop_req && (sw1 || now - st_t > AUTO_SLOW_MS)) {
      if (!sw1)
        Serial.println(F("[AUTO] 10s -> slow"));
      if (cheat && !rigged)
        stop_req = true; // 치트 : 금색 칸에 서는 순간까지 최고 속도로 조금 더 돈다
      else {
        int left = steps_to_stop() + random(0, 3); // 감속하면 남는 칸 + 0~2칸 오차
        int d = (target_pix - (pos + left) % LED_COUNT + LED_COUNT) % LED_COUNT;
        if (d > LED_COUNT / 2)
          d -= LED_COUNT; // 도착 지점까지 -7 ~ +8칸 (음수 = 지나쳐서 섬)
        if (rigged) { // 재고 부족 : 보정 없이, 금색 칸에 설 자리면 한 칸 더 굴린다
          if (d == 0)
            left++;
        } else if (d != 0 && abs(d) <= ASSIST[win_count] && left + d >= 1) {
          left += d; // 보정 : 도착 지점에 서도록
          Serial.print(F("[ASSIST] "));
          Serial.println(d);
        }
        slow_left = left;
        go(SLOW);
      }
    }
    if (st == SLOW && cheat && !aimed && !rigged) { // 감속 중에 치트가 걸리면 덤 칸으로 맞춘다
      int left = steps_to_stop();
      while (!is_win((pos + left) % LED_COUNT))
        left++;
      slow_left = left;
      aimed = true;
    }
    if (now - step_t >= step_ms) {
      step_t = now;
      pos = (pos + 1) % LED_COUNT;
      draw_board(pos, true);
      tick(1800 - min(step_ms, STOP_MS) * 2);          // 느려질수록 낮은 틱
      if (st == SPIN && step_ms > TOP_MS[win_count]) { // 가속 구간
        step_ms = step_ms * ACCEL[win_count] / 100;
        if (step_ms < TOP_MS[win_count])
          step_ms = TOP_MS[win_count];
      }
      if (st == SPIN && stop_req && is_win((pos + steps_to_stop()) % LED_COUNT)) {
        slow_left = steps_to_stop(); // 지금 감속하면 정확히 금색 칸에 선다
        aimed = true;
        go(SLOW);
      } else if (st == SLOW) {
        step_ms = step_ms * DECEL[win_count] / 100 + 1;
        if (step_ms > STOP_MS)
          step_ms = STOP_MS + 1; // 덤 칸은 같은 속도로
        if (--slow_left <= 0) { // 정해 둔 칸 수를 다 갔으면 정지 (덤 칸은 STOP_MS 속도로)
          win = is_win(pos) && !rigged; // 재고 부족 판은 절대 당첨 아님 (위에서 금색 칸을 피했다)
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
      draw_dirs(on ? (win ? 0x0F : 1 << target_dir) : 0); // 당첨 = 4개 깜빡, 꽝 = 도착 방향 깜빡
      if (win) { // 당첨 : 링 전체 금색 깜빡
        for (int i = 0; i < LED_COUNT; i++)
          ring.setPixelColor(i, on ? ring.Color(200, 130, 0, 40) : slot_color(i, 8));
      } else { // 꽝 : 멈춘 칸만 빨갛게 깜빡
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

  // ── 튜닝용 로그 (1초마다) ──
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
    Serial.print(pot_raw); // 끝까지 돌려도 안 바뀌면 가변저항 배선 (+ 5V, 가운데 A1, - GND)
    Serial.print(F(" t="));
    Serial.print(temp_c, 1);
    Serial.print(F(" rh="));
    Serial.println(rh, 1);
  }
}

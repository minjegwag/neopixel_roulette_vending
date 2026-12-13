# NeoPixel 룰렛 자판기

마이크로컨트롤러응용 기말 개인 프로젝트 (Arduino UNO R3).
100원을 넣고 START 버튼으로 룰렛을 돌려 세운다. 도착 지점(금색 칸)에 서면 200원이 나온다.

## 사용한 I/O

| 핀 | 부품 | 차시 |
|---|---|---|
| D2 | NeoPixel 링 16개 RGBW | 7차시 |
| D3 | 수동 부저 (Timer2 tone) | 6차시 |
| D4 | SW1 START (INPUT_PULLUP, PCINT20 핀 변화 인터럽트) | 2·3차시 |
| D5 / D6 / D7 | TB6612 PWMA / AIN1 / AIN2 → N20 투입 바퀴 | 11차시 |
| D8~D11 | 방향 LED 위·오른쪽·아래·왼쪽 (Active Low) | 1차시 |
| D12 | 릴레이 IN (영업 스위치, 점퍼 H) | 12차시 |
| A0 | 서보 SG90 (Timer1 CTC 펄스) | 10차시 |
| A1 | 가변저항 (난이도 1~4) | 5차시 |
| A2 | CDS (동전 감지) | 5차시 |
| A3 | DHT22 온습도 | 8차시 |
| A4 / A5 | 초음파 HC-SR04 Trig / Echo | 9차시 |
| D0 / D1 | UART 9600 8N1 ↔ PC 대시보드 (자체 프로토콜) | 4차시 |

## 동작

1. 켜면 통 안 동전을 모두 배출하고(SW1 누르면 건너뜀) 링이 흰색으로 깜빡인다. 동전 12개를 넣고 SW1 → 재고 가득.
2. 도착 지점은 켤 때 12·3·6·9시 중 하나로 정해지고 그 방향 LED가 계속 켜져 있다.
3. 손님이 초음파 60cm 안에 오면 투입 바퀴가 돌고 캐롤이 나온다. 동전이 CDS 앞을 지나면 크레딧 +1.
4. 출발 지점(4곳 중 랜덤)에서 SW1로 출발, 다시 SW1로 감속. 금색 칸에 서면 서보가 100원 2개 배출.
5. 난이도(가변저항): 단계가 높을수록 빠르고, 도착 지점으로 끌어당기는 보정이 줄어든다 (±3 / ±2 / ±1 / 0칸).
6. 재고가 2개 미만이면 게임은 하지만 반드시 꽝 (줄 돈이 없으므로 보정·치트도 무시).
7. 릴레이 = 영업 스위치: PC 대시보드의 영업 시작/종료로 ON/OFF (투입 모터 VM 전원, 경사로 조명은 항상 켜짐). DHT22 습도 80% 이상이면 결로 경고.

## 구조

- delay 없는 millis 상태 기계: IDLE → READY → SPIN → SLOW → RESULT
- 타이머 분담: Timer0 = millis + 모터 PWM(D5), Timer1 = 서보 펄스(A0), Timer2 = 부저 tone(D3)
- NeoPixel show()는 서보 펄스와 겹치지 않는 구간에서만 실행

## PC 프로그램 (UART 양방향)

`pc/dashboard.html` 을 Chrome 또는 Edge 로 열고 **연결** → UNO 의 COM 포트 선택. 설치할 것 없음 (Web Serial).

- UNO → PC: 상태(STA) 1초마다 + 이벤트(동전, 출발, 결과, 배출, 손님, 결로, 영업, 치트)
- PC → UNO: 동전 넣기, START/정지, 인출·멈춤, 난이도 고정, 영업 시작/종료, 상태 주기
- 링 미니맵, 오늘 기록(게임·당첨률·동전 입출), 통신 로그 저장, 체크섬 오류 시연
- 보드 없이 화면 시험: **시뮬레이터**
- 포트를 열면 UNO 가 리셋돼 초기화(통 비우기)부터 시작한다. 바로 쓰려면 START 로 건너뛴다.

프로토콜 명세: [docs/protocol.md](docs/protocol.md) (`$TYPE,필드*XOR\n`, 명령 9종, ACK/NAK, 오류 코드 6종)

## 빌드

PlatformIO: `pio run -t upload`, 모니터 `pio device monitor -b 9600`.
시리얼 모니터용 테스트 명령(Enter): `coin` 동전 1개, `out` 인출, `s` SW1. 대시보드와 동시에 열 수 없다 (포트 하나).

## 회로도

[docs/schematic.png](docs/schematic.png) (KiCad 원본 `docs/schematic.kicad_sch`)

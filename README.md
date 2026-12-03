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
| D0 / D1 | 시리얼 9600 (로그, 테스트 명령) | 4차시 |

## 동작

1. 켜면 통 안 동전을 모두 배출하고(SW1 누르면 건너뜀) 링이 흰색으로 깜빡인다. 동전 12개를 넣고 SW1 → 재고 가득.
2. 도착 지점은 켤 때 12·3·6·9시 중 하나로 정해지고 그 방향 LED가 계속 켜져 있다.
3. 손님이 초음파 60cm 안에 오면 투입 바퀴가 돌고 캐롤이 나온다. 동전이 CDS 앞을 지나면 크레딧 +1.
4. 출발 지점(4곳 중 랜덤)에서 SW1로 출발, 다시 SW1로 감속. 금색 칸에 서면 서보가 100원 2개 배출.
5. 난이도(가변저항): 단계가 높을수록 빠르고, 도착 지점으로 끌어당기는 보정이 줄어든다 (±3 / ±2 / ±1 / 0칸).
6. 재고 2개 이상이면 릴레이 ON (투입 모터·조명 전원). DHT22 습도 80% 이상이면 결로 경고.

## 구조

- delay 없는 millis 상태 기계: IDLE → READY → SPIN → SLOW → RESULT
- 타이머 분담: Timer0 = millis + 모터 PWM(D5), Timer1 = 서보 펄스(A0), Timer2 = 부저 tone(D3)
- NeoPixel show()는 서보 펄스와 겹치지 않는 구간에서만 실행

## 빌드

PlatformIO: `pio run -t upload`, 모니터 `pio device monitor -b 9600`.
시리얼 명령(Enter): `coin` 동전 1개, `out` 인출, `s` SW1.

## 회로도

[docs/schematic.png](docs/schematic.png) (KiCad 원본 `docs/schematic.kicad_sch`)

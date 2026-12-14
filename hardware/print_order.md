# 룰렛 자판기 3D 출력 주문서 (전체 한 번에, 흰색 + 빨강 포인트)

STL 22개를 **각 1개씩** 출력한다. 색은 두 가지.

| 폴더 | 색 | 개수 | 무게 |
|---|---|---|---|
| `흰색_19개` | PLA **흰색** | 19개 | 약 760 g |
| `빨강_3개` | PLA **빨강** | 3개 (`start_plunger` 버튼, `payout` 동전 나오는 곳, `coins` 모형 동전 5개 한 판) | 약 46 g |

## 설정 (모든 파일 같음)

| 항목 | 값 |
|---|---|
| 재료 / 색 | PLA, 위 표대로 흰색 19개 · 빨강 3개 |
| 노즐 / 레이어 | 0.4 mm / 0.2 mm |
| 벽 | 3줄 |
| 채움 | 15 % |
| 서포트 | **없음** (전부 서포트 없이 서게 설계) |
| 방향 | **STL 그대로, 돌리지 말 것** (출력 방향으로 눕혀 둠) |
| 브림 | `upper_body`, `lower_bay` 만 5 mm 권장 (큰 판 모서리 들뜸 방지) |

## 크기

- 조립하면 가로 195 × 세로 205 × 높이 233 mm
- 가장 큰 부품: `lower_bay` 195 × 205 × 62 mm, `base_plate` 195 × 205 × 9 mm, `upper_body` 195 × 155 × 165 mm (256 mm 베드 안에 다 들어감)
- 벽 두께 2.4 mm, 판 두께 3 mm

## 부품 (22개, 약 800 g, 슬라이서 추정 약 27시간)

| 파일 | 무게 | 시간 |
|---|---|---|
| upper_body | 263 g | 6h03m |
| lower_bay | 169 g | 5h00m |
| lid | 80 g | 2h22m |
| disp_frame | 78 g | 3h42m |
| base_plate | 69 g | 2h28m |
| payout (**빨강**) | 36 g | 1h29m |
| hopper | 26 g | 1h12m |
| disc | 16 g | 31m |
| chute_base | 12 g | 31m |
| chute_cover | 10 g | 23m |
| disp_spacer | 8 g | 25m |
| back_panel | 7 g | 19m |
| servo_mount | 7 g | 16m |
| start_plunger (**빨강**) | 5 g | 34m |
| ring_diffuser | 4 g | 9m |
| lamp_cap | 3 g | 13m |
| cds_cap | 2 g | 9m |
| intake_mount | 2 g | 10m |
| wheel_test | 1 g | 7m |
| star_wheel | 0.4 g | 2m |
| pins (핀 22개 한 판) | 2 g | 28m |
| coins (**빨강**, 모형 동전 5개 한 판) | 4 g | 10m |

시간 · 무게는 P1S 급 설정 기준 추정이다 (±20 %).

작은 부품(`pins`, `coins`, `star_wheel`, `wheel_test`, `cds_cap`, `lamp_cap`, `intake_mount`, `ring_diffuser`)도 빠짐없이 같이 보내 주세요.

## 받은 뒤 바로 확인할 것

1. `wheel_test` 별바퀴 3개(점 1 · 2 · 3개)를 N20 축에 끼워 본다. 꽉 끼고 안 헛도는 걸 쓴다 (`star_wheel` = 점 2개와 같은 값).
2. 경사로(`chute_base` + `chute_cover`)에 100원을 굴려 `hopper` 통에 눕는지 본다. 서면 코드의 원판 흔들기(`j`)로 쓰러지는지.
3. SG90 을 `servo_mount` 에 끼우고 원판 높이가 맞는지 (낮으면 받침판 밑에 종이 · 와셔, 높으면 `disp_frame` 받침 기둥 윗면을 사포로 깎는다).

## 조립에 따로 필요한 것

순간접착제(젤), 폼 양면테이프, 테이프. 나사 · 핀은 `pins` 로 대신하고 SG90 나사 2개는 서보에 들어 있다. 점퍼는 키트 것.

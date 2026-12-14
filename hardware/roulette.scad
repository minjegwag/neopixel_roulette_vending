// =====================================================================
//  NeoPixel 룰렛 자판기 외관 (OpenSCAD 2021+)       단위 mm
//  PART 변수로 부품 하나씩 내보낸다.  export.sh 가 STL 전부 만든다.
//    openscad -D 'PART="assembly"' roulette.scad   -> 조립 미리보기
//
//  ★ 출력 전에 캘리퍼스로 재서 고칠 값 (기본값은 일반 규격 추정)
//     COIN_D, COIN_T          100원 동전 지름 / 두께
//     RING_OD                 NeoPixel 16링 바깥 지름 (Adafruit 16링 = 44.5)
//     SW_H                    택트 스위치 빵판 윗면 -> 버튼 꼭대기 높이
//     SG90_EAR_TO_HORN        서보 귀(나사 날개) 아랫면 -> 혼 윗면 높이 (혼 끼운 상태)
//     SG90_SHAFT_OFF          서보 몸통 중심 -> 축 거리
//     BB_T, BB_COL0           빵판 두께 / 빵판 왼쪽 끝 -> 1열 구멍 중심
//     DHT_W, DHT_H            DHT22 모듈 폭 / 높이,  DHT_BODY 흰 센서 몸통
//     BZ_D, BZ_H              수동 부저 지름 / 높이
//     N20                     N20 모터 폭 / 두께 / 길이 (기어박스 + 모터)
//  v2 (2026-11-24) : 무납땜.  스위치·재고 LED·부저는 메인 빵판에 꽂힌 채
//     앞 조작 데크의 플런저·빛 터널·소리 구멍으로 쓴다.  DHT22 그릴, 비밀 치트 구멍,
//     CDS/조명 LED 점퍼 캡, 동전 투입 별바퀴(N20) 자리, 릴레이 자리 추가
// =====================================================================
PART = "assembly";
FRONT_TEXT = false;   // 앞면 · 데크 글씨 (LUCKY ROULETTE, 100 IN 200 WIN, TEMP HUMID, START, STOCK).  뚜껑 "100" 은 치트 구멍이 그 속에 있어 남긴다
INSIDE = false;        // true = 위층 몸통·뚜껑을 빼고 속을 보여준다
$fn = 64;

// ── 실측 값 ──────────────────────────────────────────────
COIN_D  = 24.0;   // 100원 지름
COIN_T  = 1.75;   // 100원 두께
RING_OD = 45.0;   // NeoPixel 링 바깥 지름 (실측 45, 안지름 32)
SW_H    = 3.0;    // 빵판 윗면 -> 스위치 버튼 꼭대기 (실측 : 바닥에서 약 12mm - 빵판 9mm)
BB_T    = 9.0;    // 빵판 두께 (실측 9)
BB_COL0 = 2.25;   // 빵판 왼쪽 끝 -> 1열 구멍 중심 (실측 가로 162 : (162 - 62 x 2.54) / 2)
DHT_W   = 25;     // DHT22 모듈 폭 (실측 2.5 cm)
DHT_H   = 40;     // DHT22 모듈 높이 (실측 4 cm, 핀이 아래)
DHT_BODY = [15, 20, 7.7];    // DHT22 흰 센서 몸통 폭 / 높이 (실측 1.5 x 2 cm) / 기판에서 튀어나온 두께
DHT_BODY_UP = 28;            // 모듈 아랫면 -> 흰 몸통 가운데 (몸통이 기판 위쪽 끝에 붙은 것으로 가정)
BZ_D    = 12.0;   // 수동 부저 지름 (실측 12)
BZ_H    = 8.5;    // 수동 부저 높이 (다리 뺀 몸통)
BZ_OUT  = 2.5;    // 부저가 데크 위로 빼꼼 나오는 높이
N20     = [12.2, 10.2, 26];  // N20 : 넓은 면, 납작한 면, 기어박스+모터 길이
SG90_EAR_TO_HORN = 16.5;
SG90_SHAFT_OFF   = 5.4;
SG90_EAR_PITCH   = 27.5;  // 귀 나사 구멍 간격
SG90_BODY = [22.8, 12.4]; // 몸통 길이, 폭

// ── 몸통 치수 ────────────────────────────────────────────
T   = 2.4;            // 벽 두께
IW  = 190;            // 안쪽 폭 (x)
ID  = 150;            // 안쪽 깊이 (y)  y=0 이 앞
OW  = IW + 2*T;
OD  = ID + 2*T;
LH  = 62;             // 아래 전자부 높이 (선반 윗면까지)
DECK = 50;            // 앞 조작 데크 : 아래층만 앞으로 이만큼 나온다 (y < 0)
SH  = 3;              // 선반 두께
UH  = 165;            // 위 자판기부 안쪽 높이
TOL = 0.3;

// ── 위 자판기부 좌표 (선반 윗면, 앞벽 안쪽 왼쪽 모서리 = 0,0,0) ──
CX = 63; CY = 84;                 // 배출 원판 중심
R_POCKET = 37;                    // 원판 동전 구멍 반지름 위치
DISC_D = 108;
DT = COIN_T - 0.15;               // 원판 두께 : 동전보다 살짝 얇게 (2번째 동전이 안 걸리게)
POCKET_D = COIN_D + 1.4;
TUBE_ID  = COIN_D + 1.6;
TOP_Z = 55;                       // 배출기 윗판 윗면
DISC_Z = TOP_Z + 0.3;             // 원판 아랫면 (= 혼 윗면)
SPACER_H = DT + 0.5;
HOP_Z = TOP_Z + SPACER_H;         // 동전통 판 아랫면
TUBE_H = 40;
FUNNEL_H = 8;

// 동전 경사로 (yz 평면, x = CX)
SLOT_Y0 = 21; SLOT_Y1 = SLOT_Y0 + COIN_D + 2;
RAMP_A = 15;
RAMP_Z0 = 140;                    // 경사로 시작 바닥 높이
RAMP_END = 116;
SENSE_Y = 72;                     // CDS / LED 구멍 위치 (투입 바퀴 뒤)
WHEEL_Y = 50;                     // 투입 별바퀴 중심 y
WHEEL_R = 10;                     // 별바퀴 이빨 끝 반지름
WHEEL_UP = 5.5;                   // 이빨이 경사로 바닥 위로 나오는 높이 (동전을 붙잡는 턱)
CEIL_OPEN_Y = WHEEL_Y + WHEEL_R + 6;   // 여기까지 경사로 천장을 연다 (별바퀴 넘어가는 구간)
function ramp_floor(y) = RAMP_Z0 - (y - SLOT_Y0) * tan(RAMP_A);
GW = 3.0;                         // 동전 홈 폭
TIP_L = 12;                       // 경사로 끝 넘김 구간 길이
TIP_DROP = 2.5;                   // 넘김 구간 바닥이 옆으로 내려가는 깊이 (홈 폭 3 에서 약 40도)

// 앞판 배치 (x, z)
COL_X = 97;                       // 센서·링 기둥 = 앞판 가운데 (안쪽 폭 190 의 중앙 95 에서 +2 : DHT 받침이 배출구 틀과 안 겹치게)
SONAR_D = 15; SONAR_DX = 12.5;    // 초음파 눈 지름 (실측 1.5 cm), 중심 간격 절반 (눈 사이 1 cm -> 중심 간격 25)
SONAR_Z = 145; RING_Z = 104; DHT_Z = 50;
DHT_Z0 = DHT_Z - 22;              // DHT22 모듈 아랫면 높이 (받침 윗면)
DHT_BZ = DHT_Z0 + DHT_BODY_UP;    // 흰 몸통 가운데 높이 = 앞판 창 가운데
DIR_R = 31;                       // 방향 LED 4개 : 링 중심에서 위 오른쪽 아래 왼쪽으로 이 거리
LED_D = 5.0;                      // 방향 LED 지름 (5mm LED, 테두리 5.8 이 안쪽에서 걸린다)
TRAY_W = 38; TRAY_H = 30;

// 배출 경사로 : 30도, y=60 에서 z=45
function pay_z(y) = 45 - (60 - y) * tan(30);

module upper() { translate([T, T, LH]) children(); }


// =====================================================================
// 0-1. 원가 절감 구멍 + 선 정리 고리 (안 보이는 부품만)
// =====================================================================
// 둥근 모서리 창 (r 3) : 벽 · 판 살 빼기용
module rwin(sz) { translate([3, 3, 0]) linear_extrude(sz[2]) offset(r = 3) square([sz[0] - 6, sz[1] - 6]); }
// 바닥 선 고리 : 아치 (안쪽 폭 9, 높이 6).  점퍼 다발을 밑으로 통과시키거나 케이블타이를 건다.  선은 y 방향
module floor_tie() {
  difference() {
    translate([-6.5, -4, 0]) cube([13, 8, 8]);
    translate([-4.5, -5, -1]) cube([9, 10, 7]);
  }
}
// 벽 선 클립 : 세로 C 채널 (안쪽 9 x 6, 입구 3.5).  선을 입구로 밀어 넣는다.  z 방향으로 세워 뽑아도 서포트 없음
// 원점 = 벽 안쪽 면, +y 가 방 안쪽
module wall_clip(h = 10) {
  linear_extrude(h) difference() {
    translate([-6.1, 0]) square([12.2, 7.6]);
    translate([-4.5, -0.01]) square([9, 6]);
    translate([-1.75, 5]) square([3.5, 4]);
  }
}
WIRE_CLIPS = false;   // 선 정리 고리 · 클립 (2026-11-24 민제 : 조립 불편해서 뺌.  배선 구멍은 유지)
BASE_TIES = [[68, 30], [68, 70], [117, 40], [117, 75]];             // 바닥판 선 고리 (전체 좌표 x, y) : 창 사이 살 위
BASE_WIN = [[14, 14, 46, 60], [76, 14, 34, 128], [124, 14, 58, 72], [24, 92, 32, 34]];   // 바닥판 창 (x, y, 가로, 세로)
// 육각 창 : 세로(z) 양 끝을 45도로 깎아 거꾸로 뽑아도 서포트 없이 선다 (평평한 천장 10mm 이하)
module hexwin(w, h, t) {
  c = min((w - 10) / 2, h / 2 - 1);
  linear_extrude(t) polygon([[c, 0], [w - c, 0], [w, c], [w, h - c], [w - c, h], [c, h], [0, h - c], [0, c]]);
}
FRONT_CLIPS = [20, 58, 96];                                          // 위층 앞벽 안쪽 클립 높이 (x = COL_X + 21)

// =====================================================================
// 1. 바닥판 : UNO 기둥 + 빵판 자리
// =====================================================================
UNO_X = 10;                                  // UNO 보드 왼쪽 (USB 쪽이 뒤)
UNO_Y1 = OD - T - 3;                         // USB 모서리
UNO_HOLES = [[13.97, 2.54], [15.24, 50.8], [66.04, 7.62], [66.04, 35.56]];
BB = [162.5, 54.5];                          // 빵판 자리 (실측 162 x 54 + 여유 0.5)
BB_X = 14; BB_Y = -DECK + T + 1;             // 빵판은 데크 밑 (앞쪽)
BB_TOP = BB_T - 1;                           // 빵판 윗면 높이 (자리 1mm 파고 앉음)
YT = BB_Y + BB[1] / 2;                       // 빵판 가운데 홈 줄 = LED·스위치 중심 줄
function colx(k) = BB_X + BB_COL0 + (k - 1) * 2.54;   // 빵판 k 열 x
LED_COLS = [63];                             // 재고 LED 자리 (데크 구멍 x 위치용).  LED 는 암-수 점퍼로 빵판 63열에서 연장
ARROW_COLS = [];                             // v4 : 방향 버튼 없음 (방향 LED 4개는 링 둘레, DIR_R)
SW_COL = 57;                                 // START 스위치 가운데 열 (다리는 56·58 열)
BZ_COL = 4.5;                                // 부저 가운데 열 (데크 왼쪽, 배출컵 옆)
SHELF_WIN = [[125, 6, 58, 140], [84, 6, 26, 18],              // 선반 창 (위층 좌표 x, y, 가로, 세로) : 배출기 틀 오른쪽
             [CX - 58 + 10, CY - 52, 26, 104],    // 배출기 틀 안 왼쪽 (서보 기둥 · 배출 경사로 피함)
             [CX + 22, CY - 52, 26, 104]];        // 배출기 틀 안 오른쪽
RELAY_SEAT = [118, 95, 52, 28];              // 릴레이 모듈 자리 x, y, 가로, 세로
YL = -DECK;                                  // 아래층 앞면 y

module base_plate() {
  difference() {
    translate([0, YL, -3]) cube([OW, OD - YL, 3]);
    translate([BB_X, BB_Y, -1]) cube([BB[0], BB[1], 2]);        // 빵판 자리 1mm
    // 살 빼기 : 큰 창 4개 (빵판 자리 · UNO 기둥 · 릴레이 자리 · 테두리는 남김).  창 사이 살 = 케이블타이 걸이
    for (w = BASE_WIN) translate([w[0], w[1], -4]) rwin([w[2], w[3], 5]);
  }
  if (WIRE_CLIPS) for (t = BASE_TIES) translate([t[0], t[1], 0]) floor_tie();
  // 벽 안쪽에 걸리는 턱
  difference() {
    translate([T + TOL, YL + T + TOL, 0]) cube([IW - 2*TOL, OD - YL - 2*T - 2*TOL, 3]);
    translate([T + TOL + 2, YL + T + TOL + 2, -1]) cube([IW - 2*TOL - 4, OD - YL - 2*T - 2*TOL - 4, 5]);
  }
  for (h = UNO_HOLES)
    translate([UNO_X + h[1], UNO_Y1 - h[0], 0]) difference() {
      cylinder(d = 6, h = 6);
      cylinder(d = 2.5, h = 7);
    }
  // 릴레이 모듈 자리 : 모서리 ㄱ자 4개 (양면테이프로 붙인다)
  for (i = [0, 1]) for (j = [0, 1])
    translate([RELAY_SEAT[0] + i * RELAY_SEAT[2], RELAY_SEAT[1] + j * RELAY_SEAT[3], 0])
      mirror([i, 0, 0]) mirror([0, j, 0]) difference() {
        translate([-2, -2, 0]) cube([7, 7, 4]);
        cube([6, 6, 5]);
      }
}

// =====================================================================
// 2. 아래 전자부 : 선반 + 앞/좌/우 벽.  뒤는 떼는 판
// =====================================================================
// 앞 조작 데크 : 선반 밑으로 매달린 빛 터널 + 플런저 안내관
PL_D = 8;                                    // START 플런저 굵기
AR_D = 6;                                    // 방향 플런저 굵기 (5열 = 12.7 간격이라 가늘게)
GUIDE_Z0 = 30;                               // 안내관 아래 끝
module deck_under() {
  // 부저 통 : 밑에서 밀어 올리면 BZ_OUT 만큼 데크 위로 나온다.  바닥 턱(안지름 BZ_D - 2)에 걸리고 다리에 암 점퍼 2개
  BZ_B = LH + BZ_OUT - BZ_H;                         // 부저 아랫면 높이
  translate([colx(BZ_COL), YT, BZ_B - 1.2]) difference() {
    cylinder(d = BZ_D + 4, h = LH - SH - BZ_B + 1.2 + 0.01);
    translate([0, 0, -1]) cylinder(d = BZ_D - 2, h = LH);
    translate([0, 0, 1.2]) cylinder(d = BZ_D + 0.4, h = LH);
  }
  // START · 방향 플런저 안내관
  for (g = concat([[SW_COL, PL_D]], [for (k = ARROW_COLS) [k, AR_D]]))
    translate([colx(g[0]), YT, GUIDE_Z0]) difference() {
      cylinder(d = g[1] + 4.6, h = LH - SH - GUIDE_Z0 + 0.01);
      translate([0, 0, -1]) cylinder(d = g[1] + 0.6, h = LH);
    }
}
module deck_holes() {
  for (k = LED_COLS) translate([colx(k), YT, LH - SH - 1]) cylinder(d = LED_D + 0.2, h = SH + 2); // 재고 LED 구멍 (밑에서 끼움, 테두리가 걸림)
  translate([colx(SW_COL), YT, LH - SH - 1]) cylinder(d = PL_D + 0.6, h = SH + 2);           // 플런저 구멍
  for (k = ARROW_COLS) translate([colx(k), YT, LH - SH - 1]) cylinder(d = AR_D + 0.6, h = SH + 2);
  translate([colx(BZ_COL), YT, LH - SH - 1]) cylinder(d = BZ_D + 0.4, h = SH + 2);           // 부저 빼꼼 구멍
  // 데크 글씨 (0.6mm 음각)
  if (FRONT_TEXT) for (t = [["STOCK", (colx(LED_COLS[0]) + colx(LED_COLS[len(LED_COLS) - 1])) / 2, 3.5, 8],   // LED 뒤쪽
            ["START", colx(SW_COL), 4.5, -15]])
    translate([t[1], YT + t[3], LH - 0.6]) linear_extrude(1)
      text(t[0], size = t[2], halign = "center", font = "Liberation Sans:style=Bold");
}

module lower_bay() {
  difference() {
    union() {
      translate([0, YL, LH - SH]) cube([OW, OD - YL, SH]);    // 선반 (앞은 조작 데크)
      translate([0, YL, 0]) cube([OW, T, LH]);                 // 앞
      translate([0, YL, 0]) cube([T, OD - YL, LH]);            // 왼
      translate([OW - T, YL, 0]) cube([T, OD - YL, LH]);       // 오
      deck_under();
      // 뒷판 나사 블록 4개
      for (x = [T, OW - T - 8]) for (z = [4, LH - SH - 9])
        translate([x, OD - T - 8, z]) cube([8, 8, 8]);
    }
    deck_holes();
    // 뒷판 나사 구멍 (M3 셀프탭)
    for (x = [T + 4, OW - T - 4]) for (z = [8, LH - SH - 5])
      translate([x, OD - T - 9, z]) rotate([-90, 0, 0]) cylinder(d = 2.5, h = 10);
    // 선반 창 : 위층 몸통에 가려 안 보이는 선반은 뚫는다 (필라멘트 절약 + 선 통로).
    //   오른쪽 큰 창 = 링 · 초음파 · DHT22 · 방향 LED 선,  배출기 틀 안 좌우 = 서보 선.  배출 경사로 · 서보 기둥 자리 · 테두리는 남긴다
    upper() for (w = SHELF_WIN) translate([w[0], w[1], -SH - 1]) linear_extrude(SH + 2)
      offset(r = 3) offset(delta = -3) square([w[2], w[3]]);
    // 위층 맞춤 핀 구멍
    for (p = pins()) translate([p[0], p[1], LH - 8]) cylinder(d = 3.2, h = 9);
  }
}
function pins() = [[T / 2 + 0.01, 20], [T / 2 + 0.01, OD - 20], [OW - T / 2 - 0.01, 20], [OW - T / 2 - 0.01, OD - 20]];
// 벽 두께 2.4 에 3.2 구멍은 못 뚫으므로 핀 자리는 모서리 블록으로 보강
module pin_blocks(z0, h) {
  for (p = pins()) translate([p[0] < OW / 2 ? 0 : OW - 7, p[1] - 4, z0]) cube([7, 8, h]);
}

module lower_bay_full() {
  difference() {
    union() { lower_bay(); pin_blocks(LH - 12, 12 - SH); }
    for (p = pins()) translate([p[0] < OW / 2 ? 3.5 : OW - 3.5, p[1], LH - 10]) cylinder(d = 3.2, h = 11);
  }
}

module back_panel() {
  difference() {
    translate([T + TOL, OD - T, 0]) cube([IW - 2*TOL, T, LH - SH - TOL]);
    for (x = [T + 4, OW - T - 4]) for (z = [8, LH - SH - 5])
      translate([x, OD - T - 1, z]) rotate([-90, 0, 0]) cylinder(d = 3.4, h = 5);
    // 큰 창 : USB · 어댑터 · 선 전부 여기로 (뒤는 안 보이니 크게).  나사 구멍 둘레만 남긴다
    translate([T + 12, OD - T - 1, 4])
      cube([IW - 2 * TOL - 20, T + 2, LH - SH - TOL - 10]);
  }
}

// =====================================================================
// 3. 위 자판기부 몸통 (바닥, 뚜껑 없는 통)
// =====================================================================
module upper_body() {
  difference() {
    union() {
      difference() {
        translate([0, 0, LH]) cube([OW, OD, UH]);
        translate([T, T, LH - 1]) cube([IW, ID, UH + 2]);
      }
      pin_blocks(LH, 10);
      upper() dht_holder();
      if (WIRE_CLIPS) upper() for (z = FRONT_CLIPS) translate([COL_X + 21, 0, z]) wall_clip();   // 기둥 선(링 · 초음파 · DHT · 방향 LED) 정리 클립
    }
    for (p = pins()) translate([p[0] < OW / 2 ? 3.5 : OW - 3.5, p[1], LH - 1]) cylinder(d = 3.2, h = 9);
    // 뒷벽 큰 창 (선 · 정비용).  위 25 mm 와 아래 10 mm 띠, 양옆 14 mm 기둥만 남긴다
    translate([14, OD - T - 1, LH + 10]) cube([OW - 28, T + 2, UH - 35]);
    upper() {
      // 배출구
      translate([CX - TRAY_W / 2, -T - 1, -1]) cube([TRAY_W, T + 2, TRAY_H + 1]);
      // 초음파 눈 2개
      for (dx = [-SONAR_DX, SONAR_DX]) translate([COL_X + dx, -T - 1, SONAR_Z]) rotate([-90, 0, 0]) cylinder(d = SONAR_D + 0.8, h = T + 2);
      // NeoPixel 링 창 (윗부분 처짐은 디퓨저 테두리가 가린다)
      translate([COL_X, -T - 1, RING_Z]) rotate([-90, 0, 0]) cylinder(d = RING_OD + 1.2, h = T + 2);
      // 방향 LED 4개 (안쪽에서 끼우고 글루건) + 바깥쪽 작은 삼각형 음각
      for (a = [90, 0, 270, 180]) translate([COL_X + DIR_R * cos(a), 0, RING_Z + DIR_R * sin(a)]) {
        translate([0, -T - 1, 0]) rotate([-90, 0, 0]) cylinder(d = LED_D + 0.2, h = T + 2);
        translate([7 * cos(a), -T + 0.6 - 0.01, 7 * sin(a)]) rotate([90, 0, 0]) rotate(a) linear_extrude(1)
          polygon([[2.2, 0], [-1.4, 2.2], [-1.4, -2.2]]);
      }
      // DHT22 창 : 흰 센서 몸통이 앞판 밖으로 빼꼼 (기판은 안쪽 턱에 걸린다)
      translate([COL_X - DHT_BODY[0] / 2 - 0.4, -T - 1, DHT_BZ - DHT_BODY[1] / 2 - 0.4])
        cube([DHT_BODY[0] + 0.8, T + 2, DHT_BODY[1] + 0.8]);
      // 글씨 (앞면 0.8mm 음각) : FRONT_TEXT = false 면 없음 (2026-11-24 민제 : 앞면 글자 전부 삭제)
      if (FRONT_TEXT) for (t = [["LUCKY", 33, 128, 12], ["ROULETTE", 33, 115, 7.5], ["100 IN", 162, 128, 8.5], ["200 WIN", 162, 115, 8.5]])
        translate([t[1], -T + 0.8 - 0.01, t[2]]) rotate([90, 0, 0]) linear_extrude(1)
          text(t[0], size = t[3], halign = "center", font = "Liberation Sans:style=Bold");
      if (FRONT_TEXT) translate([COL_X, -T + 0.8 - 0.01, DHT_Z - 15]) rotate([90, 0, 0]) linear_extrude(1)
        text("TEMP  HUMID", size = 4.5, halign = "center", font = "Liberation Sans:style=Bold");
    }
  }
}

// DHT22 모듈 자리 : 앞판 안쪽.  양옆 턱 + 받침.  센서 몸통을 창에 끼우고 기판을 앞판에 대고 양면테이프
module dht_holder() {
  z0 = DHT_Z0;                               // 받침 윗면 = 모듈 아랫면
  for (s = [-1, 1]) translate([COL_X + s * (DHT_W / 2 + 1.2) - 1, -0.01, z0]) cube([2, 9, DHT_H + 4]);
  hull() {                                   // 받침 (밑면 45도라 서포트 없이 출력)
    translate([COL_X - DHT_W / 2 - 2.2, -0.01, z0 - 3]) cube([DHT_W + 4.4, 9, 3]);
    translate([COL_X - DHT_W / 2 - 2.2, -0.01, z0 - 12]) cube([DHT_W + 4.4, 0.01, 1]);
  }
}

// 뚜껑 : 동전 투입구 + 안쪽 턱
CHEAT_DX = 4.22;                             // "100" 글자 가운데 -> 마지막 0 의 왼쪽 획 가운데 (획 폭 1.52)
module lid() {
  difference() {
    union() {
      translate([0, 0, LH + UH]) cube([OW, OD, 3]);
      // 동전 경사로를 끼우는 레일 2줄 (경사로 판 두께 9 + 여유)
      upper() for (x = [CX - GW / 2 - 3 - 0.25 - 2, CX + GW / 2 + 3 + 0.25])
        translate([x, SLOT_Y0 - 6, UH - 15]) cube([2, RAMP_END - SLOT_Y0 + 6, 15.01]);
      difference() {
        translate([T + TOL, T + TOL, LH + UH - 4]) cube([IW - 2*TOL, ID - 2*TOL, 4.01]);
        translate([T + TOL + 2, T + TOL + 2, LH + UH - 5]) cube([IW - 2*TOL - 4, ID - 2*TOL - 4, 6]);
      }
    }
    upper() {
      // 투입구 : 길이 COIN_D+1 이라 500원(26.5) 은 안 들어간다
      translate([CX - 1.3, (SLOT_Y0 + SLOT_Y1) / 2 - (COIN_D + 1) / 2, UH - 1]) cube([2.6, COIN_D + 1, 6]);
      // 투입구 깔때기 모따기
      translate([CX, (SLOT_Y0 + SLOT_Y1) / 2, UH + 3.01]) hull() {
        translate([-3.5, -(COIN_D + 5) / 2, -1.5]) cube([7, COIN_D + 5, 0.01]);
        translate([-1.3, -(COIN_D + 1) / 2, -2.5]) cube([2.6, COIN_D + 1, 0.01]);
      }
      // "100" 의 마지막 0 획 속에 비밀 구멍 (파인 글자 그림자에 묻힌다) : 바로 밑이 CDS.  도는 중에 폰 플래시 = 치트
      translate([CX - CHEAT_DX, SENSE_Y, UH + 2.2]) linear_extrude(1)
        text("100", size = 8, halign = "center", valign = "center", font = "Liberation Sans:style=Bold");
      translate([CX, SENSE_Y, UH - 13]) cylinder(d = 1.6, h = 20, $fn = 24);   // 획 속에 숨는 굵기
    }
  }
}

// =====================================================================
// 4. 배출기 (서보 + 회전 원판)
// =====================================================================
FR = [CX - 58, CY - 58];     // 배출기 틀 앞왼쪽 모서리
FS = 116;                    // 틀 한 변
ALIGN = [[6, 6], [FS - 6, 6], [6, FS - 6], [FS - 6, FS - 6]];
WIRE_HOLES = [[-44, -44], [44, -44], [-44, 44], [44, 44]];   // 배출기 틀 · 스페이서 · 동전통 판 네 모서리 선 구멍 (원판 밖, 틀 안 선반 창 위)
WIRE_D = 12;
module wire_holes(z, h) { for (w = WIRE_HOLES) translate([CX + w[0], CY + w[1], z]) cylinder(d = WIRE_D, h = h); }
EAR_X = [CX + SG90_SHAFT_OFF - SG90_EAR_PITCH / 2, CX + SG90_SHAFT_OFF + SG90_EAR_PITCH / 2];
EAR_Z = DISC_Z - SG90_EAR_TO_HORN;   // 서보 귀 아랫면 높이 = 받침판 윗면

module exit_slot(h) {        // 배출 구멍 : 앞쪽(270도) ±15도 긴 구멍
  for (a = [255 : 3 : 282]) hull() {
    translate([CX + R_POCKET * cos(a), CY + R_POCKET * sin(a), 0]) cylinder(d = POCKET_D + 0.4, h = h);
    translate([CX + R_POCKET * cos(a + 3), CY + R_POCKET * sin(a + 3), 0]) cylinder(d = POCKET_D + 0.4, h = h);
  }
}

module disp_frame() {
  difference() {
    union() {
      translate([FR[0], FR[1], TOP_Z - 4]) cube([FS, FS, 4]);              // 윗판
      translate([FR[0], FR[1], 0]) cube([3, FS, TOP_Z]);                     // 왼벽
      translate([FR[0] + FS - 3, FR[1], 0]) cube([3, FS, TOP_Z]);            // 오른벽
      translate([FR[0], FR[1] + FS - 3, 0]) cube([FS, 3, TOP_Z]);            // 뒷벽
      translate([FR[0], FR[1], TOP_Z - 10]) cube([FS, 3, 10]);               // 앞 보강
      // 서보 받침판(servo_mount) 을 올리는 기둥 2개 (좌우 벽에 붙음)
      for (x = [FR[0] + 3 - 0.01, FR[0] + FS - 9]) translate([x, CY - 14, 0]) cube([6.01, 28, EAR_Z - 3]);
    }
    translate([CX, CY, TOP_Z - 5]) cylinder(d = 44, h = 6);                 // 혼 도는 자리
    translate([0, 0, TOP_Z - 5]) exit_slot(6);                              // 배출 구멍
    for (a = ALIGN) translate([FR[0] + a[0], FR[1] + a[1], TOP_Z - 6]) cylinder(d = 3.2, h = 7);
    wire_holes(TOP_Z - 11, 12);                                             // 선 구멍
    // 살 빼기 창 : 좌 · 우벽은 서보 기둥 앞뒤로 2개씩, 뒷벽은 2개.  아래 6 · 위 12 mm 띠는 남긴다
    for (x = [FR[0] - 1, FR[0] + FS - 4]) for (yy = [[FR[1] + 8, CY - 16], [CY + 16, FR[1] + FS - 8]])
      translate([x, yy[0], 6]) rotate([90, 0, 90]) hexwin(yy[1] - yy[0], TOP_Z - 18 - 6, 5);
    for (xx = [[FR[0] + 8, CX - 4], [CX + 4, FR[0] + FS - 8]])
      translate([xx[0], FR[1] + FS + 1, 6]) rotate([90, 0, 0]) hexwin(xx[1] - xx[0], TOP_Z - 18 - 6, 5);
  }
}

// 서보 받침판 : 몸통은 구멍으로 내려가고 귀가 판 위에 얹혀 나사 2개로 고정
module servo_mount() {
  difference() {
    translate([FR[0] + 3.2, CY - 14, EAR_Z - 3]) cube([FS - 6.4, 28, 3]);
    translate([CX + SG90_SHAFT_OFF - (SG90_BODY[0] + 1) / 2, CY - (SG90_BODY[1] + 0.8) / 2, EAR_Z - 4])
      cube([SG90_BODY[0] + 1, SG90_BODY[1] + 0.8, 5]);
    for (x = EAR_X) translate([x, CY, EAR_Z - 4]) cylinder(d = 1.8, h = 5);
  }
}

module disp_spacer() {
  difference() {
    translate([FR[0], FR[1], TOP_Z]) cube([FS, FS, SPACER_H]);
    translate([CX, CY, TOP_Z - 1]) cylinder(d = DISC_D + 2, h = SPACER_H + 2);
    for (a = ALIGN) translate([FR[0] + a[0], FR[1] + a[1], TOP_Z - 1]) cylinder(d = 3.2, h = 9);
    wire_holes(TOP_Z - 1, SPACER_H + 2);
  }
}

module disc() {
  translate([0, 0, DISC_Z]) difference() {
    translate([CX, CY, 0]) cylinder(d = DISC_D, h = DT, $fn = 128);
    // 동전 구멍 : 서보 HOME(0도) 에서 동전통(뒤, 90도) 아래
    translate([CX, CY + R_POCKET, -1]) cylinder(d = POCKET_D, h = DT + 2);
    translate([CX, CY + R_POCKET, DT - 0.4]) cylinder(d1 = POCKET_D, d2 = POCKET_D + 1.2, h = 0.41);
    translate([CX, CY, -1]) cylinder(d = 6, h = DT + 2);                     // 혼 나사 드라이버 구멍
    translate([CX, CY - R_POCKET + 2, DT - 0.6]) linear_extrude(1)           // 방향 표시
      text("HOME", size = 5, halign = "center", font = "Liberation Sans:style=Bold");
  }
}

module hopper() {
  difference() {
    union() {
      translate([FR[0], FR[1], HOP_Z]) cube([FS, FS, 3]);
      translate([CX, CY + R_POCKET, HOP_Z]) cylinder(d = TUBE_ID + 4, h = 3 + TUBE_H);
      translate([CX, CY + R_POCKET, HOP_Z + 3 + TUBE_H]) cylinder(d1 = TUBE_ID + 4, d2 = 46, h = FUNNEL_H);
    }
    translate([CX, CY + R_POCKET, HOP_Z - 1]) cylinder(d = TUBE_ID, h = 3 + TUBE_H + 1.01);
    translate([CX, CY + R_POCKET, HOP_Z + 3 + TUBE_H]) cylinder(d1 = TUBE_ID, d2 = 42, h = FUNNEL_H + 0.01);
    translate([CX, CY, HOP_Z - 1]) cylinder(d = 12, h = 5);                   // 혼 나사 구멍
    // 재고 확인 창 (동전통 옆으로 길게)
    translate([CX - 3, CY + R_POCKET - TUBE_ID / 2 - 3, HOP_Z + 8]) cube([6, 4, TUBE_H - 10]);
    for (a = ALIGN) translate([FR[0] + a[0], FR[1] + a[1], HOP_Z - 1]) cylinder(d = 3.2, h = 5);
    wire_holes(HOP_Z - 1, 5);
    // 살 빼기 : 테두리 8 · 가운데 십자 살 8 · 관 둘레 · 선 구멍 둘레 · 혼 구멍 둘레는 남긴다
    translate([0, 0, HOP_Z - 1]) linear_extrude(5) difference() {
      translate([FR[0] + 8, FR[1] + 8]) square([FS - 16, FS - 16]);
      translate([CX - 4, FR[1]]) square([8, FS]);
      translate([FR[0], CY - 4]) square([FS, 8]);
      translate([CX, CY + R_POCKET]) circle(d = TUBE_ID + 12);
      translate([CX, CY]) circle(d = 22);
      for (w = WIRE_HOLES) translate([CX + w[0], CY + w[1]]) circle(d = WIRE_D + 8);
      for (a = ALIGN) translate([FR[0] + a[0], FR[1] + a[1]]) circle(d = 12);
    }
  }
}

// 배출 경사로 + 받침 컵 (앞벽 배출구를 지나 밖으로 나온다)
module payout() {
  W = TRAY_W - 1; IN = W - 4;
  difference() {
    // 옆에서 본 모양 (yz) 을 x 로 W 만큼
    translate([CX - W / 2, 0, 0]) rotate([90, 0, 90]) linear_extrude(W)
      polygon([[-30, 0], [62, 0], [62, 50], [60 - (45 - 34) / tan(30), 50], [-12, pay_z(-12) + 16], [-30, 18], [-33, 18], [-33, 0]]);
    // 동전 길 (위가 열린 홈)
    translate([CX - IN / 2, 0, 0]) rotate([90, 0, 90]) linear_extrude(IN)
      polygon([[-30, 2.5], [-12, 2.5], [-12, pay_z(-12)], [63, pay_z(63)], [63, 80], [-30, 80]]);
  }
}


// ── 낙하 시험대 : 동전통(관 + 깔때기)만 따로 + 경사로 받침.  chute_base + chute_cover 를 받침 홈에 얹고
//    동전 20개를 굴려 통 안에 눕는지 본다.  관 앞뒤로 창이 있어 옆에서 보인다.  본체 출력 전 1시간짜리 시험
module drop_test() {
  TY = CY + R_POCKET;
  difference() {
    union() {
      translate([CX - 22, 64, HOP_Z]) cube([44, TY + 16 - 64, 3]);                       // 바닥판
      translate([CX, TY, HOP_Z]) cylinder(d = TUBE_ID + 4, h = 3 + TUBE_H);
      translate([CX, TY, HOP_Z + 3 + TUBE_H]) cylinder(d1 = TUBE_ID + 4, d2 = 46, h = FUNNEL_H);
      hull() for (y = [66, 92]) translate([CX - GW / 2 - 5, y, HOP_Z]) cube([GW + 10, 0.01, ramp_floor(y) - 4 + 6 - HOP_Z]);  // 받침
    }
    translate([CX, TY, HOP_Z + 2]) cylinder(d = TUBE_ID, h = 3 + TUBE_H);                  // 바닥 2 mm 남김
    translate([CX, TY, HOP_Z + 3 + TUBE_H]) cylinder(d1 = TUBE_ID, d2 = 42, h = FUNNEL_H + 0.01);
    for (sx = [-1, 1]) translate([CX + sx * (TUBE_ID / 2 + 1) - 4, TY - 4, HOP_Z + 4]) cube([8, 8, TUBE_H - 4]);  // 들여다보는 창
    hull() for (y = [65, 93]) translate([CX - GW / 2 - 3 - 0.2, y, ramp_floor(y) - 4]) cube([GW + 6 + 0.4, 0.01, 20]);  // 경사로 판 2장 끼우는 홈
  }
}

// =====================================================================
// 5. 동전 경사로 (판 2장 : 홈 판 + 덮개, 뚜껑 아래에 붙인다)
// =====================================================================
module chute_groove_2d() {
  union() {
    // 투입구 아래 + 별바퀴 위는 천장을 뚫어 둔다 (2026-11-26 실물 : 이빨이 동전을 5.5 들어 올리면 천장(바닥+27)에 끼었다)
    translate([SLOT_Y0, ramp_floor(SLOT_Y1) + 2]) square([CEIL_OPEN_Y - SLOT_Y0, UH - ramp_floor(SLOT_Y1)]);
    polygon([[SLOT_Y0, ramp_floor(SLOT_Y0)], [RAMP_END + 2, ramp_floor(RAMP_END + 2)],
             [RAMP_END + 2, ramp_floor(RAMP_END + 2) + COIN_D + 3], [SLOT_Y0, ramp_floor(SLOT_Y0) + COIN_D + 3]]);
  }
}
WHEEL_Z = ramp_floor(WHEEL_Y) + WHEEL_UP - WHEEL_R;
module chute_outline_2d() {
  polygon([[SLOT_Y0 - 6, UH], [RAMP_END, UH], [RAMP_END, ramp_floor(RAMP_END) - 4], [SLOT_Y0 - 6, ramp_floor(SLOT_Y0 - 6) - 4]]);
  translate([WHEEL_Y, WHEEL_Z]) circle(r = WHEEL_R + 4.5);      // 별바퀴 주머니 둘레 살
}
SENSE_Z = ramp_floor(SENSE_Y) + COIN_D / 2;

// 두 판을 붙여 뚜껑 아래 레일 사이에 끼우고 접착
module chute_base() {   // x : CX - GW/2 ~ CX + GW/2 + 3  (홈 + 벽 3)
  difference() {
    translate([CX - GW / 2, 0, 0]) rotate([90, 0, 90]) linear_extrude(GW + 3) chute_outline_2d();
    translate([CX - GW / 2 - 1, 0, 0]) rotate([90, 0, 90]) linear_extrude(GW + 1) {
      chute_groove_2d();
      translate([WHEEL_Y, WHEEL_Z]) circle(r = WHEEL_R + 0.8);  // 별바퀴 도는 자리
    }
    translate([CX, WHEEL_Y, WHEEL_Z]) rotate([0, 90, 0]) cylinder(d = 4.4, h = 10);  // N20 축 구멍
    // CDS : 홈 쪽에서 머리(지름 5, 두께 2) 를 넣고 다리만 밖으로
    translate([CX + GW / 2 - 0.01, SENSE_Y, SENSE_Z]) rotate([0, 90, 0]) cylinder(d = 5.5, h = 2.2);
    translate([CX, SENSE_Y, SENSE_Z]) rotate([0, 90, 0]) cylinder(d = 3.6, h = 10);
    translate([CX, SENSE_Y, UH - 13]) cylinder(d = 2, h = 20, $fn = 24);             // 치트 빛길
    // 넘김 끝 : 마지막 TIP_L mm 는 바닥을 옆(+x)으로 기울이고 그쪽 벽을 터서, 서서 굴러온 동전이
    //   옆으로 넘어지며 떨어진다 -> 동전통 깔때기에 눕혀서 들어간다 (세워진 채 통에 끼는 것 방지)
    hull() for (y = [RAMP_END - TIP_L, RAMP_END + 2]) {
      translate([CX + GW / 2 - 0.01, y, ramp_floor(y) - TIP_DROP - 0.5]) cube([4.5, 0.01, COIN_D + TIP_DROP + 6]);   // 벽 트기
      translate([0, y, 0]) rotate([90, 0, 0]) linear_extrude(0.01)                                                // 바닥 기울이기
        polygon([[CX - GW / 2 - 0.01, ramp_floor(y) + 0.01], [CX + GW / 2 + 0.01, ramp_floor(y) - TIP_DROP], [CX + GW / 2 + 0.01, ramp_floor(y) + 1]]);
    }
  }
}
module chute_cover() {  // x : CX - GW/2 - 3 ~ CX - GW/2
  difference() {
    translate([CX - GW / 2 - 3, 0, 0]) rotate([90, 0, 90]) linear_extrude(3) chute_outline_2d();
    translate([CX - 10, SENSE_Y, SENSE_Z]) rotate([0, 90, 0]) cylinder(d = 5.2, h = 10); // LED 구멍
    translate([CX - 10, WHEEL_Y, WHEEL_Z]) rotate([0, 90, 0]) cylinder(d = 3.6, h = 10); // 축 끝 구멍
  }
}

// ── 점퍼 캡 : 다리에 암 점퍼를 꽂고 이 홈에 눕힌 뒤 위를 절연테이프로 감는다 (납땜 없음) ──
// 경사로 조명 LED : 덮개 바깥면에 붙인다.  LED 머리 끝이 홈 벽과 같은 면에 오게 (동전 길을 안 막는다)
LED_BODY = 7.6;                              // 5mm LED 머리 끝 -> 테두리(플랜지) 까지
module lamp_cap() {
  x0 = CX - GW / 2 - 3;                      // 덮개 바깥면
  L0 = LED_BODY - 3;                         // 덮개 두께를 뺀 나머지 몸통 길이
  translate([x0, SENSE_Y, SENSE_Z]) rotate([0, 0, 180]) difference() {
    translate([0, -6, -6]) cube([L0 + 1.2 + 15, 12, 12]);
    translate([-1, 0, 0]) rotate([0, 90, 0]) cylinder(d = 5.3, h = L0 + 1.01);      // 몸통
    translate([L0, -3.25, -3.1]) cube([1.3, 6.5, 10]);                               // 테두리 (위가 열림)
    translate([L0 + 1.2, -2.9, -1.4]) cube([16, 5.8, 10]);                           // 암 점퍼 2개 + 선
  }
}
// CDS : 홈 판 바깥면에 붙인다.  다리 2개만 들어온다
module cds_cap() {
  x0 = CX + GW / 2 + 3;                      // 홈 판 바깥면
  translate([x0, SENSE_Y, SENSE_Z]) difference() {
    translate([0, -6, -6]) cube([17, 12, 12]);
    translate([-1, -2, -1.4]) cube([3, 4, 10]);                                      // 다리
    translate([1.5, -2.9, -1.4]) cube([16, 5.8, 10]);                                // 암 점퍼 2개 + 선
  }
}

// ── 동전 투입 : N20 + 별바퀴 (14주차 확정 전 자리) ──
// 이빨 하나가 늘 경사로 바닥 위로 나와 있어 동전을 붙잡고, 모터가 돌면 한 개씩 넘겨 보낸다.
// 모터 없이 쓸 땐 별바퀴 대신 wheel_plug 를 끼우면 v1 처럼 그냥 굴러 들어간다.
// N20 축 = 지름 3, D컷 면까지 2.5.  구멍 지름 3.2, 평면은 중심에서 flat mm (1.05 → 면까지 2.65, 틈 0.15)
// 헐거우면 wheel_test 의 1번(0.95), 빡빡하면 3번(1.15) 값으로 바꿔서 다시 뽑는다.
WHEEL_T = 2.0;                    // 바퀴 두께 (홈 3.0 안에서 양쪽 0.5 틈)
module star_wheel_2d(flat = 1.05) {
  difference() {
    union() {
      circle(r = 5.5);
      for (a = [0 : 90 : 270]) rotate(a + 45) polygon([[-2.6, 0], [2.6, 0], [1.6, WHEEL_R], [-1.6, WHEEL_R]]);
    }
    intersection() { circle(d = 3.2); translate([-2, -flat]) square([4, 4]); } // D축 구멍
  }
}
module star_wheel(flat = 1.05) {
  translate([CX, WHEEL_Y, WHEEL_Z]) rotate([0, 90, 0]) translate([0, 0, -WHEEL_T / 2])
    linear_extrude(WHEEL_T) star_wheel_2d(flat);
}
module wheel_test() {   // 축 맞춤 시험 : 평면 0.95 / 1.05 / 1.15.  이빨에 파인 점 개수 = 번호 (맞는 걸 그대로 써도 된다)
  fl = [0.95, 1.05, 1.15];
  for (i = [0 : 2]) translate([i * 24, 0, 0]) difference() {
    linear_extrude(WHEEL_T) star_wheel_2d(fl[i]);
    for (k = [0 : i]) rotate(45 + k * 90) translate([0, 7.5, WHEEL_T - 0.6]) cylinder(d = 1.6, h = 1, $fn = 16);
  }
}
module wheel_plug() {        // 바퀴 자리 메우기 : 윗면 = 경사로 바닥.  축 구멍에 M3 나사나 필라멘트로 고정
  translate([CX, 0, 0]) rotate([90, 0, 90]) translate([0, 0, -1.2]) difference() {
    linear_extrude(2.4) intersection() {
      translate([WHEEL_Y, WHEEL_Z]) circle(r = WHEEL_R + 0.5);
      polygon([[WHEEL_Y - 20, ramp_floor(WHEEL_Y - 20)], [WHEEL_Y + 20, ramp_floor(WHEEL_Y + 20)], [WHEEL_Y + 20, 0], [WHEEL_Y - 20, 0]]);
    }
    translate([WHEEL_Y, WHEEL_Z, -1]) cylinder(d = 3.2, h = 5);
  }
}
// N20 받침 : 홈 판 바깥면에 붙이는 사각 통.  모터를 뒤에서 밀어 넣고 축을 별바퀴에 꽂는다
module intake_mount() {
  x0 = CX + GW / 2 + 3;
  translate([x0, WHEEL_Y, WHEEL_Z]) difference() {
    translate([0, -N20[0] / 2 - 1.6, -N20[1] / 2 - 1.6]) cube([N20[2] - 4, N20[0] + 3.2, N20[1] + 3.2]);
    translate([-1, -N20[0] / 2, -N20[1] / 2]) cube([N20[2] + 2, N20[0], N20[1]]);
  }
}

// =====================================================================
// 6. 작은 부품 : START 플런저, 재고 LED 렌즈, 링 디퓨저
// =====================================================================
PL_GAP = 4;                                  // 캡이 데크 위로 떠 있는 높이 (빵판·스위치 높이 오차 흡수)
PL_LEN = LH + PL_GAP - (BB_TOP + SW_H);      // 스위치 꼭대기 -> 캡 밑면
// 캡을 누르면 막대가 빵판 위 SW1 을 직접 누른다.  스프링 없이 자기 무게로 스위치에 얹혀 있다
module start_plunger() {
  translate([colx(SW_COL), YT, BB_TOP + SW_H]) {
    cylinder(d = PL_D, h = PL_LEN + 0.01);
    translate([0, 0, PL_LEN]) cylinder(d = 18, h = 4);
    translate([0, 0, PL_LEN + 4]) cylinder(d1 = 18, d2 = 15, h = 2);
  }
}
// 방향 플런저 (4개 같은 모양.  어느 방향인지는 데크에 새긴 화살표로)
module arrow_plunger(k = ARROW_COLS[0]) {
  translate([colx(k), YT, BB_TOP + SW_H]) {
    cylinder(d = AR_D, h = PL_LEN + 0.01);
    translate([0, 0, PL_LEN]) cylinder(d = 11, h = 3);
    translate([0, 0, PL_LEN + 3]) cylinder(d1 = 11, d2 = 9, h = 1.5);
  }
}
module ring_diffuser() {   // 흰색 PLA 로 출력
  translate([COL_X, -T, RING_Z]) rotate([90, 0, 0]) difference() {
    union() {
      cylinder(d = RING_OD + 7, h = 1.0);                    // 바깥 테 (앞)
      translate([0, 0, -T]) cylinder(d = RING_OD + 0.8, h = T); // 벽 속에 끼움
    }
    translate([0, 0, -T - 1]) cylinder(d = RING_OD - 9, h = T + 1);
  }
}

// =====================================================================
// 조립 / 부품 선택
// =====================================================================
module assembly() {
  color("white") base_plate();
  color("lightgray") lower_bay_full();
  color("gray") back_panel();
  if (!INSIDE) color("orange") upper_body();
  if (!INSIDE) color("darkorange") lid();
  upper() {
    color("steelblue") disp_frame();
    color("navy") servo_mount();
    color("lightblue") disp_spacer();
    color("gold") disc();
    color("skyblue") hopper();
    color("tomato") payout();
    color("seagreen") chute_base();
    color("lightgreen") chute_cover();
    color("white") ring_diffuser();
    color("gold") lamp_cap();
    color("gold") cds_cap();
    color("purple") intake_mount();
    color("black") star_wheel();
  }
  color("red") start_plunger();
  for (k = ARROW_COLS) color("dodgerblue") arrow_plunger(k);
  for (k = LED_COLS) color("lime") translate([colx(k), YT, LH - 0.5]) {                    // 재고 LED (모형)
    translate([0, 0, -2.5]) cylinder(d = LED_D, h = 6); translate([0, 0, 3.5]) sphere(d = LED_D); translate([0, 0, -3.5]) cylinder(d = 5.8, h = 1); }
  // 실물 모형 (출력 안 함) : 빼꼼 나오는 센서들
  color("#222") translate([colx(BZ_COL), YT, LH + BZ_OUT - BZ_H]) cylinder(d = BZ_D, h = BZ_H);             // 부저
  upper() {
    color("white") translate([COL_X - DHT_BODY[0] / 2, -T - (DHT_BODY[2] - T), DHT_BZ - DHT_BODY[1] / 2])
      cube([DHT_BODY[0], DHT_BODY[2], DHT_BODY[1]]);                                                     // DHT22 몸통
    for (dx = [-SONAR_DX, SONAR_DX]) color("silver") translate([COL_X + dx, -T - 9.6, SONAR_Z]) rotate([-90, 0, 0])
      cylinder(d = SONAR_D, h = 12);                                                                      // 초음파 눈
    for (a = [90, 0, 270, 180]) color(a == 90 ? "red" : "#ddd") translate([COL_X + DIR_R * cos(a), -T - 5.6, RING_Z + DIR_R * sin(a)])
      rotate([-90, 0, 0]) { translate([0, 0, 2.5]) cylinder(d = LED_D, h = 6); sphere(d = LED_D); translate([0, 0, 7.4]) cylinder(d = 5.8, h = 1); } // 방향 LED (위 = 켜짐 예시)
  }
}

// 출력 방향 (export.sh 가 바닥 z=0, 가운데로 옮긴다)
if (PART == "assembly")      assembly();
if (PART == "base_plate")    base_plate();
if (PART == "lower_bay")     rotate([180, 0, 0]) lower_bay_full();          // 선반이 바닥
if (PART == "back_panel")    rotate([-90, 0, 0]) back_panel();              // 눕혀서
if (PART == "upper_body")    upper_body();
if (PART == "lid")           rotate([180, 0, 0]) lid();                     // 턱이 위
if (PART == "disp_frame")    rotate([180, 0, 0]) disp_frame();              // 윗판이 바닥
if (PART == "servo_mount")   servo_mount();
if (PART == "disp_spacer")   disp_spacer();
if (PART == "disc")          disc();
if (PART == "hopper")        hopper();
if (PART == "payout")        payout();                                      // 그대로 (경사면이 위)
if (PART == "drop_test")     drop_test();
if (PART == "chute_base")    rotate([0, 90, 0]) chute_base();               // 홈이 위
if (PART == "chute_cover")   rotate([0, 90, 0]) chute_cover();
if (PART == "start_plunger") rotate([180, 0, 0]) start_plunger();          // 캡이 바닥
if (PART == "arrow_plunger") rotate([180, 0, 0]) arrow_plunger();          // 4개 출력
if (PART == "lamp_cap")      rotate([0, 90, 0]) lamp_cap();                // 붙이는 면이 바닥
if (PART == "cds_cap")       rotate([0, -90, 0]) cds_cap();
if (PART == "intake_mount")  rotate([0, -90, 0]) intake_mount();
// ── 프린트 핀 세트 (2026-11-24 : 나사 · 꼬치 안 사도 되게).  전부 세워서 출력, 순간접착 한 방울로 고정
//    A : 위층 <-> 아래층 맞춤 핀  d2.8 x 16  (구멍 3.2)          4 + 여분 2
//    B : 배출기 틀 · 스페이서 · 동전통 맞춤 핀  d2.8 x 10         4 + 여분 2
//    C : UNO · 뒷판 고정 핀  머리 d6 x 1.5 + 몸 d2.2 x 7 (구멍 2.5)  8 + 여분 2
module pin_set() {
  for (i = [0:5]) translate([i * 7, 0, 0]) cylinder(d = 2.8, h = 16, $fn = 24);
  for (i = [0:5]) translate([i * 7, 8, 0]) cylinder(d = 2.8, h = 10, $fn = 24);
  for (i = [0:9]) translate([(i % 5) * 9, 17 + floor(i / 5) * 9, 0]) {
    cylinder(d = 6, h = 1.5, $fn = 32);
    cylinder(d = 2.2, h = 8.5, $fn = 20);
  }
}
// ── 모형 동전 5개 (100원 크기, 시연용).  두께 1.6 = 원판 두께와 같아 한 칸에 하나만 들어간다.  밑면 0.3 모따기 (첫 층 퍼짐 방지)
module coin_set() {
  for (i = [0:4]) translate([(i % 3) * 27, floor(i / 3) * 27, 0]) {
    cylinder(d1 = COIN_D - 0.6, d2 = COIN_D, h = 0.3, $fn = 96);
    translate([0, 0, 0.3]) cylinder(d = COIN_D, h = 1.3, $fn = 96);
  }
}
if (PART == "coins")         coin_set();
if (PART == "pins")          pin_set();
if (PART == "star_wheel")    linear_extrude(WHEEL_T) star_wheel_2d();
if (PART == "wheel_test")    wheel_test();
if (PART == "wheel_plug")    rotate([0, 90, 0]) wheel_plug();
if (PART == "ring_diffuser") rotate([90, 0, 0]) ring_diffuser();           // 앞면이 바닥

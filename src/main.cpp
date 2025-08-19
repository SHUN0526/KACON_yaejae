#include <Arduino.h>
#include <LiquidCrystal.h>

// LCD (RS,E,D4,D5,D6,D7)
LiquidCrystal lcd(PE0, PE1, PD7, PD4, PD3, PC11);

//  핀 매핑
#define ENC_A_PIN      PA8   // 인코더 A
#define ENC_B_PIN      PC9   // 인코더 B
#define ENC_BUTTON_PIN PE2   // 인코더 SW(눌림=LOW)
#define START_BUTTON_PIN PE3 // 시작 버튼(NO→핀, COM→GND)
#define END_BUTTON_PIN   PE4 // 종료 버튼(NO→핀, COM→GND)

// 상태/값
int value01 = 0;              // 0~100
bool running = false;
String state = "IDLE";

// 디바운스 공통
const uint16_t DEBOUNCE_MS = 20; // 버튼 눌림 감지 시, 20ms 동안 추가 입력 무시
bool lastStart = true;  uint32_t tStart = 0; // 시작 버튼 ... 눌림버튼 = true; 눌린시간
bool lastEnd   = true;  uint32_t tEnd   = 0; // 종료 버튼
bool lastEncSw = true;  uint32_t tEnc   = 0; // 인코더 스위치 

static inline int clamp01(int x){ if(x<0) return 0; if(x>100) return 100; return x; } // 0~100 범위로 제한

// 인코더(폴링): A 상승엣지에서 B로 방향 판정
int readEncoderStep() {
  static uint8_t lastA = HIGH;
  static uint32_t guardUs = 0;
  uint8_t a = digitalRead(ENC_A_PIN);
  int step = 0;
  if (lastA==LOW && a==HIGH) {
    uint32_t now = micros();
    if (now - guardUs > 500) {            // 간단 가드
      guardUs = now;
      step = (digitalRead(ENC_B_PIN)==LOW) ? +1 : -1; // 반대면 +/− 바꾸기
    }
  }
  lastA = a;
  return step;
}

// 하강엣지(눌림) 검출
bool fell(bool cur, bool &last, uint32_t &ts){ // cur: 현재 상태, last: 이전 상태, ts: 타임스탬프
  if (cur != last) { // 상태 변화 시
    last = cur; ts = millis(); // 타임스탬프 갱신
  } 
  else if (!cur && (millis() - ts >= DEBOUNCE_MS)) {  // !cur: low : 눌림 && 디바운스 시간 지남
    ts = millis() + 300; return true; // 300ms 후에 다시 눌림 감지
  }
  return false;
}

void printLCD(){
  lcd.setCursor(0,0);
  lcd.print(running ? "RUN " : "STOP"); // running = true : RUN else STOP
  if(running)
  {
  lcd.print(" V="); // 현재 값 표시
  if (value01<100) lcd.print(' '); // 
  if (value01<10)  lcd.print(' ');
  lcd.print(value01);
  lcd.print("  ");
  } 
  lcd.setCursor(0,1);
  lcd.print(state);
  int len = state.length();
  while (len++ < 16) lcd.print(' ');
}

void setup(){
  Serial.begin(115200);
  lcd.begin(16,2); lcd.clear();

  pinMode(ENC_A_PIN,      INPUT_PULLUP);
  pinMode(ENC_B_PIN,      INPUT_PULLUP);
  pinMode(ENC_BUTTON_PIN, INPUT_PULLUP);
  pinMode(START_BUTTON_PIN, INPUT_PULLUP);
  pinMode(END_BUTTON_PIN,   INPUT_PULLUP);

  printLCD();
}

void loop(){
  // 인코더 회전 → 값 변경
  if (running) {
  int d = readEncoderStep();
  if (d){
    value01 = clamp01(value01 + d);
    state = (d>0) ? "CW" : "CCW";
    printLCD();
  }
    // 인코더 클릭 → 0으로 리셋
    if (fell(digitalRead(ENC_BUTTON_PIN), lastEncSw, tEnc)){
      value01 = 0;
      state = "ENCODER_PRESSED";
      printLCD();
    }
  }

  // 시작/종료 버튼
  if (fell(digitalRead(START_BUTTON_PIN), lastStart, tStart)){
    running = true;  state = "START_BUTTON_PRESSED"; printLCD();
  }
  if (fell(digitalRead(END_BUTTON_PIN), lastEnd, tEnd)){
    running = false; state = "END_BUTTON_PRESSED";   printLCD();
  }

  delay(2);
}

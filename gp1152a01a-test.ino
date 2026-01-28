// Futaba GP1152A01A 240x36 VFD 最小点灯テスト（8080 8bitパラレル）
// 配線は表に従うこと。外部5V 2A以上を推奨。
/*
VFD GP1152A01A 20-pin FFC   →   Arduino UNO/Nano

 20 : D0  --------------------→  D2
 19 : D1  --------------------→  D3
 18 : D2  --------------------→  D4
 17 : D3  --------------------→  D5
 16 : D4  --------------------→  D6
 15 : D5  --------------------→  D7
 14 : D6  --------------------→  D8
 13 : D7  --------------------→  D9

 12 : GND --------------------→  GND

 11 : INT --------------------→  (未接続でOK)
 10 : WR  --------------------→  D10
  9 : RD  --------------------→  D11（常時HIGH固定でも可）
  8 : CS  --------------------→  D12
  7 : C/D --------------------→  D13（H=Command / L=Data）

 6 : +5V ---------------------→  外部5V（1A以上）
 5 : +5V ---------------------→  外部5V
 4 : +5V ---------------------→  外部5V

 3 : GND ---------------------→  GND
 2 : GND ---------------------→  GND
 1 : NC
*/

#define FRAME_SIZE 1200
uint8_t frameBuf[FRAME_SIZE];

/*
PIN mapping (固定)
 D2..D7 → PD2..PD7 : Data bit 0..5
 D8     → PB0      : Data bit 6
 D9     → PB1      : Data bit 7

 D10(PB2) → WR
 D11(PB3) → RD (HIGH固定)
 D12(PB4) → CS
 D13(PB5) → CD
*/

// --------------------------------------------
// 高速バス書き込み（UARTを壊さず）
// --------------------------------------------
inline void writeBus(uint8_t v)
{
    // -------- PORTD (PD2..PD7) 書き込み --------
    // PD0,1 を保持したまま、上位6bitだけ書き換える
    uint8_t pd = PORTD & 0b00000011;       // 下位2bit = UART保護
    pd |= (v << 2) & 0b11111100;           // PD2..7 にセット
    PORTD = pd;

    // -------- PORTB (PB0,PB1) 書き込み --------
    uint8_t pb = PORTB & 0b11111100;       // PB2〜PB5は保持
    pb |= (v >> 6) & 0b00000011;           // PB0,PB1 = Data bit6,7
    PORTB = pb;
}

// WR パルス（最速）
inline void WR_Pulse()
{
    PORTB &= ~(1 << PB2);  // WR LOW
    __asm__("nop\nnop\nnop\n"); // パルス幅調整（必要なら）
    PORTB |=  (1 << PB2);  // WR HIGH
}

// --------------------------------------------
// Command / Data write
// --------------------------------------------
inline void writeCmd(uint8_t c)
{
    PORTB |=  (1 << PB5);   // CD = HIGH (Command)
    PORTB &= ~(1 << PB4);   // CS = LOW

    writeBus(c);
    WR_Pulse();

    PORTB |=  (1 << PB4);   // CS = HIGH
}

inline void writeData(uint8_t d)
{
    PORTB &= ~(1 << PB5);   // CD = LOW (Data)
    PORTB &= ~(1 << PB4);   // CS = LOW

    writeBus(d);
    WR_Pulse();

    PORTB |=  (1 << PB4);   // CS = HIGH
}

void putPixel(int x, int y, bool on) {
  if (x < 0 || x >= 240 || y < 0 || y >= 36) return;

  uint8_t block = y / 8;  // 0..4
  uint8_t bit = y % 8;    // 0..7

  // ★ 決定版アドレス式 ★
  uint16_t addr = (x * 8) + block;

  // ビット位置（上がbit7? 下がbit0?）
  // これは実機で判明済み → 上がbit7
  uint8_t mask = 1 << (7 - bit);

  // 今回は書きつぶし
  uint8_t v = on ? mask : 0;

  writeCmd(0x0E);
  writeData(addr & 0xFF);
  writeCmd(0x0F);
  writeData(addr >> 8);

  writeCmd(0x08);
  writeData(v);
}


void fillScreen(uint8_t val) {
  for (int x = 0; x < 240; x++) {
    for (int y = 0; y < 36; y++) {

      uint16_t addr = x * 36 + y;

      writeCmd(0x0E);
      writeData(addr & 0xFF);
      writeCmd(0x0F);
      writeData(addr >> 8);

      writeCmd(0x08);
      writeData(val);
    }
  }
}

// --------------------------------------------
// VFDフレーム書き込み（高速版）
// --------------------------------------------
void drawFrame1200(const uint8_t *buf)
{
    for (int x = 0; x < 240; x++)
    {
        int base = x * 5; // buf側のインデックス

        for (int block = 0; block < 5; block++)
        {
            uint16_t addr = (x * 8) + block; // ★ 正しいVRAMアドレス

            // アドレスセット
            writeCmd(0x0E); writeData(addr & 0xFF);
            writeCmd(0x0F); writeData(addr >> 8);

            // データ書き込み
            writeCmd(0x08);
            writeData(buf[base + block]);
        }
    }
}

// ======================================================================
// SETUP
// ======================================================================
void setup()
{
    // D2..D7 = PD2..PD7
    DDRD |= 0b11111100;  // PD2-PD7 出力

    // PB0=bit6, PB1=bit7, PB2=WR, PB3=RD, PB4=CS, PB5=CD
    DDRB |= 0b00111111;

    // 初期状態
    PORTB |= (1<<PB2); // WR=HIGH
    PORTB |= (1<<PB3); // RD=HIGH
    PORTB |= (1<<PB4); // CS=HIGH
    PORTB |= (1<<PB5); // CD=HIGH

    delay(50);

    // 初期化シーケンス（必須）
    writeCmd(0x14); writeData(0x80);
    writeCmd(0x13); writeData(0xFF);
    writeCmd(0x01);

  fillScreen(0xff);
  fillScreen(0x00);
  putPixel(0, 0, true);
  putPixel(239, 0, true);
  putPixel(0, 35, true);
  putPixel(239, 35, true);

    Serial.begin(115200);
}

// ======================================================================
// LOOP：フレーム受信
// ======================================================================
void loop()
{
    static uint16_t pos = 0;
    static bool receiving = false;

    while (Serial.available())
    {
        uint8_t b = Serial.read();

        if (!receiving)
        {
            if (b == 0xAA)   // フレーム開始バイト
            {
                receiving = true;
                pos = 0;
            }
        }
        else
        {
            frameBuf[pos++] = b;

            if (pos >= FRAME_SIZE)
            {
                receiving = false;
                drawFrame1200(frameBuf); // ★ 高速描画
            }
        }
    }
}

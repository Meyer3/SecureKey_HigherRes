// =============================================================
//  screen_boot.ino  —  Power-on splash (animated)
//
//  Shown ONCE from setup() at power-on / restart only:
//    1. black     — the panel sits completely black for a beat
//    2. fade in   — the lock artwork (screen_lock.ino) fades in
//    3. booting   — three dots cycle where the hint will appear
//  The lock screen then takes over in place; there is no fade-out.
//
//  The fade uses the panel BRIGHTNESS (hardware, smooth).
// =============================================================

void drawLockArt(uint8_t glowLevel);

// 1+2: hold completely black for a beat, then fade the artwork in slowly.
void bootRevealIn() {
  const int target = settings.brightness;
  out->Display_Brightness(0);
  drawLockArt(60);               // paint while dark (invisible yet)
  flushScreen();
  delay(350);                    // completely-black beat
  const int STEPS = 44;
  for (int i = 0; i <= STEPS; i++) {
    out->Display_Brightness((uint8_t)(target * i / STEPS));
    delay(22);                   // ~1 s — slow & gentle "dheeme dheeme"
  }
  out->Display_Brightness((uint8_t)target);
}

// 3: "booting" dots, cycling for durMs. Only their strip is redrawn.
void bootDots(uint32_t durMs) {
  const int16_t cx  = LCD_WIDTH / 2;
  const int16_t dy  = 396;                       // on the "tap to unlock" line
  const int16_t r   = 5, gap = 24;
  uint32_t start = millis();
  int frame = 0;
  while (millis() - start < durMs) {
    gfx->fillRect(cx - 3*gap, dy - r - 3, 6*gap, 2*r + 6, C_BLACK);
    int active = (frame / 5) % 3;
    for (int d = 0; d < 3; d++) {
      int16_t dxp = cx + (d - 1) * gap;
      gfx->fillCircle(dxp, dy, r, (d == active) ? 0x4D1F : C_GRAY_3);
    }
    flushScreen();
    delay(70);
    frame++;
  }
}

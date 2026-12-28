// =============================================================
//  screen_lock.ino  —  Branded lock screen (no clock)
//
//  The watch faces / date / time were removed by request. The lock
//  screen is now a simple branded splash: a padlock, the SecureKey
//  wordmark, and a "tap to unlock" pulse. One tap opens the PIN pad.
// =============================================================

// One-tap to unlock — skip the swipe gesture.
void onTapLock(int16_t /*tx*/, int16_t /*ty*/) {
  pushNav(SCR_PIN);
}

// ── Lock artwork ─────────────────────────────────────────────
//  Follows the "Lock" render in docs/img/showcase.svg (scaled 1.76x to
//  the panel). Shared by the lock screen and the power-on splash, so the
//  splash turns into the lock screen without a visible cut.
#define LOCK_CX      (LCD_WIDTH / 2)
#define LOCK_CY      201
#define LOCK_BLUE    0x4D1F     // #4DA3FF
#define LOCK_BADGE   0x10A3     // #14171C
#define LOCK_HINT_Y  389        // "tap to unlock" / boot dots

void drawLockArt(uint8_t glowLevel) {
  const int16_t cx = LOCK_CX, cy = LOCK_CY;
  gfx->fillScreen(C_BLACK);

  gfx->fillCircle(45, 42, 5, LOCK_BLUE);
  textAt(63, 35, "SecureKey", 2, C_GRAY_4);

  // Badge: soft halo, dark disc, blue ring
  glowCircle(cx, cy, 112, 72, lerp565(C_BLACK, LOCK_BLUE, glowLevel));
  gfx->fillCircle(cx, cy, 74, LOCK_BADGE);
  gfx->ring(cx, cy, 75, 3.5f, LOCK_BLUE);

  // Padlock
  drawShackle(cx, cy - 23, 24.5f, 8.8f, 18, C_WHITE);
  gfx->fillRoundRect(cx - 31, cy - 9, 63, 48, 9, C_WHITE);
  gfx->fillCircle(cx, cy + 10, 6, LOCK_BADGE);
  gfx->fillRoundRect(cx - 3, cy + 10, 7, 17, 1, LOCK_BADGE);

  textCenter(328, "SecureKey", 4, C_WHITE);
}

void drawLock() {
  // Gentle breathing of the halo and the hint, in step with the repaint
  static const uint8_t LEVEL[4] = { 0, 1, 2, 1 };
  uint8_t ph = LEVEL[(millis() / 600) % 4];
  drawLockArt(60 + ph * 20);

  // Bluetooth state, only while Bluetooth is on
  if (settings.bleEnabled)
    drawBleIcon(LCD_WIDTH - 58, 32, btConnected ? C_WHITE : C_BLUE);

  textCenter(LOCK_HINT_Y, "tap to unlock", 2, lerp565(0x6BB0, C_WHITE, ph * 40));
  flushScreen();
}

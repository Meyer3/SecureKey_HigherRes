// =============================================================
//  gfx_lib.ino  —  Shared drawing helpers  (monochrome)
// =============================================================

// ── Colour engine ────────────────────────────────────────────
//  lerp565: blend two RGB565 colours, t = 0..255 (0 → a, 255 → b).
uint16_t lerp565(uint16_t a, uint16_t b, uint8_t t) {
  int16_t ar = (a >> 11) & 0x1F, ag = (a >> 5) & 0x3F, ab = a & 0x1F;
  int16_t br = (b >> 11) & 0x1F, bg = (b >> 5) & 0x3F, bb = b & 0x1F;
  uint16_t r = ar + ((br - ar) * t) / 255;
  uint16_t g = ag + ((bg - ag) * t) / 255;
  uint16_t bl = ab + ((bb - ab) * t) / 255;
  return (r << 11) | (g << 5) | bl;
}

//  Radial glow: smooth gradient fading from black (outer) to `col`
//  (inner).  On the pure-black AMOLED this reads as a light halo.
void glowCircle(int16_t cx, int16_t cy, int16_t rOuter, int16_t rInner,
                uint16_t col) {
  gfx->glow(cx, cy, rOuter, rInner, col);
}

//  Curated avatar palette — vivid but balanced on black (RGB565).
static const uint16_t AV_COLS[6] = {
  0x4D9F,   // sky blue
  0x2DD5,   // teal
  0x9ADE,   // purple
  0xF4E5,   // orange
  0x362B,   // green
  0xF2CD,   // coral
};
uint16_t avatarColor(char letter) {
  return AV_COLS[(uint8_t)toupper(letter) % 6];
}

// ── Text helpers ─────────────────────────────────────────────
void textAt(int16_t x, int16_t y, const char *s,
            uint8_t sz, uint16_t col) {
  gfx->setTextSize(sz); gfx->setTextColor(col);
  gfx->setCursor(x, y); gfx->print(s);
}

void textCenter(int16_t y, const char *s, uint8_t sz,
                uint16_t col, int16_t cx) {
  int16_t x1, y1; uint16_t w, h;
  gfx->setTextSize(sz); gfx->setTextColor(col);
  gfx->getTextBounds(s, 0, 0, &x1, &y1, &w, &h);
  gfx->setCursor(cx - (int16_t)w / 2, y);
  gfx->print(s);
}

// Clip text to maxW pixels; append an ellipsis if truncated
void textClipped(int16_t x, int16_t y, const char *s,
                 uint8_t sz, uint16_t col, uint16_t maxW) {
  gfx->setTextSize(sz); gfx->setTextColor(col);
  gfx->setCursor(x, y);
  if (gfx->textWidth(s) <= maxW) { gfx->print(s); return; }

  const char *ELLIPSIS = "\xE2\x80\xA6";
  uint16_t room = maxW - gfx->textWidth(ELLIPSIS);
  const char *p = s, *end = s + strlen(s);
  size_t n = 0;                               // bytes that fit, whole characters
  while (utf8Next(p, end) && gfx->textWidth(s, p - s) <= room) n = p - s;
  gfx->write((const uint8_t *)s, n);
  gfx->print(ELLIPSIS);
}

// ── 7-segment digit ──────────────────────────────────────────
void draw7Seg(int16_t x, int16_t y, int16_t w, int16_t h,
              int8_t digit, uint16_t on, uint16_t off) {
  uint8_t mask = (digit >= 0 && digit <= 9) ? SEG7[(uint8_t)digit] : 0;
  int16_t t = max((int16_t)3, (int16_t)(h / 10));
  int16_t g = 1;
  uint16_t a   = (mask & 0x01) ? on : off;
  uint16_t mid = (mask & 0x02) ? on : off;
  uint16_t b   = (mask & 0x04) ? on : off;
  uint16_t c   = (mask & 0x08) ? on : off;
  uint16_t d   = (mask & 0x10) ? on : off;
  uint16_t e   = (mask & 0x20) ? on : off;
  uint16_t f   = (mask & 0x40) ? on : off;

  gfx->fillRect(x + t + g,     y,              w - 2*t - 2*g, t,   a);
  gfx->fillRect(x + t + g,     y + h - t,      w - 2*t - 2*g, t,   d);
  gfx->fillRect(x + t + g,     y + h/2 - t/2,  w - 2*t - 2*g, t,   mid);
  gfx->fillRect(x,              y + t + g,      t, h/2 - t - g - t/2, f);
  gfx->fillRect(x,              y + h/2 + t/2 + g, t, h/2 - t - g - t/2, e);
  gfx->fillRect(x + w - t,     y + t + g,      t, h/2 - t - g - t/2, b);
  gfx->fillRect(x + w - t,     y + h/2 + t/2 + g, t, h/2 - t - g - t/2, c);
}

void draw7SegColon(int16_t x, int16_t y, int16_t h,
                   uint16_t on, bool blink_on) {
  int16_t t = max((int16_t)4, (int16_t)(h / 10));
  uint16_t c = blink_on ? on : C_GRAY_2;
  gfx->fillRect(x, y + h/3 - t/2,   t, t, c);
  gfx->fillRect(x, y + 2*h/3 - t/2, t, t, c);
}

// ── Key icon (42×42, used by list rows) ──────────────────────
void drawKeyIcon(int16_t x, int16_t y) {
  gfx->fillRoundRect(x, y, 42, 42, 10, C_GRAY_1);
  gfx->drawRoundRect(x, y, 42, 42, 10, C_GRAY_2);
  int16_t cx = x + 14, cy = y + 21;
  gfx->ring(cx, cy, 7, 3, C_WHITE);
  gfx->fillRect(cx + 5, cy - 2, 19, 5, C_WHITE);
  gfx->fillRect(cx + 17, cy - 7, 4, 5, C_WHITE);
  gfx->fillRect(cx + 23, cy - 7, 4, 5, C_WHITE);
}

// ── Heart icon ───────────────────────────────────────────────
//  filled=true  → solid heart (used red for a favorite)
//  filled=false → outline only (hollowed out with the bg colour)
static void heartFill(int16_t cx, int16_t cy, int16_t r, float inset, uint16_t col) {
  gfx->shape(cx - r - 2, cy - r - 2, cx + r + 2, cy + r + 2, col,
             [=](float x, float y) { return sdHeart(x - cx, y - cy, r) + inset; });
}
void drawHeart(int16_t cx, int16_t cy, int16_t r, bool filled,
               uint16_t col, uint16_t bg) {
  heartFill(cx, cy, r, 0, col);
  if (!filled) heartFill(cx, cy, r, 2, bg);   // hollow → outline
}

// ── Padlock shackle ──────────────────────────────────────────
//  Half ring (centre line radius r, `width` thick) around (cx, cy) with
//  two straight legs running `leg` px down into the lock body.
void drawShackle(int16_t cx, int16_t cy, float r, float width, int16_t leg, uint16_t col) {
  int16_t m = r + width;
  gfx->shape(cx - m, cy - m, cx + m, cy + leg, col, [=](float x, float y) {
    float dx = fabsf(x - cx), dy = y - cy;
    float d = dy < 0 ? sqrtf(dx * dx + dy * dy) - r : dx - r;
    return fabsf(d) - width / 2;
  });
}

// ── Chevron ──────────────────────────────────────────────────
//  Centred on (cx, cy), 2*h tall; dx > 0 points right, dx < 0 left.
void drawChevron(int16_t cx, int16_t cy, float dx, float h, float width, uint16_t col) {
  float m = fabsf(dx) + width;
  gfx->shape(cx - m - 1, cy - h - width, cx + m + 1, cy + h + width, col,
             [=](float x, float y) {            // mirrored about cy: one segment
    return sdSegment(x, fabsf(y - cy), cx - dx, h, cx + dx, 0, width / 2);
  });
}

// ── BLE icon ─────────────────────────────────────────────────
void drawBleIcon(int16_t x, int16_t y, uint16_t col) {
  // Bluetooth rune, 20 px tall: stem plus two mirrored strokes
  const float cx = x + 7, cy = y + 10, w = 0.9f;
  gfx->shape(x, y - 1, x + 14, y + 21, col, [=](float px, float py) {
    float dy = fabsf(py - cy);
    float stem = sdSegment(px, dy, cx, 0, cx, 9.5f, w);
    float tip  = sdSegment(px, dy, cx, 9.5f, cx + 5, 4.8f, w);
    float arm  = min(sdSegment(px, dy, cx + 5, 4.8f, cx, 0, w),
                     sdSegment(px, dy, cx - 5, 4.8f, cx, 0, w));
    return min(stem, min(tip, arm));
  });
}

// ── Status bar (SecureKey wordmark on left, BLE + WiFi on right) ──────
//  No clock, no battery — both removed by request.  The only right-side
//  indicators are the Bluetooth icon and a live "WiFi" tag during import.
void drawStatusBar() {
  const int16_t BLE_W = 14, BLE_H = 20;
  int16_t right = LCD_WIDTH - SAFE_PAD;

  // BLE icon — grey when Bluetooth is off, blue when on but not paired,
  // white when a host is connected.
  int16_t ble_x = right - BLE_W;
  int16_t ble_y = (STATUS_H - BLE_H) / 2;
  uint16_t bleCol = settings.bleEnabled
                    ? (btConnected ? C_WHITE : C_BLUE)
                    : C_GRAY_3;
  drawBleIcon(ble_x, ble_y, bleCol);

  // WiFi indicator — blue "WiFi" when the import portal is live.
  if (wifiPortalActive()) {
    gfx->setTextSize(1); gfx->setTextColor(C_BLUE);
    gfx->setCursor(ble_x - 38, (STATUS_H - 8) / 2);
    gfx->print("WiFi");
  }

  // Left: blue brand dot + wordmark (hidden on the lock screen,
  // which has its own big branding).
  if (current != SCR_LOCK) {
    gfx->fillCircle(SAFE_PAD + 4, STATUS_H / 2 - 1, 4, C_BLUE);
    gfx->setTextSize(1); gfx->setTextColor(C_GRAY_5);
    gfx->setCursor(SAFE_PAD + 15, (STATUS_H - 8) / 2);
    gfx->print("SecureKey");
  }

  // Bottom separator (gray, no accent line)
  gfx->drawFastHLine(SAFE_PAD, STATUS_H - 1,
                     LCD_WIDTH - 2 * SAFE_PAD, C_GRAY_2);
}

// ── Letter avatar (password list rows) ───────────────────────
//  46 px circle, colour picked from the letter (like contact apps),
//  white letter, red ring when favorited.
void drawAvatar(int16_t cx, int16_t cy, const char *title, bool fav) {
  uint16_t col = avatarColor(title[0] ? title[0] : '?');
  // Letter colour darkened toward black for the disc, full colour ring —
  // gives a subtle "duotone" depth instead of a flat blob.
  gfx->fillCircle(cx, cy, 23, lerp565(C_BLACK, col, 110));
  gfx->ring(cx, cy, 23, 2, fav ? C_RED : col);
  // First character of the title, upper-cased (incl. Latin-1 umlauts)
  const char *p = title;
  uint16_t cp = utf8Next(p, title + strlen(title));
  if (!cp) cp = '?';
  if ((cp >= 'a' && cp <= 'z') || (cp >= 0xE0 && cp <= 0xFE && cp != 0xF7)) cp -= 32;
  char b[4] = { 0 };
  if (cp < 0x80)       { b[0] = cp; }
  else if (cp < 0x800) { b[0] = 0xC0 | (cp >> 6);  b[1] = 0x80 | (cp & 0x3F); }
  else                 { b[0] = 0xE0 | (cp >> 12); b[1] = 0x80 | ((cp >> 6) & 0x3F);
                         b[2] = 0x80 | (cp & 0x3F); }
  gfx->setTextSize(3); gfx->setTextColor(C_WHITE);
  int16_t x1, y1; uint16_t w, h;
  gfx->getTextBounds(b, 0, 0, &x1, &y1, &w, &h);
  gfx->setCursor(cx - (int16_t)w / 2, cy - (int16_t)h / 2);
  gfx->print(b);
}

// ── Nav bar  (back chevron + title + optional right glyph) ────
void drawNavBar(const char *title, bool showBack,
                const char *rightLabel) {
  int16_t y = STATUS_H;

  if (showBack) {
    // Round back button with a real drawn chevron (not the "<" glyph)
    int16_t bcx = SAFE_PAD + 17, bcy = y + 23;
    gfx->fillCircle(bcx, bcy, 17, C_GRAY_1);
    gfx->drawCircle(bcx, bcy, 17, C_GRAY_2);
    drawChevron(bcx - 1, bcy, -4.5f, 8, 2.6f, C_WHITE);
  }

  int16_t titleX = showBack ? SAFE_PAD + 46 : SAFE_PAD;
  int16_t titleW = LCD_WIDTH - titleX - SAFE_PAD
                   - (rightLabel ? 44 : 0);
  textClipped(titleX, y + 16, title, 2, C_WHITE, titleW);

  if (rightLabel) {
    gfx->fillRoundRect(LCD_WIDTH - SAFE_PAD - 36, y + 6, 36, 34, 6, C_GRAY_1);
    gfx->drawRoundRect(LCD_WIDTH - SAFE_PAD - 36, y + 6, 36, 34, 6, C_GRAY_2);
    textCenter(y + 16, rightLabel, 2, C_WHITE, LCD_WIDTH - SAFE_PAD - 18);
  }

  // Bottom separator
  gfx->drawFastHLine(SAFE_PAD, y + NAV_H - 1,
                     LCD_WIDTH - 2 * SAFE_PAD, C_GRAY_2);
}

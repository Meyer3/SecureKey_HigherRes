// =============================================================
//  smooth_shapes.h  —  Anti-aliased shapes on the PSRAM canvas
//
//  Replaces the circle / round-rect primitives of Arduino_GFX with
//  edge-smoothed versions (same names, same geometry), and adds
//  shape(): fill anything described by a signed distance function.
//  A union of parts is min(a, b), so composite icons have no seams.
// =============================================================
#pragma once
#include <Arduino_GFX_Library.h>

// ── Signed distances (px, negative = inside) ─────────────────
inline float sdCircle(float x, float y, float cx, float cy, float r) {
  x -= cx; y -= cy; return sqrtf(x * x + y * y) - r;
}
inline float sdSegment(float x, float y, float ax, float ay, float bx, float by, float halfW) {
  float px = x - ax, py = y - ay, dx = bx - ax, dy = by - ay;
  float t = (px * dx + py * dy) / (dx * dx + dy * dy);
  t = t < 0 ? 0 : t > 1 ? 1 : t;
  px -= t * dx; py -= t * dy;
  return sqrtf(px * px + py * py) - halfW;
}
inline float sdBox(float x, float y, float cx, float cy, float hw, float hh, float r) {
  float qx = fabsf(x - cx) - hw + r, qy = fabsf(y - cy) - hh + r;
  float ox = qx > 0 ? qx : 0, oy = qy > 0 ? qy : 0, in = qx > qy ? qx : qy;
  return sqrtf(ox * ox + oy * oy) + (in < 0 ? in : 0) - r;
}
// Heart about 2*r wide, centred on the origin: a square standing on its
// corner plus two circles on its upper sides.
inline float sdHeart(float x, float y, float r) {
  const float s = 1.17f * r, k = 0.15f * r;
  x = fabsf(x);
  float u = (x + y - k) * 0.70711f, v = (x - y + k) * 0.70711f;
  float box = sdBox(u, v, 0, 0, s / 2, s / 2, 0);
  float c = sdCircle(x, y, 0.35355f * s, k - 0.35355f * s, s / 2);
  return box < c ? box : c;
}

class ShapeCanvas : public Arduino_Canvas {
public:
  using Arduino_Canvas::Arduino_Canvas;

  // Fill the box [x0,x1]x[y0,y1] wherever sdf(x, y) < 0, with smooth edges.
  template <class F>
  void shape(int x0, int y0, int x1, int y1, uint16_t col, F sdf) {
    for (int y = y0; y <= y1; y++)
      for (int x = x0; x <= x1; x++)
        blend(x, y, col, 0.5f - sdf((float)x, (float)y));
  }

  void thickLine(float ax, float ay, float bx, float by, float width, uint16_t col) {
    float h = width / 2;
    shape(floorf(min(ax, bx) - h - 1), floorf(min(ay, by) - h - 1),
          ceilf(max(ax, bx) + h + 1),  ceilf(max(ay, by) + h + 1), col,
          [=](float x, float y) { return sdSegment(x, y, ax, ay, bx, by, h); });
  }

  // Ring from outer radius r inwards, `t` px thick.
  void ring(int16_t cx, int16_t cy, int16_t r, float t, uint16_t col) {
    arcs(cx, cy, cx, cy, r, t, col);
  }
  void drawCircle(int16_t cx, int16_t cy, int16_t r, uint16_t col) { ring(cx, cy, r, 1, col); }

  void fillCircle(int16_t cx, int16_t cy, int16_t r, uint16_t col) {
    fillRoundRect(cx - r, cy - r, 2 * r + 1, 2 * r + 1, r, col);
  }

  void fillRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t col) {
    if (w <= 0 || h <= 0) return;
    r = min((int)r, (min(w, h) - 1) / 2);
    int lx = x + r, rx = x + w - 1 - r;              // corner centres
    fillRect(x, y + r, w, h - 2 * r, col);
    for (int dy = 1; dy <= r; dy++) {
      int top = y + r - dy, bot = y + h - 1 - r + dy;
      int in = (int)sqrtf((float)(r * r - dy * dy));  // fully covered half-width
      fillRect(lx - in, top, rx - lx + 1 + 2 * in, 1, col);
      fillRect(lx - in, bot, rx - lx + 1 + 2 * in, 1, col);
      for (int dx = in + 1; dx <= r; dx++) {
        float c = r + 1 - sqrtf((float)(dx * dx + dy * dy));
        if (c <= 0) break;
        blend(lx - dx, top, col, c); blend(rx + dx, top, col, c);
        blend(lx - dx, bot, col, c); blend(rx + dx, bot, col, c);
      }
    }
  }

  void drawRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t col) {
    if (w <= 0 || h <= 0) return;
    r = min((int)r, (min(w, h) - 1) / 2);
    int lx = x + r, rx = x + w - 1 - r, ty = y + r, by = y + h - 1 - r;
    fillRect(lx + 1, y, rx - lx - 1, 1, col);
    fillRect(lx + 1, y + h - 1, rx - lx - 1, 1, col);
    fillRect(x, ty + 1, 1, by - ty - 1, col);
    fillRect(x + w - 1, ty + 1, 1, by - ty - 1, col);
    arcs(lx, ty, rx, by, r, 1, col);
  }

  // Halo fading from col at rInner to black at rOuter. Dithered, because
  // RGB565 alone would show visible steps in a gradient this dark.
  void glow(int16_t cx, int16_t cy, int16_t rOuter, int16_t rInner, uint16_t col) {
    static const uint8_t BAYER[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
    const float r = col >> 11, g = (col >> 5) & 0x3F, b = col & 0x1F;
    for (int dy = -rOuter; dy <= rOuter; dy++) {
      int y = cy + dy;
      if (y < 0 || y > _max_y) continue;
      for (int dx = -rOuter; dx <= rOuter; dx++) {
        int x = cx + dx, d2 = dx * dx + dy * dy;
        if (d2 >= rOuter * rOuter || x < 0 || x > _max_x) continue;
        float t = d2 <= rInner * rInner ? 1 : (rOuter - sqrtf((float)d2)) / (rOuter - rInner);
        t *= t;                                       // softer falloff
        float n = (BAYER[(y & 3) * 4 + (x & 3)] + 0.5f) / 16;
        _framebuffer[(int32_t)y * _width + x] =
            ((int)(r * t + n * (t < 1)) << 11) | ((int)(g * t + n * (t < 1)) << 5) | (int)(b * t + n * (t < 1));
      }
    }
  }

protected:
  // Mix col into one pixel, coverage 0..1 (values outside are clamped).
  void blend(int x, int y, uint16_t col, float cov) {
    if (cov <= 0 || x < 0 || y < 0 || x > _max_x || y > _max_y) return;
    uint16_t &p = _framebuffer[(int32_t)y * _width + x];
    if (cov >= 1) { p = col; return; }
    int a = (int)(cov * 32 + 0.5f), i = 32 - a;
    p = ((((col >> 11) * a + (p >> 11) * i + 16) >> 5) << 11)
      | (((((col >> 5) & 0x3F) * a + ((p >> 5) & 0x3F) * i + 16) >> 5) << 5)
      |  (((col & 0x1F) * a + (p & 0x1F) * i + 16) >> 5);
  }

private:
  // Four quarter rings around the corner centres (lx|rx, ty|by); with
  // coinciding centres a full ring. Every pixel is touched exactly once.
  void arcs(int lx, int ty, int rx, int by, int r, float t, uint16_t col) {
    for (int dy = 0; dy <= r; dy++)
      for (int dx = r; dx >= 0; dx--) {
        float d = sqrtf((float)(dx * dx + dy * dy));
        float out = r + 1 - d, in = d - (r - t);
        if (in <= 0) break;
        float c = min(out, in);
        if (c <= 0) continue;
        bool x2 = dx || rx != lx, y2 = dy || by != ty;
        blend(lx - dx, ty - dy, col, c);
        if (x2) blend(rx + dx, ty - dy, col, c);
        if (y2) blend(lx - dx, by + dy, col, c);
        if (x2 && y2) blend(rx + dx, by + dy, col, c);
      }
  }
};

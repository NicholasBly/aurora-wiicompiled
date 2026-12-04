#pragma once

#include <cmath>
#include <cstddef>

namespace aurora::gfx {

// Texture matrix for an inserted frame, from the matrices of the previous and current real frames.
// `weight` is the draw's own slot weight: below 1 blends toward current (smooth), above 1 predicts
// past it (responsive), exactly 1 is current. Matrices are row-major 3x4, [row * 4 + column], with
// column 3 the translation.
//
// Repeating textures make a scroll wrap: 0.95 -> 0.05 is a step of +0.1, not -0.9. So when only the
// translation changed (a pure scroll), the change of the two texture rows is reduced by whole
// repeats. When any other element jumps by more than kSuddenChange (a swapped or snapped texture,
// not steady motion), or anything is non-finite, `out` is the current matrix and the result false.
inline bool predict_texture_matrix(const float* previous, const float* current, float weight,
                                   float* out) noexcept {
  constexpr float kSuddenChange = 0.5f;
  constexpr float kUnchanged = 1.0e-6f;
  const auto keepCurrent = [&] {
    for (size_t i = 0; i < 12; ++i) {
      out[i] = current[i];
    }
    return false;
  };
  bool pureScroll = true;
  for (size_t i = 0; i < 12; ++i) {
    if (!std::isfinite(previous[i]) || !std::isfinite(current[i])) {
      return keepCurrent();
    }
    if (i % 4 == 3) {
      continue;
    }
    const float delta = std::abs(current[i] - previous[i]);
    if (delta > kSuddenChange) {
      return keepCurrent();
    }
    if (delta > kUnchanged * std::fmax(1.0f, std::abs(current[i]))) {
      pureScroll = false;
    }
  }
  for (size_t i = 0; i < 12; ++i) {
    float delta = current[i] - previous[i];
    if (pureScroll && (i == 3 || i == 7)) {
      delta -= std::round(delta);
    }
    // Counted from current, so weight 1 reproduces it exactly.
    out[i] = current[i] + delta * (weight - 1.0f);
  }
  return true;
}

} // namespace aurora::gfx

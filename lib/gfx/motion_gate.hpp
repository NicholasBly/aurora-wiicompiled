#pragma once

#include <cmath>

// When a transform may be blended between two frames (weight 0..1) or predicted past the current
// one (weight above 1). Prediction is held to steadier motion: it shows something that has not
// happened yet, so a sudden change overshoots instead of settling.
namespace aurora::gfx {
// Largest scale change per frame prediction follows (10%).
constexpr float kPredictableScaleRatio = 1.1f;
// cos(half of 23 degrees): the largest turn per frame prediction follows.
constexpr float kPredictableQuaternionDot = 0.98f;

// One axis of a transform's scale, or a projection's scale term. A sign change is a mirror (the
// look-back camera), which never blends.
inline bool scale_blendable(float previous, float current, float weight) noexcept {
  if (!std::isfinite(previous) || !std::isfinite(current) || previous == 0.0f || current == 0.0f ||
      (previous < 0.0f) != (current < 0.0f)) {
    return false;
  }
  if (weight <= 1.0f) {
    return true;
  }
  const float ratio = std::abs(current / previous);
  return ratio <= kPredictableScaleRatio && ratio >= 1.0f / kPredictableScaleRatio;
}

// Whole-matrix mirror test for blended (palette) matrices: `determinant` of the 3x3 part and
// `scaleProduct`, the product of its column lengths. Only two solid matrices can mirror; a flattened
// one (a shadow projected onto the ground) has no handedness, and its determinant's sign is noise.
inline bool mirror_blendable(float previousDeterminant, float previousScaleProduct, float currentDeterminant,
                             float currentScaleProduct) noexcept {
  constexpr float kSolidVolume = 1.0e-3f;
  const auto solid = [](float determinant, float scaleProduct) {
    return std::isfinite(determinant) && std::isfinite(scaleProduct) && scaleProduct > 0.0f &&
           std::abs(determinant) > kSolidVolume * scaleProduct;
  };
  if (!solid(previousDeterminant, previousScaleProduct) || !solid(currentDeterminant, currentScaleProduct)) {
    return true;
  }
  return (previousDeterminant < 0.0f) == (currentDeterminant < 0.0f);
}

// `quaternionDot`: |dot| of the two rotations' quaternions (cos of half the turn).
inline bool rotation_blendable(float quaternionDot, float weight) noexcept {
  return weight <= 1.0f || quaternionDot >= kPredictableQuaternionDot;
}
} // namespace aurora::gfx

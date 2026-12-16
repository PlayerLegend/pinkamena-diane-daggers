#include "Physics.hpp"

#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/vector3.hpp>

namespace godot {

// Returns the distance from `start` along the segment to the first point where
// it hits the sphere, or INFINITY if the segment does not touch the sphere.
// If `start` is already inside the sphere, returns 0.
real_t segment_sphere_intersect(const Vector3 &start, const Vector3 &end,
                                const Vector3 &center, real_t radius) {
  const Vector3 d = end - start;
  const real_t seg_len_sq = d.length_squared();
  const Vector3 m = start - center;
  const real_t c = m.length_squared() - radius * radius;

  // Start point inside (or on) the sphere
  if (c <= 0)
    return 0;

  // Degenerate segment (a point) that is outside the sphere
  if (seg_len_sq < CMP_EPSILON2)
    return INFINITY;

  const real_t seg_len = Math::sqrt(seg_len_sq);
  const Vector3 dir = d / seg_len;

  // Solve t^2 + 2bt + c = 0 for a unit-length direction
  const real_t b = m.dot(dir);

  // Start is outside and the segment points away from the sphere
  if (b > 0)
    return INFINITY;

  const real_t disc = b * b - c;
  if (disc < 0)
    return INFINITY; // ray misses the sphere

  const real_t t = -b - Math::sqrt(disc); // nearest root
  if (t > seg_len)
    return INFINITY; // hit lies beyond the end of the segment

  return t;
}

// Solid cone with its apex at `apex`, opening along +Y, closed by a flat
// circular cap at y = apex.y + height with the given radius.
//
// Returns the distance from `start` along the segment to the first point where
// it hits the cone (lateral surface or top cap), or INFINITY if the segment
// does not touch it. If `start` is already inside the cone, returns 0.
real_t segment_cone_y_intersect(const Vector3 &start, const Vector3 &end,
                                const Vector3 &apex, real_t height,
                                real_t radius) {
  if (height <= 0 || radius <= 0)
    return INFINITY;

  const Vector3 d = end - start;
  const real_t seg_len_sq = d.length_squared();
  const Vector3 p = start - apex; // start relative to apex

  const real_t k = radius / height;
  const real_t k2 = k * k;

  // Start point inside (or on) the solid
  if (p.y >= 0 && p.y <= height && p.x * p.x + p.z * p.z <= k2 * p.y * p.y)
    return 0;

  // Degenerate segment (a point) that is outside the cone
  if (seg_len_sq < CMP_EPSILON2)
    return INFINITY;

  const real_t seg_len = Math::sqrt(seg_len_sq);
  const Vector3 dir = d / seg_len;

  real_t best = INFINITY;

  // --- Lateral surface: x^2 + z^2 = k^2 * y^2, restricted to 0 <= y <= height.
  // With p(t) = p + t*dir (unit dir): A t^2 + 2B t + C = 0
  const real_t A = dir.x * dir.x + dir.z * dir.z - k2 * dir.y * dir.y;
  const real_t B = p.x * dir.x + p.z * dir.z - k2 * p.y * dir.y;
  const real_t C = p.x * p.x + p.z * p.z - k2 * p.y * p.y;

  auto try_lateral = [&](real_t t) {
    if (t < 0 || t > seg_len || t >= best)
      return;
    const real_t y = p.y + t * dir.y;
    if (y >= 0 &&
        y <= height) // rejects the mirrored nappe and anything past the cap
      best = t;
  };

  if (Math::abs(A) < CMP_EPSILON) {
    // Ray parallel to a cone generatrix: equation degenerates to linear
    if (Math::abs(B) > CMP_EPSILON)
      try_lateral(-C / (2 * B));
  } else {
    const real_t disc = B * B - A * C;
    if (disc >= 0) {
      const real_t sq = Math::sqrt(disc);
      try_lateral((-B - sq) / A);
      try_lateral((-B + sq) / A);
    }
  }

  // --- Top cap: plane y = height, disc of the given radius
  if (Math::abs(dir.y) > CMP_EPSILON) {
    const real_t t = (height - p.y) / dir.y;
    if (t >= 0 && t <= seg_len && t < best) {
      const real_t x = p.x + t * dir.x;
      const real_t z = p.z + t * dir.z;
      if (x * x + z * z <= radius * radius)
        best = t;
    }
  }

  return best;
}

} // namespace godot

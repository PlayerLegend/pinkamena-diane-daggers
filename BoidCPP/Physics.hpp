#pragma once

#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/vector3.hpp>

namespace godot {
real_t segment_sphere_intersect(const Vector3 &start, const Vector3 &end,
                                const Vector3 &center, real_t radius);

real_t segment_cone_y_intersect(const Vector3 &start, const Vector3 &end,
                                const Vector3 &apex, real_t height,
                                real_t radius);
} // namespace godot

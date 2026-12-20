#pragma once

#include "BoidType.hpp"
#include <godot_cpp/variant/quaternion.hpp>

namespace BoidSim {
using Quaternion = godot::Quaternion;
using Vector3 = godot::Vector3;
Quaternion compute_rotation(double delta, const BoidType &type,
                            const Quaternion &rotation,
                            const Vector3 &steering);
} // namespace BoidSim

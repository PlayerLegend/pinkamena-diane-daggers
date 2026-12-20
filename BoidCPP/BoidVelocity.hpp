#pragma once

#include "BoidType.hpp"
#include <godot_cpp/variant/quaternion.hpp>

namespace BoidSim {
using Quaternion = godot::Quaternion;
using Vector3 = godot::Vector3;

Vector3 compute_velocity(double delta, const BoidType &type,
                         const Vector3 &position, const Quaternion &rotation,
                         const Vector3 &velocity, const Vector3 &steering);
} // namespace BoidSim

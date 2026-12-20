#include "BoidDir.hpp"

namespace BoidSim::BoidDir {
using BoidType = BoidSim::BoidType;

Vector3 separation(const BoidType &type, const Vector3 &dir_to_centroid) {

  if (dir_to_centroid.is_zero_approx())
    return Vector3{};

  return -type.weight_separation * dir_to_centroid /
         dir_to_centroid.length_squared();
}

Vector3 alignment(const BoidType &type, const Vector3 &dir_sum) {
  return type.weight_alignment * dir_sum.normalized();
}

Vector3 cohesion(const BoidType &type, const Vector3 &dir_to_centroid) {

  return type.weight_cohesion * dir_to_centroid;
}

Vector3 avoid(const BoidType &type, const Vector3 &dir_avoid) {

  if (dir_avoid.is_zero_approx())
    return Vector3{};

  return -type.weight_avoidance * dir_avoid / dir_avoid.length_squared();
}

Vector3 chase(const BoidType &type,           //
              const Vector3 &boid_position,   //
              const Vector3 &target_position, //
              const Vector3 &target_direction) {

  const Vector3 displacement = target_position - boid_position;

  if (displacement.is_zero_approx())
    return Vector3{};

  const float distance = displacement.length();
  const Vector3 direction = displacement / distance;

  if (type.cowardly) {

    float chase_fac = (1.0 + direction.dot(target_direction)) / 2.0;

    Vector3 cross_fac = target_direction.cross(direction);
    cross_fac.x = 0;
    cross_fac.z = 0;
    Vector3 flee_dir = cross_fac.cross(direction).normalized();

    float flee_fac = 1.0 / (1.0 + distance / type.max_speed);

    Vector3 flee_wishdir =
        (flee_dir - 0.5 * direction.normalized()).normalized() * flee_fac;

    return flee_wishdir.lerp(direction, chase_fac);

  } else {
    return direction * type.weight_chase;
  }
}

Vector3 bounds(const BoidType &type,         //
               const Vector3 &boid_position, //
               const Vector3 &boid_velocity) {
  Vector3 dir = -boid_position;

  dir.y = 0;

  float fac =
      godot::Math::clamp<double>(dir.length() / type.max_speed, 0.0, 1.0);

  Vector3 tangent = dir.cross(Vector3(0, 1, 0)).normalized();

  float tdot = tangent.dot(boid_velocity);

  return (dir + tangent * tdot).normalized() * type.weight_bounds * fac;
}

Vector3 height(const BoidType &type,         //
               const Vector3 &boid_position, //
               const Vector3 &boid_velocity) {

  float height = boid_position.y;

  float floor_force = (type.floor_height - height);
  floor_force = floor_force * floor_force * floor_force;

  if (floor_force > 0)
    return Vector3(0, type.weight_floor * floor_force, 0);

  if (height > type.ceiling_height)
    return Vector3(0, -type.weight_ceiling * (height - type.ceiling_height), 0);

  return Vector3{};
}

} // namespace BoidSim::BoidDir

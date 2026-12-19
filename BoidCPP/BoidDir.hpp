#include "BoidType.hpp"

namespace BoidSim::BoidDir {
using Vector3 = godot::Vector3;

Vector3 separation(const BoidType &, const Vector3 &dir_to_centroid);
Vector3 alignment(const BoidType &, const Vector3 &dir_sum);
Vector3 cohesion(const BoidType &, const Vector3 &dir_to_centroid);
Vector3 avoid(const BoidType &, const Vector3 &dir_avoid);

Vector3 chase(const BoidType &,               //
              const Vector3 &boid_position,   //
              const Vector3 &target_position, //
              const Vector3 &target_direction);

Vector3 bounds(const BoidType &,             //
               const Vector3 &boid_position, //
               const Vector3 &boid_velocity);

Vector3 height(const BoidType &,             //
               const Vector3 &boid_position, //
               const Vector3 &boid_velocity);

}; // namespace BoidSim::BoidDir

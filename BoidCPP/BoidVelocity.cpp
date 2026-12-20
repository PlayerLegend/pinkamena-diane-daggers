#include "BoidRotation.hpp"

#include <godot_cpp/variant/utility_functions.hpp>

namespace BoidSim {

static float fnormalize(float x, float min, float max) {
  x = godot::Math::clamp<float>(x, min, max);
  return (x - min) / (max - min);
}

Vector3 _velocity_friction(double delta, Vector3 current_velocity,
                           Vector3 wishdir, const BoidType &type) {

  float have_speed = current_velocity.dot(wishdir);

  Vector3 friction_velocity = current_velocity;
  if (have_speed > 0)
    friction_velocity -= wishdir * have_speed;

  Vector3 acceleration = -friction_velocity * type.friction;

  return current_velocity + acceleration * delta;
}

static Vector3 _velocity_accelerate(double delta, Vector3 current_velocity,
                                    Vector3 wishdir, Vector3 forward,
                                    const BoidType &type) {
  float fac = godot::Math::max(0.0f, wishdir.dot(forward));

  fac = fnormalize(fac, type.chase_dot, 1.0);

  const double wishspeed =
      godot::Math::lerp(type.min_speed, type.max_speed, fac);

  const Vector3 wishvel = forward * wishspeed;

  const Vector3 delta_v = wishvel - current_velocity;
  const Vector3 accel_dir = delta_v.normalized();

  const double have_speed = accel_dir.dot(current_velocity);
  const double cap = godot::Math::max((double)0, wishspeed - have_speed);

  const double add_speed =
      godot::Math::min(cap, delta * wishspeed * type.acceleration);

  return current_velocity + accel_dir * add_speed;
}

Vector3 compute_velocity(double delta, const BoidType &type,
                         const Vector3 &position, const Quaternion &rotation,
                         const Vector3 &velocity, const Vector3 &steering) {

  Vector3 result = velocity;

  Vector3 forward = rotation.xform(Vector3(0, 0, -1));

  Vector3 wishdir = steering.normalized();

  result = _velocity_accelerate(delta, result, wishdir, forward, type);

  result = _velocity_friction(delta, result, wishdir, type);

  float height = position.y;

  if (height < type.floor_height && result.y < 0)
    result.y = 1.0;

  return result;
}

} // namespace BoidSim

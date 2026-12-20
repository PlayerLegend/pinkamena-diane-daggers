#include "BoidRotation.hpp"

#include <godot_cpp/variant/utility_functions.hpp>

namespace BoidSim {

static Quaternion _look_rotation(const Vector3 &direction,
                                 const Vector3 &up = Vector3(0, 1, 0)) {

  if (direction.is_zero_approx()) {
    return Quaternion();
  }

  Vector3 safe_up = up;
  if (godot::Math::abs(direction.dot(up.normalized())) > 0.9999f) {
    safe_up = Vector3(1, 0, 0);
  }

  godot::Basis b = godot::Basis::looking_at(direction, safe_up);
  return b.get_rotation_quaternion();
}

static Quaternion _fix_roll(Quaternion q, Vector3 up, float speed) {
  Vector3 forward = q.xform(Vector3(0, 0, -1));
  Vector3 current_up = q.xform(Vector3(0, 1, 0));

  float roll_error_sin = current_up.cross(up).dot(forward);

  float half_angle = 0.5 * speed * roll_error_sin;

  Quaternion fix = Quaternion(forward.x * half_angle, forward.y * half_angle,
                              forward.z * half_angle, 1.0)
                       .normalized();

  return fix * q;
}

static Quaternion _quaternion_look_toward(double delta, Vector3 wish_forward,
                                          Quaternion q,
                                          const BoidSim::BoidType &type) {
  Vector3 up = q.xform(Vector3(0, 1, 0));
  Quaternion wish_rotation = _look_rotation(wish_forward, up);

  const float turn_slerp_fac = 1.0f - godot::Math::exp(-type.turn_rate * delta);

  return q.slerp(wish_rotation, turn_slerp_fac);
}
Quaternion compute_rotation(double delta, const BoidType &type,
                            const Quaternion &rotation,
                            const Vector3 &steering) {

  Quaternion result = rotation;

  if (!steering.is_zero_approx())
    result =
        _quaternion_look_toward(delta, steering.normalized(), result, type);

  result = _fix_roll(rotation, Vector3(0, 1, 0), delta / 0.5);

  return result;
}
} // namespace BoidSim

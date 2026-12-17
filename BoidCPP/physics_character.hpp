#pragma once

#include <godot_cpp/classes/animatable_body3d.hpp>
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/basis.hpp>
#include <godot_cpp/variant/transform3d.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <godot_cpp/variant/vector3.hpp>

#include "physics_collision.hpp"

namespace godot {

class PhysicsCharacter : public AnimatableBody3D {
  GDCLASS(PhysicsCharacter, AnimatableBody3D)

private:
  bool did_teleport = false;
  Transform3D teleport;

  Vector3 _vel_last;
  bool _onground_last = true;

  Vector3 acceleration;
  Vector3 velocity;
  Vector3 ground_normal = Vector3(0, 1, 0);
  real_t ground_angle_degrees = 10.0;
  real_t _ground_fac = Math::cos(Math::deg_to_rad(10.0));

protected:
  static void _bind_methods();

public:
  void _notification(int p_what);

  // Properties
  void set_did_teleport(bool p_did_teleport) { did_teleport = p_did_teleport; }
  bool get_did_teleport() const { return did_teleport; }

  void set_teleport(const Transform3D &p_teleport);
  Transform3D get_teleport() const { return teleport; }

  void set_acceleration(const Vector3 &p_acceleration) {
    acceleration = p_acceleration;
  }
  Vector3 get_acceleration() const { return acceleration; }

  void set_velocity(const Vector3 &p_velocity) { velocity = p_velocity; }
  Vector3 get_velocity() const { return velocity; }

  void set_ground_normal(const Vector3 &p_ground_normal) {
    ground_normal = p_ground_normal;
  }
  Vector3 get_ground_normal() const { return ground_normal; }

  void set_ground_angle_degrees(real_t p_degrees);
  real_t get_ground_angle_degrees() const { return ground_angle_degrees; }

  // Methods
  Basis get_walk_basis(const Basis &p_look_basis) const;
  Vector3 get_wishdir(const Basis &p_look, Vector2 p_walk) const;
  Vector2 get_pitch_roll(const Basis &p_look) const;

  bool check_onground();
  Ref<PhysicsCollision> slide_to_position(const Vector3 &p_target);
  Ref<PhysicsCollision> move_and_slide(double p_delta);
};

} // namespace godot

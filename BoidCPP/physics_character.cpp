#include "physics_character.hpp"

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/kinematic_collision3d.hpp>
#include <godot_cpp/core/class_db.hpp>

#include <vector>

using namespace godot;

void PhysicsCharacter::_bind_methods() {
  // Signal
  ADD_SIGNAL(
      MethodInfo("just_landed",
                 PropertyInfo(Variant::OBJECT, "char", PROPERTY_HINT_NONE, "",
                              PROPERTY_USAGE_DEFAULT, "PhysicsCharacter")));

  // did_teleport / teleport (not exported in the original, so no
  // storage/inspector usage)
  ClassDB::bind_method(D_METHOD("set_did_teleport", "did_teleport"),
                       &PhysicsCharacter::set_did_teleport);
  ClassDB::bind_method(D_METHOD("get_did_teleport"),
                       &PhysicsCharacter::get_did_teleport);
  ADD_PROPERTY(PropertyInfo(Variant::BOOL, "did_teleport", PROPERTY_HINT_NONE,
                            "", PROPERTY_USAGE_NONE),
               "set_did_teleport", "get_did_teleport");

  ClassDB::bind_method(D_METHOD("set_teleport", "teleport"),
                       &PhysicsCharacter::set_teleport);
  ClassDB::bind_method(D_METHOD("get_teleport"),
                       &PhysicsCharacter::get_teleport);
  ADD_PROPERTY(PropertyInfo(Variant::TRANSFORM3D, "teleport",
                            PROPERTY_HINT_NONE, "", PROPERTY_USAGE_NONE),
               "set_teleport", "get_teleport");

  // @export vars
  ClassDB::bind_method(D_METHOD("set_acceleration", "acceleration"),
                       &PhysicsCharacter::set_acceleration);
  ClassDB::bind_method(D_METHOD("get_acceleration"),
                       &PhysicsCharacter::get_acceleration);
  ADD_PROPERTY(PropertyInfo(Variant::VECTOR3, "acceleration"),
               "set_acceleration", "get_acceleration");

  ClassDB::bind_method(D_METHOD("set_velocity", "velocity"),
                       &PhysicsCharacter::set_velocity);
  ClassDB::bind_method(D_METHOD("get_velocity"),
                       &PhysicsCharacter::get_velocity);
  ADD_PROPERTY(PropertyInfo(Variant::VECTOR3, "velocity"), "set_velocity",
               "get_velocity");

  ClassDB::bind_method(D_METHOD("set_ground_normal", "ground_normal"),
                       &PhysicsCharacter::set_ground_normal);
  ClassDB::bind_method(D_METHOD("get_ground_normal"),
                       &PhysicsCharacter::get_ground_normal);
  ADD_PROPERTY(PropertyInfo(Variant::VECTOR3, "ground_normal"),
               "set_ground_normal", "get_ground_normal");

  ClassDB::bind_method(
      D_METHOD("set_ground_angle_degrees", "ground_angle_degrees"),
      &PhysicsCharacter::set_ground_angle_degrees);
  ClassDB::bind_method(D_METHOD("get_ground_angle_degrees"),
                       &PhysicsCharacter::get_ground_angle_degrees);
  ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "ground_angle_degrees"),
               "set_ground_angle_degrees", "get_ground_angle_degrees");

  // Methods
  ClassDB::bind_method(D_METHOD("get_walk_basis", "look_basis"),
                       &PhysicsCharacter::get_walk_basis);
  ClassDB::bind_method(D_METHOD("get_wishdir", "look", "walk"),
                       &PhysicsCharacter::get_wishdir);
  ClassDB::bind_method(D_METHOD("get_pitch_roll", "look"),
                       &PhysicsCharacter::get_pitch_roll);
  ClassDB::bind_method(D_METHOD("check_onground"),
                       &PhysicsCharacter::check_onground);
  ClassDB::bind_method(D_METHOD("slide_to_position", "target"),
                       &PhysicsCharacter::slide_to_position);
  ClassDB::bind_method(D_METHOD("move_and_slide", "delta"),
                       &PhysicsCharacter::move_and_slide);
}

void PhysicsCharacter::_notification(int p_what) {
  if (p_what == NOTIFICATION_READY) {
    if (Engine::get_singleton()->is_editor_hint()) {
      return;
    }

    set_sync_to_physics(false);
  }
}

void PhysicsCharacter::set_teleport(const Transform3D &p_teleport) {
  did_teleport = true;
  set_sync_to_physics(false);
  teleport = p_teleport;
  set_global_transform(p_teleport);
}

void PhysicsCharacter::set_ground_angle_degrees(real_t p_degrees) {
  ground_angle_degrees = p_degrees;
  _ground_fac = Math::cos(Math::deg_to_rad(p_degrees));
}

Basis PhysicsCharacter::get_walk_basis(const Basis &p_look_basis) const {
  Vector3 forward = -p_look_basis.get_column(2);
  return Basis::looking_at(forward.slide(ground_normal), ground_normal);
}

Vector3 PhysicsCharacter::get_wishdir(const Basis &p_look,
                                      Vector2 p_walk) const {
  bool is_inverted = p_look.get_column(1).dot(ground_normal) < 0;

  if (is_inverted) {
    p_walk.y *= -1;
  }

  Vector3 wishdir =
      p_walk.x * p_look.get_column(0) + p_walk.y * p_look.get_column(2);
  wishdir = wishdir - ground_normal * ground_normal.dot(wishdir);

  return wishdir.normalized();
}

Vector2 PhysicsCharacter::get_pitch_roll(const Basis &p_look) const {
  const Vector3 &n = ground_normal;
  real_t pitch = Math::asin(
      Math::clamp((-p_look.get_column(2)).dot(n), (real_t)-1.0, (real_t)1.0));
  real_t right_n = p_look.get_column(0).dot(n);
  real_t up_n = p_look.get_column(1).dot(n);
  if (Math::abs(right_n) + Math::abs(up_n) < 0.0001) {
    return Vector2(pitch, 0.0); // looking straight up/down: roll undefined
  }
  return Vector2(pitch, Math::atan2(right_n, up_n));
}

bool PhysicsCharacter::check_onground() {
  Ref<KinematicCollision3D> collision =
      move_and_collide(-ground_normal * 0.05, true);
  if (collision.is_null()) {
    return false;
  }

  Vector3 normal = collision->get_normal();

  if (normal.dot(ground_normal) > _ground_fac) {
    return true;
  }

  return false;
}

Ref<PhysicsCollision>
PhysicsCharacter::slide_to_position(const Vector3 &p_target) {
  Vector3 start_pos = get_global_position();
  Vector3 motion = p_target - start_pos;
  std::vector<Ref<KinematicCollision3D>> collisions;

  for (int i = 0; i < 8; i++) {
    Ref<KinematicCollision3D> collision = move_and_collide(motion);
    if (collision.is_null()) {
      break;
    }

    Vector3 normal = collision->get_normal();
    motion = collision->get_remainder();

    if (normal.dot(ground_normal) > _ground_fac) {
      motion = motion.slide(ground_normal);
      velocity = velocity.slide(ground_normal);
    } else {
      motion = motion.slide(normal);
      velocity = velocity.slide(normal);
    }

    collisions.push_back(collision);
    if (motion.length_squared() < 0.001) {
      break;
    }
  }

  if (collisions.empty()) {
    return Ref<PhysicsCollision>();
  }

  Ref<PhysicsCollision> result;
  result.instantiate();

  Vector3 normal_sum;
  Vector3 best_ground_normal = ground_normal;
  real_t best_ground_fac = _ground_fac;

  for (const Ref<KinematicCollision3D> &collision : collisions) {
    Vector3 normal = collision->get_normal();
    result->normals.push_back(normal);
    normal_sum += normal;

    Node3D *collider = Object::cast_to<Node3D>(collision->get_collider());
    if (collider) {
      result->others.append(collider);
    }

    real_t fac = normal.dot(ground_normal);
    if (fac > best_ground_fac) {
      best_ground_fac = fac;
      best_ground_normal = normal;
    }
  }

  result->normal_total = normal_sum / (real_t)collisions.size();
  result->ground_normal = best_ground_normal;
  result->motion = get_global_position() - start_pos;
  return result;
}

Ref<PhysicsCollision> PhysicsCharacter::move_and_slide(double p_delta) {
  if (did_teleport) {
    set_global_transform(teleport);
    velocity = Vector3();
    did_teleport = false;
  }

  bool onground = check_onground();
  if (onground && !_onground_last) {
    emit_signal("just_landed", this);
  }
  _onground_last = onground;

  Ref<PhysicsCollision> result =
      slide_to_position(get_position() + velocity * p_delta);
  acceleration = (velocity - _vel_last) / p_delta;
  _vel_last = velocity;
  return result;
}

#include "physics_collision.hpp"

#include <godot_cpp/core/class_db.hpp>

using namespace godot;

void PhysicsCollision::_bind_methods() {
  ClassDB::bind_method(D_METHOD("set_motion", "motion"),
                       &PhysicsCollision::set_motion);
  ClassDB::bind_method(D_METHOD("get_motion"), &PhysicsCollision::get_motion);
  ADD_PROPERTY(PropertyInfo(Variant::VECTOR3, "motion"), "set_motion",
               "get_motion");

  ClassDB::bind_method(D_METHOD("set_normal_total", "normal_total"),
                       &PhysicsCollision::set_normal_total);
  ClassDB::bind_method(D_METHOD("get_normal_total"),
                       &PhysicsCollision::get_normal_total);
  ADD_PROPERTY(PropertyInfo(Variant::VECTOR3, "normal_total"),
               "set_normal_total", "get_normal_total");

  ClassDB::bind_method(D_METHOD("set_normals", "normals"),
                       &PhysicsCollision::set_normals);
  ClassDB::bind_method(D_METHOD("get_normals"), &PhysicsCollision::get_normals);
  ADD_PROPERTY(PropertyInfo(Variant::PACKED_VECTOR3_ARRAY, "normals"),
               "set_normals", "get_normals");

  ClassDB::bind_method(D_METHOD("set_ground_normal", "ground_normal"),
                       &PhysicsCollision::set_ground_normal);
  ClassDB::bind_method(D_METHOD("get_ground_normal"),
                       &PhysicsCollision::get_ground_normal);
  ADD_PROPERTY(PropertyInfo(Variant::VECTOR3, "ground_normal"),
               "set_ground_normal", "get_ground_normal");

  ClassDB::bind_method(D_METHOD("set_others", "others"),
                       &PhysicsCollision::set_others);
  ClassDB::bind_method(D_METHOD("get_others"), &PhysicsCollision::get_others);
  ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "others", PROPERTY_HINT_ARRAY_TYPE,
                            "Node3D"),
               "set_others", "get_others");

  ClassDB::bind_method(D_METHOD("has_normal", "direction", "threshold"),
                       &PhysicsCollision::has_normal);
  ClassDB::bind_method(D_METHOD("get_normal", "direction", "threshold"),
                       &PhysicsCollision::get_normal);
}

bool PhysicsCollision::has_normal(const Vector3 &p_direction,
                                  float p_threshold) const {
  for (int i = 0; i < normals.size(); i++) {
    Vector3 normal = normals[i];
    if (normal.dot(p_direction) > p_threshold) {
      return true;
    }
  }
  return false;
}

// Returns null (empty Variant) when nothing matches, like the GDScript version.
Variant PhysicsCollision::get_normal(const Vector3 &p_direction,
                                     float p_threshold) const {
  for (int i = 0; i < normals.size(); i++) {
    Vector3 normal = normals[i];
    if (normal.dot(p_direction) > p_threshold) {
      return normal;
    }
  }
  return Variant();
}

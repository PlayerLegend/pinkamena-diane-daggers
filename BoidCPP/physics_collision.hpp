#pragma once

#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/packed_vector3_array.hpp>
#include <godot_cpp/variant/typed_array.hpp>
#include <godot_cpp/variant/variant.hpp>
#include <godot_cpp/variant/vector3.hpp>

namespace godot {

class PhysicsCollision : public RefCounted {
  GDCLASS(PhysicsCollision, RefCounted)

public:
  // Public so PhysicsCharacter can fill them directly without going through the
  // binding layer.
  Vector3 motion;
  Vector3 normal_total;
  PackedVector3Array normals;
  Vector3 ground_normal;
  TypedArray<Node3D> others;

protected:
  static void _bind_methods();

public:
  void set_motion(const Vector3 &p_motion) { motion = p_motion; }
  Vector3 get_motion() const { return motion; }

  void set_normal_total(const Vector3 &p_normal_total) {
    normal_total = p_normal_total;
  }
  Vector3 get_normal_total() const { return normal_total; }

  void set_normals(const PackedVector3Array &p_normals) { normals = p_normals; }
  PackedVector3Array get_normals() const { return normals; }

  void set_ground_normal(const Vector3 &p_ground_normal) {
    ground_normal = p_ground_normal;
  }
  Vector3 get_ground_normal() const { return ground_normal; }

  void set_others(const TypedArray<Node3D> &p_others) { others = p_others; }
  TypedArray<Node3D> get_others() const { return others; }

  bool has_normal(const Vector3 &p_direction, float p_threshold) const;
  Variant get_normal(const Vector3 &p_direction, float p_threshold) const;
};

} // namespace godot

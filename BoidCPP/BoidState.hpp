#pragma once
#include "BoidType.hpp"
#include <godot_cpp/classes/material.hpp>
#include <godot_cpp/classes/mesh.hpp>
#include <godot_cpp/classes/ref_counted.hpp>

namespace godot {
class BoidState : public RefCounted {
  GDCLASS(BoidState, RefCounted)

public:
  Ref<BoidType> type;
  int health = 0;
  Vector3 velocity;
  Transform3D transform;
  float flash;
  static void _bind_methods();

#define BOID_PROP(T, N)                                                        \
  void set_##N(T v) { N = v; }                                                 \
  T get_##N() const { return N; }

  BOID_PROP(Ref<BoidType>, type)
  BOID_PROP(int, health)
  BOID_PROP(Vector3, velocity)
  BOID_PROP(Transform3D, transform)
  BOID_PROP(float, flash)
#undef BOID_PROP
};
} // namespace godot

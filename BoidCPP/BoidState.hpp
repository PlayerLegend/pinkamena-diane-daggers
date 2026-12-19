#pragma once
#include "BoidType.hpp"
#include <godot_cpp/classes/material.hpp>
#include <godot_cpp/classes/mesh.hpp>
#include <godot_cpp/classes/ref_counted.hpp>

namespace BoidSim {
class BoidState : public godot::RefCounted {

  GDCLASS(BoidState, RefCounted)

public:
  godot::Ref<BoidSim::BoidType> type;
  int health = 0;
  godot::Vector3 velocity;
  godot::Transform3D transform;
  float flash;
  static void _bind_methods();

#define BOID_PROP(T, N)                                                        \
  void set_##N(T v) { N = v; }                                                 \
  T get_##N() const { return N; }

  BOID_PROP(godot::Ref<BoidType>, type)
  BOID_PROP(int, health)
  BOID_PROP(godot::Vector3, velocity)
  BOID_PROP(godot::Transform3D, transform)
  BOID_PROP(float, flash)
#undef BOID_PROP
};
} // namespace BoidSim

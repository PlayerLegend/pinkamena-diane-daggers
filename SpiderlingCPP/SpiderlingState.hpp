#pragma once
#include <godot_cpp/classes/material.hpp>
#include <godot_cpp/classes/mesh.hpp>
#include <godot_cpp/classes/ref_counted.hpp>

namespace godot {
class SpiderlingState : public RefCounted {
  GDCLASS(SpiderlingState, RefCounted)

public:
  int health = 0;
  Vector3 velocity;
  Transform3D transform;
  Ref<Mesh> mesh;
  static void _bind_methods();
  size_t mm_alloc = 0;
  size_t mm_visible = 0;

#define PROP(T, N)                                                             \
  void set_##N(T v) { N = v; }                                                 \
  T get_##N() const { return N; }

  PROP(int, health)
  PROP(Vector3, velocity)
  PROP(Transform3D, transform)
  PROP(Ref<Mesh>, mesh)
#undef PROP
};
} // namespace godot

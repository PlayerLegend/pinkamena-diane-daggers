#pragma once

#include <godot_cpp/classes/material.hpp>
#include <godot_cpp/classes/mesh.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/packed_scene.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/script.hpp>
#include <godot_cpp/variant/typed_array.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

namespace godot {
class CentipedeConfig : public Resource {
  GDCLASS(CentipedeConfig, Resource)

public:
  int count;
  Ref<Mesh> mesh;
  Ref<Material> material;
  Ref<PackedScene> scene;

#define PROP(T, N)                                                             \
  void set_##N(T v) { N = v; }                                                 \
  T get_##N() const { return N; }

  PROP(int, count)
  PROP(Ref<Mesh>, mesh)
  PROP(Ref<Material>, material)
  PROP(Ref<PackedScene>, scene)

#undef PROP

  static void _bind_methods();
};
} // namespace godot

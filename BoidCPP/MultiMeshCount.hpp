#pragma once

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/multi_mesh.hpp>
#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <unordered_map>
#include <vector>

namespace godot {

class MultiMeshCount : public MultiMesh {

  GDCLASS(MultiMeshCount, MultiMesh)

  size_t alloc = 0;
  size_t count = 0;

  bool should_grow = true;

public:
  void push(Transform3D t, Color custom);

  void end_frame();

  void init();

  static void _bind_methods();
};

class MultiMeshCountInstance3D : public MultiMeshInstance3D {
  GDCLASS(MultiMeshCountInstance3D, MultiMeshInstance3D)

public:
  void _notification(int p_what);
  static void _bind_methods();
};

class MultiMeshUser3D : public Node3D {

  GDCLASS(MultiMeshUser3D, Node3D);

  Ref<MultiMeshCount> multimesh;

  Color custom;

public:
  void set_multimesh(const Ref<MultiMeshCount> &p_multimesh) {
    multimesh = p_multimesh;
  }

  Ref<MultiMeshCount> get_multimesh() const { return multimesh; }

  void set_custom(const Color &p_custom) { custom = p_custom; }

  Color get_custom() const { return custom; }

  void _notification(int p_what);

  static void _bind_methods();
};

class MultiMeshCountManager : public Node {

  GDCLASS(MultiMeshCountManager, Node);

  TypedArray<MultiMeshCount> multimeshes;

  void create_instances();

public:
  void set_multimeshes(const TypedArray<MultiMeshCount> &p_multimeshes) {
    multimeshes = p_multimeshes;
  }

  TypedArray<MultiMeshCount> get_multimeshes() const { return multimeshes; }

  void _notification(int p_what);

  static void _bind_methods();
};

} // namespace godot

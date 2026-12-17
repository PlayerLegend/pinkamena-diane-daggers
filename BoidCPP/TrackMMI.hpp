#pragma once

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/multi_mesh.hpp>
#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <unordered_map>
#include <vector>

namespace godot {

class MMITarget : public Node3D {

  GDCLASS(MMITarget, Node3D)

public:
  Color mm_custom = Color{};
  int mm_index = 0;

  Color get_mm_custom() { return mm_custom; }
  void set_mm_custom(const Color &val) { mm_custom = val; }

  int get_mm_index() { return mm_index; }
  void set_mm_index(int val) { mm_index = val; }

  static void _bind_methods();
};

class MMITracker : public Node {
  GDCLASS(MMITracker, Node)

  using Instance = uint64_t;

  std::vector<Instance> instances;
  TypedArray<MultiMesh> meshes;

  struct MeshMMI {
    Ref<MultiMesh> mm;
    MultiMeshInstance3D *mmi;
    uint32_t visible = 0;
    uint32_t allocated = 0;

    MeshMMI(Node *parent, Ref<MultiMesh> p_mm) : mm(p_mm) {
      mmi = memnew(MultiMeshInstance3D);
      mmi->set_multimesh(mm);
      parent->add_child(mmi);
    }

    ~MeshMMI() {
      if (mmi)
        mmi->queue_free();
    }

    MeshMMI(const MeshMMI &) = delete;
    MeshMMI &operator=(const MeshMMI &) = delete;

    MeshMMI(MeshMMI &&o) noexcept
        : mm(std::move(o.mm)), mmi(o.mmi), visible(o.visible),
          allocated(o.allocated) {
      o.mmi = nullptr;
    }

    MeshMMI &operator=(MeshMMI &&o) noexcept {
      if (this != &o) {
        if (mmi)
          mmi->queue_free();
        mm = std::move(o.mm);
        mmi = o.mmi;
        visible = o.visible;
        allocated = o.allocated;
        o.mmi = nullptr;
      }
      return *this;
    }
  };

  std::vector<MeshMMI> mesh_mmi;

  // bool did_init = false;

public:
  TypedArray<MultiMesh> get_meshes() { return meshes; }
  void set_meshes(const TypedArray<MultiMesh> &val);

  void track(MMITarget *target);

  void track_recursive(Node *target);

  void _process(double) override;

  static void _bind_methods();
};

} // namespace godot

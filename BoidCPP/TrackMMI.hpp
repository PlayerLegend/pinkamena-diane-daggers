#pragma once

#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <unordered_map>
#include <vector>

namespace godot {
class MMITarget : public Node3D {

  GDCLASS(MMITarget, Node3D)

public:
  Color mmi_custom = Color{};

  Color get_mmi_custom() { return mmi_custom; };
  void set_mmi_custom(const Color &val) { mmi_custom = val; }

  static void _bind_methods();
};

class MMITracker : public MultiMeshInstance3D {
  GDCLASS(MMITracker, MultiMeshInstance3D)

  using Instance = uint64_t;
  std::vector<Instance> instances;

  bool did_init = false;

public:
  void track(MMITarget *target);

  void _process(double) override;

  static void _bind_methods();
};

} // namespace godot

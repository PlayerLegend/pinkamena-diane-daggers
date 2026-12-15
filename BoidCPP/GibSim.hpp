#pragma once

#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <unordered_map>
#include <vector>

namespace godot {
class GibSim : public MultiMeshInstance3D {
  GDCLASS(GibSim, MultiMeshInstance3D)

  struct GibState {
    Vector3 position;
    Vector3 velocity;
    Quaternion rotation;
    Quaternion avelocity;
  };

  static constexpr size_t MAX_GIBS = 128;

  std::array<GibState, MAX_GIBS> gibs;
  size_t gib_count = 0;

  bool did_init = false;
  int init_frames = 5;

  void _init_mm();

public:
  void create_gib(Vector3 position, Vector3 velocity);

  void _process(double) override;

  static void _bind_methods();
};

} // namespace godot

#pragma once

#include "MultiMeshCount.hpp"
#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <unordered_map>
#include <vector>

namespace godot {
class GibSim : public Node {
  GDCLASS(GibSim, Node)

  struct GibState {
    Vector3 position;
    Vector3 velocity;
    Quaternion rotation;
    Quaternion avelocity;
  };

  static constexpr size_t MAX_GIBS = 128;

  Ref<MultiMeshCount> multimesh;

  std::array<GibState, MAX_GIBS> gibs;
  size_t gib_count = 0;

public:
  void create_gib(Vector3 position, Vector3 velocity);

  void _process(double) override;

  static void _bind_methods();

  void set_multimesh(const Ref<MultiMeshCount> &p_multimesh) {
    multimesh = p_multimesh;
  }

  Ref<MultiMeshCount> get_multimesh() const { return multimesh; }
};

} // namespace godot

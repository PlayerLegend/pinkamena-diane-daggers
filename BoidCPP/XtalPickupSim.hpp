#pragma once

#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <unordered_map>
#include <vector>

#include "../SpiderlingCPP/SpatialHashPlane.hpp"

namespace godot {
class XtalPickupSim : public MultiMeshInstance3D {
  GDCLASS(XtalPickupSim, MultiMeshInstance3D)

  static constexpr size_t MAX_XTALS = 128;

  using SpatialHash = SpatialHashPlaneID<MAX_XTALS, 32>;

  SpatialHash spatial_hash;

  struct XtalState {
    Vector3 velocity;
    Quaternion rotation;
  };

  std::array<XtalState, MAX_XTALS> xtals;
  size_t xtal_count = 0;

  bool did_init = false;
  int init_frames = 5;
  uint64_t physics_frame = 0;
  std::vector<Vector3> players;
  std::vector<Vector3> spiders;

  void _init_mm();
  void _erase_move(int to, int from);

public:
  void insert(Transform3D);
  void erase(int);

  void _process(double) override;

  void _physics_process(double delta) override;

  static void _bind_methods();
};

} // namespace godot

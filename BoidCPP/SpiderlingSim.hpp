#pragma once

#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/variant/typed_array.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include "SpatialHashPlane.hpp"

namespace godot {
static constexpr std::size_t MAX_SPIDERLINGS = 200;
static constexpr float SPIDERLING_HIT_RADIUS = 0.374;
static constexpr float SPIDERLING_SPEED = 8.0;

class SpiderlingSim : public MultiMeshInstance3D {
  GDCLASS(SpiderlingSim, MultiMeshInstance3D)

  using SpatialHash = SpatialHashPlaneID<MAX_SPIDERLINGS, 128>;

  using NodeID = SpatialHash::NodeID;

  SpatialHash spatial_hash;

  std::array<float, MAX_SPIDERLINGS> walk_time;
  std::array<Vector3, MAX_SPIDERLINGS> velocity;
  std::array<float, MAX_SPIDERLINGS> flash;
  std::array<uint8_t, MAX_SPIDERLINGS> health;

  size_t spiderling_count = 0;

  Transform3D get_spiderling_transform(NodeID spiderling) {
    Vector3 dir = velocity[spiderling];

    if (dir.is_zero_approx())
      dir = Vector3{1, 0, 0};

    return Transform3D{Basis::looking_at(dir),
                       spatial_hash.position[spiderling]};
  }

  void _erase_move(int to, int from);
  void _init_mm();

  int init_frames = 5;

  uint64_t physics_frame = 0;

  bool did_init = false;

  void erase(NodeID);

  std::vector<Vector3> chase_targets;

public:
  void _process(double delta) override;
  void _physics_process(double delta) override;

  void create_spiderling(Vector3 position);

  bool raycast_attack(Vector3 origin, Vector3 direction);

  static void _bind_methods();
};
} // namespace godot

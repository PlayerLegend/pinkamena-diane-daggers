#pragma once

#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <vector>

#include "SpatialHashPlane.hpp"

namespace godot {
class XtalPickupPlayer : public Node3D {
  GDCLASS(XtalPickupPlayer, Node3D);

public:
  float attract_force = 1.0;

  int xtals = 0;

  void set_attract_force(float f) { attract_force = f; }
  float get_attract_force() { return attract_force; }

  void set_xtals(int x) { xtals = x; }
  int get_xtals() { return xtals; }

  static void _bind_methods();

  void _ready() override;
};

class XtalPickupSpider : public Node3D {
  GDCLASS(XtalPickupSpider, Node3D);

public:
  int xtals = 0;

  void set_xtals(int x) { xtals = x; }
  int get_xtals() { return xtals; }

  static void _bind_methods();
  void _ready() override;
};

class XtalPickupSim : public MultiMeshInstance3D {
  GDCLASS(XtalPickupSim, MultiMeshInstance3D)

  static constexpr size_t MAX_XTALS = 128;

  using SpatialHash = SpatialHashPlaneID<uint8_t, MAX_XTALS, 32>;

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

  struct Player {
    Vector3 position;
    float force;
  };

  std::vector<Player> players;
  std::vector<Vector3> spiders;

  void _init_mm();
  void _erase_move(int to, int from);

  void _get_players(std::vector<Player> &result, SceneTree *tree);
  void _get_spiders(std::vector<Vector3> &result, SceneTree *tree);
  const Player *_get_nearest_player(const Vector3 &position);
  const Vector3 *_get_nearest_spider(const Vector3 &position);

public:
  void insert(Transform3D);
  void erase(int);

  int absorb(Vector3 pos, float radius);

  void _process(double) override;

  void _physics_process(double delta) override;

  static void _bind_methods();
};

} // namespace godot

#pragma once

#include "BoidNearest.hpp"
#include "BoidSound.hpp"
#include "BoidSpatialHash.hpp"
#include "BoidState.hpp"
#include "BoidType.hpp"

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/variant/typed_array.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

namespace godot {
class BoidSim : public Node {
  GDCLASS(BoidSim, Node)

private:
  uint32_t tick = 0;

  using NodeID = BoidFlockSpatialHash::NodeID;

  size_t boid_flock_type_id = -1;
  BoidFlockSpatialHash *boid_flock = nullptr;
  Ref<BoidType> boid_type;

  int max_boids = 0;

  std::vector<Vector3> a_steering;
  std::vector<bool> a_processed;
  std::vector<Quaternion> a_rotation;
  std::vector<float> a_flash;
  std::vector<uint8_t> a_health;
  bool a_processed_flag = false;

  NodeSound<NodeID, 4> sound;

  size_t flock_iteration = 0;
  using FlockPriority = NodeNearestGroup<NodeID, 8>;
  FlockPriority flock_priority;

  std::vector<Vector3> chase_target_position;
  std::vector<Vector3> chase_target_direction;
  void collect_chase_targets();

  Vector3 camera_position;
  void collect_camera_position();

  void _tick_audio();

  void _apply_damage();
  void _reap_boids();

  void _compute_steering();
  void _compute_boid_steering(const BoidType &type,
                              BoidFlockSpatialHash::Type &flock,
                              const BoidFlockSpatialHash::Type::Sums &sums,
                              BoidFlockSpatialHash::Type::State state,
                              NodeID boid);

  void _compute_transforms(double delta);

  std::vector<Vector3> _get_group_positions(const String &name);
  void _sum_avoidance_push();

public:
  void _notification(int p_what);

  // flock

  void set_boid_flock(BoidFlockSpatialHash *v) {
    if (!boid_flock || Engine::get_singleton()->is_editor_hint())
      boid_flock = v;
    else
      UtilityFunctions::push_warning("Flock is already set!");
  }

  BoidFlockSpatialHash *get_boid_flock() { return boid_flock; }

  // boid type

  void set_boid_type(Ref<BoidType> t) {
    if (!boid_type.is_valid() || Engine::get_singleton()->is_editor_hint())
      boid_type = t;
    else
      UtilityFunctions::push_warning("BoidType is already set!");
  }

  Ref<BoidType> get_boid_type() { return boid_type; };

  // max boids

  void set_max_boids(int v) {
    if (!max_boids || Engine::get_singleton()->is_editor_hint())
      max_boids = v;
    else
      UtilityFunctions::push_warning("Max boids is already set!");
  }

  int get_max_boids() { return max_boids; }

  // boid lifetime

  int add_boid(Transform3D, Vector3 velocity, int health);

  void remove(int boid);

  void clear();

  // physics

  bool attack(const Vector3 &begin, const Vector3 &end, int damage);
  bool is_hit(const Vector3 &position, float radius);
  void free_radius(const Vector3 &position, float radius);

  // state

  Ref<BoidState> get_state(int);

  void set_state(int, Ref<BoidState>);

  // sim lifetime

  BoidSim();

  ~BoidSim();

protected:
  static void _bind_methods();
};
} // namespace godot

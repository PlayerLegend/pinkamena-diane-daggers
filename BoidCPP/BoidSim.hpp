#pragma once

#include "BoidArrays.hpp"
#include "BoidDefs.hpp"
#include "BoidMMI.hpp"
#include "BoidType.hpp"
#include "FlockingSum.hpp"

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/variant/typed_array.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

namespace godot {
class BoidSim : public Node {
  GDCLASS(BoidSim, Node)

private:
  FlockingSum flocking_sum;
  uint32_t tick = 0;
  std::array<Vector3, MAX_BOIDS> avoid_push = {};

public:
  int add_boid(int type_index, Transform3D, Vector3 velocity, int health);

  void remove(int boid);

  void clear();

  int raycast(Vector3 origin, Vector3 direction);
  PackedInt32Array get_boids_in_near_radius(Vector3 position, float radius);

private:
  void _apply_types();

protected:
  static void _bind_methods();

public:
  size_t boid_iteration_counter;
  BoidArrays arrays;
  // BoidArrays *boid_arrays = nullptr;
  // void set_boid_arrays(BoidArrays *p);
  // BoidArrays *get_boid_arrays() const { return boid_arrays; }

  BoidMMI *boid_mmi = nullptr;
  void set_boid_mmi(BoidMMI *p);
  BoidMMI *get_boid_mmi() const { return boid_mmi; }

  TypedArray<BoidType> types;
  void set_types(TypedArray<BoidType> t);
  TypedArray<BoidType> get_types() const { return types; }

  int get_type_index(BoidType *type) const;

private:
  Vector3 _get_chase_steering(BoidID boid, Ref<BoidType> type,
                              const std::vector<Vector3> &targets);

  void _compute_steering();

  void _compute_transforms(double delta);
  void _tick(double delta);

  std::vector<Vector3> _get_chase_target_positions();
  std::vector<Vector3> _get_avoid_target_positions();
  void _sum_avoidance_push();

public:
  BoidSim();
  ~BoidSim();

  void _physics_process(double delta) override;
  void _process(double delta) override;

  int get_health(int boid) {
    if (arrays.boid_is_valid(boid))
      return arrays.health[boid];
    return 0;
  }

  void set_health(int boid, int health) {
    if (arrays.boid_is_valid(boid))
      arrays.health[boid] = health;
  }

  void set_flash(int boid, double flash_time);
};
} // namespace godot

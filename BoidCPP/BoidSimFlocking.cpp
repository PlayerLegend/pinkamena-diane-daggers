#include "BoidSim.hpp"

#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/core/class_db.hpp>

using namespace godot;

Vector3 _steer_towards(Vector3 have_vel, Vector3 wishdir, float wishspeed) {
  // reynolds steering
  if (wishdir.is_zero_approx())
    return Vector3{};
  return wishdir.normalized() * wishspeed - have_vel;
}

Vector3 _get_separation(BoidArrays &arrays, BoidID boid, const BoidType *type,
                        const std::vector<BoidID> &nearby) {
  Vector3 push_separation = Vector3{};

  Vector3 boid_pos = arrays.get_transform(boid).origin; // p.pos[boid];

  // NearbyLookup &nearby_lookup = boid_arrays->get_nearby_lookup();

  int count = 0;

  // NearbyLookup::Results results(nearby_lookup, boid_pos);

  // BoidID other;

  // while ((other = results.next()) < MAX_BOIDS)
  for (auto other : nearby) {
    if (other == boid)
      continue;

    Vector3 offset =
        boid_pos - arrays.get_transform(other).origin; // p.pos[other];
    float dist2 = offset.length_squared();

    if (dist2 < BOID_SEPARATION_SQUARED && dist2 > 0.01)
      push_separation += offset / dist2;

    count++;
    if (count > 12)
      break;
  }

  return _steer_towards(arrays.vel(boid), push_separation, type->max_speed);
}

Vector3 _get_alignment(BoidArrays &arrays, BoidID boid, const BoidType *type,
                       const std::vector<BoidID> &nearby) {
  Vector3 velocity_sum;
  for (auto other : nearby) {
    if (other != boid)
      velocity_sum += arrays.vel(other);
  }
  velocity_sum /= (double)nearby.size();

  return _steer_towards(arrays.vel(boid), velocity_sum, type->max_speed);
}

Vector3 _get_cohesion(BoidArrays &arrays, BoidID boid, const BoidType *type,
                      const std::vector<BoidID> &nearby) {
  Vector3 position_sum;
  int count = 0;

  for (auto other : nearby) {
    if (other == boid)
      continue;
    position_sum += arrays.get_transform(other).origin;
    count++;
  }

  if (count == 0)
    return Vector3{};

  Vector3 centroid = position_sum / (double)count;

  return _steer_towards(arrays.vel(boid),
                        centroid - arrays.get_transform(boid).origin,
                        type->max_speed);
}

std::vector<Vector3> BoidSim::_get_avoid_target_positions() {
  std::vector<Vector3> result;

  TypedArray<Node> avoid_targets =
      get_tree()->get_nodes_in_group("avoid_targets");

  for (auto node : avoid_targets) {
    Node3D *node_3d = Object::cast_to<Node3D>(node);

    if (node_3d)
      result.push_back(node_3d->get_global_position());
  }

  return result;
}

std::vector<Vector3> BoidSim::_get_chase_target_positions() {
  std::vector<Vector3> result;

  TypedArray<Node> chase_targets =
      get_tree()->get_nodes_in_group("chase_targets");

  for (auto node : chase_targets) {
    Node3D *node_3d = Object::cast_to<Node3D>(node);

    if (node_3d)
      result.push_back(node_3d->get_global_position());
  }

  return result;
}

Vector3 _get_boid_pass_steering(const std::vector<BoidID> &nearby,
                                BoidArrays &arrays, BoidID boid,
                                const BoidType *type) {
  // FlockingSum::Sum sum = flocking_sum.get_sum(p.pos[boid]);

  Vector3 separation = _get_separation(arrays, boid, type, nearby);
  Vector3 alignment = _get_alignment(arrays, boid, type, nearby);
  Vector3 cohesion = _get_cohesion(arrays, boid, type, nearby);

  return separation * type->weight_separation +
         alignment * type->weight_alignment + cohesion * type->weight_cohesion;
}

void BoidSim::_sum_avoidance_push() {
  std::vector<BoidID> results_array;

  for (auto avoid_position : _get_avoid_target_positions()) {
    arrays.get_nearby(results_array, avoid_position, BOID_AVOIDANCE_RADIUS);
    for (auto boid : results_array) {
      Vector3 offset = arrays.pos(boid) - avoid_position;
      float dist2 = offset.length_squared();

      if (dist2 < BOID_AVOIDANCE_RADIUS_SQUARED && dist2 > 0.01)
        avoid_push[boid] += offset / dist2;
    }
  }
}

void BoidSim::_compute_steering() {
  std::vector<Vector3> chase_targets = _get_chase_target_positions();

  std::vector<BoidID> nearby;

  // NearbyLookup &nearby_lookup = boid_arrays->get_nearby_lookup();

  _sum_avoidance_push();

  for (size_t type_index = 0, type_max = arrays.get_type_count();
       type_index < type_max; type_index++) {
    BoidArrays::Region region(arrays, type_index);

    if (!region.type)
      continue;

    int iterations = region.count;
    int iterations_limit = 200;
    if (iterations > iterations_limit)
      iterations = iterations_limit;

    float floor =
        region.type->floor_height + region.type->radius_collision * 2.0;

    float ceiling = region.type->ceiling_height;

    for (int i = 0; i < iterations; i++) {
      BoidID boid = region.get_boid();

      Vector3 boid_pos = arrays.pos(boid);
      const Vector3 &boid_vel = arrays.vel(boid);

      arrays.get_nearby(nearby, boid_pos, BOID_NEIGHBOR_RADIUS);

      Vector3 steer_flock =
          _get_boid_pass_steering(nearby, arrays, boid, region.type);
      Vector3 steer_chase =
          _get_chase_steering(boid, region.type, chase_targets);
      Vector3 steer_avoid =
          _steer_towards(boid_vel, avoid_push[boid], region.type->max_speed) *
          region.type->weight_avoidance;
      avoid_push[boid] = Vector3{};

      float height = boid_pos.y;

      Vector3 &steering = arrays.steering(boid);

      steering = steer_flock + steer_chase + steer_avoid;

      if (height < floor)
        steering +=
            _steer_towards(boid_vel, Vector3{0, 1, 0}, region.type->max_speed) *
            region.type->weight_floor;

      if (height > ceiling)
        steering += _steer_towards(boid_vel, Vector3{0, -1, 0},
                                   region.type->max_speed) *
                    region.type->weight_ceiling;
    }
  }
}

static bool _get_nearest_chase_target(Vector3 &out, Vector3 self,
                                      const std::vector<Vector3> &targets) {
  bool result = false;
  float best = INFINITY;

  for (auto pos : targets) {
    float dist = self.distance_squared_to(pos);
    if (dist < best) {
      best = dist;
      out = pos;
      result = true;
    }
  }

  return result;
}

Vector3 BoidSim::_get_chase_steering(BoidID boid, const BoidType *type,
                                     const std::vector<Vector3> &targets) {
  Vector3 target;
  Vector3 pos = arrays.pos(boid);
  if (_get_nearest_chase_target(target, pos, targets)) {
    return _steer_towards(arrays.vel(boid), target - pos, type->max_speed) *
           type->weight_chase;
  } else {
    return Vector3{};
  }
}

Basis _look_rotation(const Vector3 &direction,
                     const Vector3 &up = Vector3(0, 1, 0)) {
  Vector3 dir = direction.normalized();

  if (dir.is_zero_approx()) {
    return Quaternion();
  }

  Vector3 safe_up = up;
  if (Math::abs(dir.dot(up.normalized())) > 0.9999f) {
    safe_up = Vector3(1, 0, 0);
  }

  return Basis::looking_at(dir, safe_up);
}

void BoidSim::_compute_transforms(double delta) {

  if (!boid_mmi)
    return;

  for (size_t type_index = 0; type_index < arrays.get_type_count();
       type_index++) {
    BoidArrays::Region region(arrays, type_index);

    if (!region.type)
      continue;

    boid_mmi->start_type(type_index);

    for (int boid = region.begin; boid < region.end; boid++) {

      Transform3D boid_xform = arrays.get_transform(boid);
      Vector3 &boid_vel = arrays.vel(boid);
      Vector3 new_velocity =
          boid_vel +
          arrays.steering(boid).limit_length(region.type->max_force) * delta;

      float height = boid_xform.origin.y;

      if (height < region.type->floor_height + region.type->radius_collision &&
          new_velocity.y < 0)
        new_velocity.y = 0.1;

      float speed = new_velocity.length();

      Vector3 dir;
      if (speed > 0.001f)
        dir = new_velocity / speed;
      else
        dir = -boid_xform.basis.get_column(2);

      new_velocity = dir * Math::clamp(speed, region.type->min_speed,
                                       region.type->max_speed);

      boid_vel = new_velocity;

      Vector3 new_pos = boid_xform.origin + new_velocity * delta;

      Basis wish_rotation = _look_rotation(new_velocity);

      const float turn_slerp_fac =
          1.0f - Math::exp(-region.type->turn_rate * (float)delta);

      Basis new_rotation =
          boid_xform.basis.slerp(wish_rotation, turn_slerp_fac);
      Transform3D new_transform(new_rotation, new_pos);

      arrays.set_transform(boid, new_transform);

      boid_mmi->set_transform(new_transform);
    }

    boid_mmi->finish_type(type_index);
  }
}

void BoidSim::_tick(double delta) {

  tick++;
  // if (tick % 10 == 0)
  // boid_arrays->set_flocking_sums(flocking_sum);

  _compute_steering();
  _compute_transforms(delta);
}

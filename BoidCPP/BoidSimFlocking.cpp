#include "BoidSim.hpp"

#include <algorithm>
#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/core/class_db.hpp>

using namespace godot;

Vector3 _steer_towards(Vector3 have_vel, Vector3 wishdir, float wishspeed) {

  return wishdir.normalized() * wishspeed;

  // reynolds steering
  // if (wishdir.is_zero_approx())
  //   return Vector3{};
  // return wishdir.normalized() * wishspeed - have_vel;
}

Vector3 _get_separation(BoidArrays &arrays, BoidID boid, Ref<BoidType> type,
                        const std::vector<BoidID> &nearby) {
  Vector3 push_separation = Vector3{};

  Vector3 boid_pos = arrays.pos[boid]; // p.pos[boid];

  int count = 0;

  for (auto other : nearby) {
    if (other == boid)
      continue;

    Vector3 offset = boid_pos - arrays.pos[other]; // p.pos[other];
    float dist2 = offset.length_squared();

    if (dist2 < BOID_SEPARATION_SQUARED && dist2 > 0.01)
      push_separation += offset / dist2;

    count++;
    if (count > 12)
      break;
  }

  return _steer_towards(arrays.vel[boid], push_separation, type->max_speed);
}

Vector3 _get_alignment(BoidArrays &arrays, BoidID boid, Ref<BoidType> type,
                       const std::vector<BoidID> &nearby) {
  Vector3 velocity_sum;

  for (auto other : nearby) {
    if (other != boid)
      velocity_sum += arrays.vel[other];
  }

  return _steer_towards(arrays.vel[boid], velocity_sum, type->max_speed);
}

Vector3 _get_cohesion(BoidArrays &arrays, BoidID boid, Ref<BoidType> type,
                      const std::vector<BoidID> &nearby) {
  Vector3 position_sum;
  int count = 0;

  for (auto other : nearby) {
    if (other == boid)
      continue;
    position_sum += arrays.pos[other];
    count++;
  }

  if (count == 0)
    return Vector3{};

  Vector3 centroid = position_sum / (double)count;

  return _steer_towards(arrays.vel[boid], centroid - arrays.pos[boid],
                        type->max_speed);
}

struct BoidTarget {
  Vector3 position;
  Vector3 direction;
};

static Camera3D *find_camera(Node *node) {
  if (!node)
    return nullptr;

  if (Camera3D *cam = Object::cast_to<Camera3D>(node))
    return cam;

  for (int i = 0; i < node->get_child_count(); i++)
    if (Camera3D *cam = find_camera(node->get_child(i)))
      return cam;

  return nullptr;
}

Vector3 get_camera_forward(Node *p_node) {
  Camera3D *cam = find_camera(p_node);
  if (!cam)
    return Vector3();

  return -cam->get_global_transform().basis.get_column(2);
}

std::vector<BoidTarget> _get_group_targets(Node *parent, const String &name) {
  std::vector<BoidTarget> result;

  TypedArray<Node> avoid_targets = parent->get_tree()->get_nodes_in_group(name);

  for (auto node : avoid_targets) {
    Node3D *node_3d = Object::cast_to<Node3D>(node);

    if (node_3d)
      result.push_back(BoidTarget{node_3d->get_global_position(),
                                  get_camera_forward(node_3d)});
  }

  return result;
}

std::vector<Vector3> BoidSim::_get_group_positions(const String &name) {
  std::vector<Vector3> result;

  TypedArray<Node> avoid_targets = get_tree()->get_nodes_in_group(name);

  for (auto node : avoid_targets) {
    Node3D *node_3d = Object::cast_to<Node3D>(node);

    if (node_3d)
      result.push_back(node_3d->get_global_position());
  }

  return result;
}

Vector3 _get_boid_pass_steering(const std::vector<BoidID> &nearby,
                                BoidArrays &arrays, BoidID boid,
                                Ref<BoidType> type) {

  Vector3 separation = _get_separation(arrays, boid, type, nearby);
  Vector3 alignment = _get_alignment(arrays, boid, type, nearby);
  Vector3 cohesion = _get_cohesion(arrays, boid, type, nearby);

  return separation * type->weight_separation +
         alignment * type->weight_alignment + cohesion * type->weight_cohesion;
}

void BoidSim::_sum_avoidance_push() {
  std::vector<BoidID> results_array;

  for (auto avoid_position : _get_group_positions("avoid_targets")) {
    arrays.get_nearby(results_array, avoid_position, BOID_AVOIDANCE_RADIUS);
    for (auto boid : results_array) {
      Vector3 offset = arrays.pos[boid] - avoid_position;
      float dist2 = offset.length_squared();

      if (dist2 < BOID_AVOIDANCE_RADIUS_SQUARED && dist2 > 0.01)
        avoid_push[boid] += offset / dist2;
    }
  }
}

static const BoidTarget *
_get_nearest_chase_target(Vector3 self,
                          const std::vector<BoidTarget> &targets) {
  const BoidTarget *result = nullptr;
  float best = INFINITY;

  for (auto &target : targets) {
    float dist = self.distance_squared_to(target.position);
    if (dist < best) {
      best = dist;
      result = &target;
    }
  }

  return result;
}

Vector3 _get_chase_steering(const BoidArrays &arrays, BoidID boid,
                            Ref<BoidType> type,
                            const std::vector<BoidTarget> &targets) {
  Vector3 pos = arrays.pos[boid];
  const BoidTarget *target = _get_nearest_chase_target(pos, targets);
  if (target) {
    if (type->cowardly) {

      Vector3 direction = target->position - pos;

      if (direction.is_zero_approx())
        return Vector3{};

      float distance = direction.length();
      direction /= distance;

      float chase_fac = (1.0 + direction.dot(target->direction)) / 2.0;

      Vector3 chase = _steer_towards(arrays.vel[boid], target->position - pos,
                                     type->max_speed) *
                      type->weight_chase;

      Vector3 cross_fac = target->direction.cross(direction);
      cross_fac.x = 0;
      cross_fac.z = 0;
      Vector3 flee_dir = cross_fac.cross(direction).normalized();
      // float flee_dist = 1.0 + Math::max(0.0f,
      // direction.dot(target->direction));

      Vector3 flee = _steer_towards(arrays.vel[boid],
                                    flee_dir - 0.9 * direction.normalized(),
                                    type->max_speed) *
                     type->weight_chase / (1.0 + distance / type->max_speed);

      return flee.lerp(chase, chase_fac);

    } else {
      return _steer_towards(arrays.vel[boid], target->position - pos,
                            type->max_speed) *
             type->weight_chase;
    }
  } else {
    return Vector3{};
  }
}

Vector3 _get_bounds_steering(BoidArrays &arrays, BoidID boid,
                             Ref<BoidType> type) {
  Vector3 dir = -arrays.pos[boid];

  dir.y = 0;

  float fac = Math::clamp<double>(dir.length() / type->max_speed, 0.0, 1.0);

  Vector3 tangent = dir.cross(Vector3(0, 1, 0)).normalized();

  float tdot = tangent.dot(arrays.vel[boid]);

  return _steer_towards(arrays.vel[boid], dir + tangent * tdot,
                        type->max_speed) *
         type->weight_bounds * fac;
}

void BoidSim::_compute_steering() {
  std::vector<BoidTarget> chase_targets =
      _get_group_targets(this, "chase_targets");

  std::vector<BoidID> nearby;

  _sum_avoidance_push();

  size_t boid_count = arrays.get_boid_count();
  size_t iter_count = std::min((size_t)200, boid_count);

  for (size_t i = 0; i < iter_count; i++) {
    BoidID boid = boid_iteration_counter++ % boid_count;

    Ref<BoidType> type = arrays.get_type(boid);

    if (!type.is_valid())
      continue;

    float target_height = type->floor_height + type->radius_collision * 2.0;

    float ceiling = type->ceiling_height;

    Vector3 boid_pos = arrays.pos[boid];
    const Vector3 &boid_vel = arrays.vel[boid];

    arrays.get_nearby(nearby, boid_pos, BOID_NEIGHBOR_RADIUS);

    Vector3 steer_flock = _get_boid_pass_steering(nearby, arrays, boid, type);
    Vector3 steer_chase =
        _get_chase_steering(arrays, boid, type, chase_targets);
    Vector3 steer_avoid =
        _steer_towards(boid_vel, avoid_push[boid], type->max_speed) *
        type->weight_avoidance;
    avoid_push[boid] = Vector3{};

    Vector3 steer_bounds = _get_bounds_steering(arrays, boid, type);

    float height = boid_pos.y;

    Vector3 &steering = arrays.steer[boid];

    steering = steer_flock + steer_chase + steer_avoid + steer_bounds;

    float height_fac = Math::abs(target_height - height);

    if (height < target_height)
      steering += _steer_towards(boid_vel, Vector3{0, 1, 0}, type->max_speed) *
                  type->weight_floor * height_fac;
    // else
    if (height > ceiling)
      steering += _steer_towards(boid_vel, Vector3{0, -1, 0}, type->max_speed) *
                  type->weight_ceiling * height_fac / type->radius_collision;
  }
}

Vector3 _velocity_accelerate(double delta, Vector3 current_velocity,
                             Vector3 wishdir, Vector3 forward,
                             Ref<BoidType> type) {
  auto fac = Math::max(0.0f, wishdir.dot(forward));
  const double wishspeed = Math::lerp(type->min_speed, type->max_speed, fac);

  const Vector3 wishvel = forward * wishspeed;

  const Vector3 delta_v = wishvel - current_velocity;
  const Vector3 accel_dir = delta_v.normalized();

  const double have_speed = accel_dir.dot(current_velocity);
  const double cap = Math::max((double)0, wishspeed - have_speed);

  const double add_speed =
      Math::min(cap, delta * wishspeed * type->acceleration);

  return current_velocity + accel_dir * add_speed;
}

Quaternion _look_rotation(const Vector3 &direction,
                          const Vector3 &up = Vector3(0, 1, 0)) {
  Vector3 dir = direction.normalized();

  if (dir.is_zero_approx()) {
    return Quaternion();
  }

  Vector3 safe_up = up;
  if (Math::abs(dir.dot(up.normalized())) > 0.9999f) {
    safe_up = Vector3(1, 0, 0);
  }

  Basis b = Basis::looking_at(dir, safe_up);
  return b.get_rotation_quaternion();
}

Quaternion _fix_roll(Quaternion q, Vector3 up, float speed) {
  Vector3 forward = q.xform(Vector3(0, 0, -1));
  Vector3 current_up = q.xform(Vector3(0, 1, 0));

  float roll_error_sin = current_up.cross(up).dot(forward);

  float half_angle = 0.5 * speed * roll_error_sin;

  Quaternion fix = Quaternion(forward.x * half_angle, forward.y * half_angle,
                              forward.z * half_angle, 1.0)
                       .normalized();

  return fix * q;
}

Quaternion _quaternion_look_toward(double delta, Vector3 wish_forward,
                                   Quaternion q, Ref<BoidType> type) {
  Vector3 up = q.xform(Vector3(0, 1, 0));
  Quaternion wish_rotation = _look_rotation(wish_forward, up);

  const float turn_slerp_fac = 1.0f - Math::exp(-type->turn_rate * delta);

  return q.slerp(wish_rotation, turn_slerp_fac);
}

Vector3 _get_accel_dir(const Vector3 &have_vel, const Vector3 &wishdir,
                       Ref<BoidType> type) {
  Vector3 wishvel = type->max_speed * wishdir;

  return (wishvel - have_vel).normalized();
}

void BoidSim::_compute_transforms(double delta) {
  for (size_t boid = 0, max = arrays.get_boid_count(); boid < max; boid++) {

    Ref<BoidType> type = arrays.get_type(boid);

    if (!type.is_valid())
      continue;

    Quaternion &boid_rot = arrays.rot[boid];
    Vector3 &boid_vel = arrays.vel[boid];
    const Vector3 &boid_steer = arrays.steer[boid];
    const Vector3 wishdir = boid_steer.normalized();

    boid_rot = _quaternion_look_toward(delta, wishdir, boid_rot, type);

    boid_rot = _fix_roll(boid_rot, Vector3(0, 1, 0), delta / 0.5);

    Vector3 forward = arrays.rot[boid].xform(Vector3(0, 0, -1));

    boid_vel = _velocity_accelerate(delta, boid_vel, wishdir, forward, type);

    float height = arrays.pos[boid].y;

    if (height < type->floor_height + type->radius_collision && boid_vel.y < 0)
      boid_vel.y = 0.1;

    arrays.set_pos(boid, arrays.pos[boid] + boid_vel * delta);

    mmi.set_transform(arrays.type_index[boid], arrays.flash[boid],
                      arrays.get_transform(boid));

    arrays.flash[boid] -= delta;
  }
}

void BoidSim::_tick_audio() {
  Camera3D *camera = get_viewport()->get_camera_3d();
  if (!camera)
    return;

  Vector3 player = camera->get_global_position();

  sound.process(player);
}

void BoidSim::_physics_process(double delta) {
  if (Engine::get_singleton()->is_editor_hint())
    return;
  _compute_steering();
  _tick_audio();
}

void BoidSim::_process(double delta) {
  if (Engine::get_singleton()->is_editor_hint())
    return;
  _compute_transforms(delta);
  mmi.finish_frame();
}

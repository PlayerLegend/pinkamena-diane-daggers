#include "BoidSim.hpp"
#include "BoidDir.hpp"
#include "BoidSim.hpp"
#include "BoidState.hpp"

#include <algorithm>
#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/core/class_db.hpp>

using namespace godot;

BoidSim::BoidSim() : sound(this) {}

BoidSim::~BoidSim() {}

static Vector3 _get_dir(const BoidType &type,                           //
                        const BoidFlockSpatialHash::Type::Sums &sums,   //
                        const BoidFlockSpatialHash::Type::State &state, //
                        const Vector3 *target_pos,                      //
                        const Vector3 *target_dir) {

  Vector3 dir = BoidDir::separation(type, sums.dir_to_centroid) +       //
                BoidDir::alignment(type, sums.velocity) +               //
                BoidDir::cohesion(type, sums.dir_to_centroid) +         //
                BoidDir::bounds(type, state.position, state.velocity) + //
                BoidDir::height(type, state.position, state.velocity) + //
                BoidDir::avoid(type, state.avoid);

  if (target_pos && target_dir)
    dir += BoidDir::chase(type, state.position, *target_pos, *target_dir);

  if (state.position.y < type.floor_height)
    dir.y = 10.0;
  else if (state.position.y < type.floor_height + 0.01)
    dir.y = 1.0;

  return dir;
}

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

static Vector3 get_camera_forward(Node *p_node) {
  Camera3D *cam = find_camera(p_node);
  if (!cam)
    return Vector3();

  return -cam->get_global_transform().basis.get_column(2);
}

void BoidSim::collect_chase_targets() {
  chase_target_position.clear();
  chase_target_direction.clear();

  TypedArray<Node> avoid_targets =
      get_tree()->get_nodes_in_group("chase_targets");

  for (auto node : avoid_targets) {
    Node3D *node_3d = Object::cast_to<Node3D>(node);

    if (node_3d) {
      chase_target_position.push_back(node_3d->get_global_position());
      chase_target_direction.push_back(get_camera_forward(node_3d));
    }
  }
}

void BoidSim::_compute_boid_steering(
    const BoidType &type, BoidFlockSpatialHash::Type &flock,
    const BoidFlockSpatialHash::Type::Sums &sums,
    BoidFlockSpatialHash::Type::State state, NodeID boid) {

  const Vector3 *target_pos =
      flock_priority.insert(chase_target_position, boid, state.position);

  const Vector3 *target_dir =
      target_pos
          ? &chase_target_direction[target_pos - chase_target_position.data()]
          : nullptr;

  a_steering[boid] = _get_dir(type, sums, state, target_pos, target_dir);

  state.avoid = Vector3{};
}
void BoidSim::_compute_steering() {

  if (!boid_type.is_valid())
    return;

  if (!boid_flock)
    return;

  BoidFlockSpatialHash::Type &flock =
      boid_flock->get_type_by_id(boid_flock_type_id);

  BoidType &type = **boid_type;

  collect_chase_targets();

  size_t boid_count = flock.size();
  size_t iter_count = std::min((size_t)100, boid_count);

  for (size_t i = 0; i < iter_count; i++) {
    NodeID boid = flock_iteration++ % boid_count;

    if (boid == 0) {
      flock_priority.refresh(chase_target_position, flock.get_positions(),
                             flock.size());
      a_processed_flag = !a_processed_flag;
    }

    if (a_processed[boid] == a_processed_flag)
      continue;

    a_processed[boid] = a_processed_flag;

    const BoidFlockSpatialHash::Type::Sums &sums = flock.get_sums(boid);
    BoidFlockSpatialHash::Type::State state = flock.get_state(boid);

    _compute_boid_steering(type, flock, sums, state, boid);

    sound.insert(boid, state.position);
  }

  flock_priority.refresh(chase_target_position, flock.get_positions(),
                         flock.size());

  for (size_t i = 0, count = flock_priority.size(); i < count; i++) {
    NodeID boid = flock_priority.get_node(i);

    a_processed[boid] = a_processed_flag;

    const BoidFlockSpatialHash::Type::Sums &sums = flock.get_sums(boid);
    BoidFlockSpatialHash::Type::State state = flock.get_state(boid);

    _compute_boid_steering(type, flock, sums, state, boid);

    sound.insert(boid, state.position);
  }
}

static float fnormalize(float x, float min, float max) {
  x = Math::clamp<float>(x, min, max);
  return (x - min) / (max - min);
}

Vector3 _velocity_friction(double delta, Vector3 current_velocity,
                           Vector3 wishdir, const BoidType &type) {

  float have_speed = current_velocity.dot(wishdir);

  Vector3 friction_velocity = current_velocity;
  if (have_speed > 0)
    friction_velocity -= wishdir * have_speed;

  Vector3 acceleration = -friction_velocity * type.friction;

  return current_velocity + acceleration * delta;
}

static Vector3 _velocity_accelerate(double delta, Vector3 current_velocity,
                                    Vector3 wishdir, Vector3 forward,
                                    const BoidType &type) {
  float fac = Math::max(0.0f, wishdir.dot(forward));

  fac = fnormalize(fac, type.chase_dot, 1.0);

  const double wishspeed = Math::lerp(type.min_speed, type.max_speed, fac);

  const Vector3 wishvel = forward * wishspeed;

  const Vector3 delta_v = wishvel - current_velocity;
  const Vector3 accel_dir = delta_v.normalized();

  const double have_speed = accel_dir.dot(current_velocity);
  const double cap = Math::max((double)0, wishspeed - have_speed);

  const double add_speed =
      Math::min(cap, delta * wishspeed * type.acceleration);

  return current_velocity + accel_dir * add_speed;
}

static Quaternion _look_rotation(const Vector3 &direction,
                                 const Vector3 &up = Vector3(0, 1, 0)) {

  if (direction.is_zero_approx()) {
    return Quaternion();
  }

  Vector3 safe_up = up;
  if (Math::abs(direction.dot(up.normalized())) > 0.9999f) {
    safe_up = Vector3(1, 0, 0);
  }

  Basis b = Basis::looking_at(direction, safe_up);
  return b.get_rotation_quaternion();
}

static Quaternion _fix_roll(Quaternion q, Vector3 up, float speed) {
  Vector3 forward = q.xform(Vector3(0, 0, -1));
  Vector3 current_up = q.xform(Vector3(0, 1, 0));

  float roll_error_sin = current_up.cross(up).dot(forward);

  float half_angle = 0.5 * speed * roll_error_sin;

  Quaternion fix = Quaternion(forward.x * half_angle, forward.y * half_angle,
                              forward.z * half_angle, 1.0)
                       .normalized();

  return fix * q;
}

static Quaternion _quaternion_look_toward(double delta, Vector3 wish_forward,
                                          Quaternion q, const BoidType &type) {
  Vector3 up = q.xform(Vector3(0, 1, 0));
  Quaternion wish_rotation = _look_rotation(wish_forward, up);

  const float turn_slerp_fac = 1.0f - Math::exp(-type.turn_rate * delta);

  return q.slerp(wish_rotation, turn_slerp_fac);
}

void BoidSim::_compute_transforms(double delta) {

  if (!boid_type.is_valid())
    return;

  if (!boid_flock)
    return;

  BoidFlockSpatialHash::Type &flock =
      boid_flock->get_type_by_id(boid_flock_type_id);

  BoidType &type = **boid_type;

  if (!type.mesh.is_valid())
    return;

  for (size_t i = 0, max = flock.size(); i < max; i++) {
    BoidFlockSpatialHash::Type::State state = flock.get_state(i);
    Quaternion &boid_rot = a_rotation[i];
    const Vector3 wishdir = a_steering[i].normalized();

    if (!wishdir.is_zero_approx()) {
      boid_rot = _quaternion_look_toward(delta, wishdir, boid_rot, type);
    }

    boid_rot = _fix_roll(boid_rot, Vector3(0, 1, 0), delta / 0.5);

    Vector3 forward = boid_rot.xform(Vector3(0, 0, -1));

    state.velocity =
        _velocity_accelerate(delta, state.velocity, wishdir, forward, type);
    state.velocity = _velocity_friction(delta, state.velocity, wishdir, type);

    float height = state.position.y;

    if (height < type.floor_height && state.velocity.y < 0)
      state.velocity.y = 0.1;

    flock.insert(i, state.position + state.velocity * delta);

    type.mesh->push(Transform3D{a_rotation[i], state.position},
                    Color{a_flash[i], 0, 0, 0});

    a_flash[i] = Math::max<float>(0.0f, a_flash[i] - delta);
  }
}

void BoidSim::collect_camera_position() {
  Camera3D *camera = get_viewport()->get_camera_3d();

  if (!camera)
    return;

  camera_position = camera->get_global_position();
}

void BoidSim::_tick_audio() {
  if (!boid_type.is_valid())
    return;

  if (!boid_flock)
    return;

  sound.set_position(camera_position);

  BoidFlockSpatialHash::Type &flock =
      boid_flock->get_type_by_id(boid_flock_type_id);

  collect_camera_position();
  sound.set_position(camera_position);
  sound.move_players(flock.get_positions(), flock.size());
}

// boid lifetime

int BoidSim::add_boid(Transform3D xform, Vector3 vel, int hp) {

  if (!boid_type.is_valid())
    return -1;

  if (!boid_flock)
    return -1;

  BoidFlockSpatialHash::Type &flock =
      boid_flock->get_type_by_id(boid_flock_type_id);

  NodeID result = flock.alloc(xform.origin, vel);

  if (!flock.is_valid(result))
    return -1;

  a_steering[result] = Vector3{};
  a_processed[result] = !a_processed_flag;
  a_rotation[result] = xform.basis.get_rotation_quaternion();
  a_flash[result] = 0;

  a_health[result] = hp > 0 ? hp : boid_type->health;

  return result;
}

void BoidSim::remove(int boid) {

  if (!boid_type.is_valid())
    return;

  if (!boid_flock)
    return;

  Ref<BoidState> state = get_state(boid);

  if (!state.is_valid())
    return;

  BoidFlockSpatialHash::Type &flock =
      boid_flock->get_type_by_id(boid_flock_type_id);

  flock.queue_free(boid);
}

void BoidSim::clear() {

  if (!boid_type.is_valid())
    return;

  if (!boid_flock)
    return;

  BoidFlockSpatialHash::Type &flock =
      boid_flock->get_type_by_id(boid_flock_type_id);

  for (size_t i = 0, max = flock.size(); i < max; i++)
    flock.queue_free(i);
}

// physics

bool BoidSim::attack(const Vector3 &begin, const Vector3 &end, int damage) {

  if (!boid_type.is_valid())
    return false;

  if (!boid_flock)
    return false;

  return boid_flock->attack(begin, end, damage);
}

bool BoidSim::is_hit(const Vector3 &position, float radius) {
  if (!boid_type.is_valid())
    return false;

  if (!boid_flock)
    return false;

  return boid_flock->is_hit(position, radius);
}

void BoidSim::free_radius(const Vector3 &position, float radius) {
  if (!boid_type.is_valid())
    return;

  if (!boid_flock)
    return;

  boid_flock->free_radius(position, radius);
}

// reap

void BoidSim::_apply_damage() {
  if (!boid_type.is_valid())
    return;

  if (!boid_flock)
    return;

  BoidFlockSpatialHash::Type &flock =
      boid_flock->get_type_by_id(boid_flock_type_id);

  while (flock.has_damage()) {
    BoidFlockSpatialHash::Type::TakeDamage damage = flock.get_damage();

    if (flock.is_valid(damage.target)) {
      a_flash[damage.target] = 1.0 / 20.0;

      if (a_health[damage.target] <= damage.amount) {
        flock.queue_free(damage.target);
        a_health[damage.target] = 0;
      } else
        a_health[damage.target] -= damage.amount;
    }
  }
}

void BoidSim::_reap_boids() {

  if (!boid_type.is_valid())
    return;

  if (!boid_flock)
    return;

  BoidFlockSpatialHash::Type &flock =
      boid_flock->get_type_by_id(boid_flock_type_id);

  for (auto id : flock.get_reap_set()) {
    Ref<BoidState> state = get_state(id);
    if (state.is_valid())
      emit_signal("boid_removed", state);
  }

  while (true) {

    BoidFlockSpatialHash ::Type::EraseMove m = flock.reap_node();

    if (!m.is_valid())
      return;

    a_steering[m.to] = a_steering[m.from];
    a_processed[m.to] = a_processed[m.from];
    a_rotation[m.to] = a_rotation[m.from];
    a_flash[m.to] = a_flash[m.from];
    a_health[m.to] = a_health[m.from];
  }
}

// state

Ref<BoidState> BoidSim::get_state(int boid) {
  if (!boid_type.is_valid())
    return nullptr;

  if (!boid_flock)
    return nullptr;

  BoidFlockSpatialHash::Type &flock =
      boid_flock->get_type_by_id(boid_flock_type_id);

  if (!flock.is_valid(boid))
    return nullptr;

  BoidFlockSpatialHash::Type::State flock_state = flock.get_state(boid);

  Ref<BoidState> result = memnew(BoidState);

  result->type = boid_type;
  result->health = a_health[boid];
  result->transform = Transform3D(a_rotation[boid], flock_state.position);
  result->velocity = flock_state.velocity;
  result->flash = a_flash[boid];

  return result;
}

void BoidSim::set_state(int boid, Ref<BoidState> state) {
  if (!state.is_valid())
    return;

  if (!boid_type.is_valid())
    return;

  if (!boid_flock)
    return;

  BoidFlockSpatialHash::Type &flock =
      boid_flock->get_type_by_id(boid_flock_type_id);

  if (!flock.is_valid(boid))
    return;

  flock.insert(boid, state->transform.origin);

  a_health[boid] = state->health;
  a_rotation[boid] = state->transform.basis.get_rotation_quaternion();
  a_flash[boid] = state->flash;

  BoidFlockSpatialHash::Type::State flock_state = flock.get_state(boid);
  flock_state.velocity = state->velocity;
}

// Engine interface

void BoidSim::_notification(int p_what) {
  if (Engine::get_singleton()->is_editor_hint()) {
    return;
  }

  switch (p_what) {

  case NOTIFICATION_PHYSICS_PROCESS: {

    if (Engine::get_singleton()->is_editor_hint())
      return;

    float delta = get_physics_process_delta_time();

    collect_camera_position();

    _compute_steering();
    _tick_audio();

    return;
  }

  case NOTIFICATION_PROCESS: {

    if (Engine::get_singleton()->is_editor_hint())
      return;

    float delta = get_process_delta_time();

    _apply_damage();
    _reap_boids();

    _compute_transforms(delta);

    return;
  }

  case NOTIFICATION_READY:

    if (Engine::get_singleton()->is_editor_hint())
      return;

    set_process(true);
    set_physics_process(true);

    if (!boid_flock) {
      UtilityFunctions::push_error("Flock is not set");
      queue_free();
      return;
    }

    if (!boid_type.is_valid()) {
      UtilityFunctions::push_error("BoidType is not set");
      queue_free();
      return;
    }

    if (max_boids <= 0) {
      UtilityFunctions::push_error("Max boids is not set");
      queue_free();
      return;
    }

    boid_flock_type_id = boid_flock->add_type(boid_type, max_boids);

    a_steering.resize(max_boids);
    a_processed.resize(max_boids);
    a_rotation.resize(max_boids);
    a_flash.resize(max_boids);
    a_health.resize(max_boids);

    return;
  }
}

void BoidSim::_bind_methods() {
  // flock
  ClassDB::bind_method(D_METHOD("set_boid_flock", "flock"),
                       &BoidSim::set_boid_flock);
  ClassDB::bind_method(D_METHOD("get_boid_flock"), &BoidSim::get_boid_flock);
  ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "boid_flock",
                            PROPERTY_HINT_NODE_TYPE, "BoidFlockSpatialHash"),
               "set_boid_flock", "get_boid_flock");

  // boid type
  ClassDB::bind_method(D_METHOD("set_boid_type", "type"),
                       &BoidSim::set_boid_type);
  ClassDB::bind_method(D_METHOD("get_boid_type"), &BoidSim::get_boid_type);
  ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "boid_type",
                            PROPERTY_HINT_RESOURCE_TYPE, "BoidType"),
               "set_boid_type", "get_boid_type");

  // max boids
  ClassDB::bind_method(D_METHOD("set_max_boids", "max_boids"),
                       &BoidSim::set_max_boids);
  ClassDB::bind_method(D_METHOD("get_max_boids"), &BoidSim::get_max_boids);
  ADD_PROPERTY(PropertyInfo(Variant::INT, "max_boids"), "set_max_boids",
               "get_max_boids");

  // boid lifetime
  ClassDB::bind_method(D_METHOD("add_boid", "transform", "velocity", "health"),
                       &BoidSim::add_boid);
  ClassDB::bind_method(D_METHOD("remove", "boid"), &BoidSim::remove);
  ClassDB::bind_method(D_METHOD("clear"), &BoidSim::clear);

  // physics
  ClassDB::bind_method(D_METHOD("attack", "begin", "end", "damage"),
                       &BoidSim::attack);
  ClassDB::bind_method(D_METHOD("is_hit", "position", "radius"),
                       &BoidSim::is_hit);
  ClassDB::bind_method(D_METHOD("free_radius", "position", "radius"),
                       &BoidSim::is_hit);

  // state
  ClassDB::bind_method(D_METHOD("get_state", "boid"), &BoidSim::get_state);
  ClassDB::bind_method(D_METHOD("set_state", "boid", "state"),
                       &BoidSim::set_state);

  // signal
  ADD_SIGNAL(MethodInfo("boid_removed",
                        PropertyInfo(Variant::OBJECT, "boid_state",
                                     PROPERTY_HINT_NONE, "BoidState")));
}

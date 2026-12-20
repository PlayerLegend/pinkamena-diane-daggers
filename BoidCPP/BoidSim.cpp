#include "BoidSim.hpp"
#include "BoidDir.hpp"
#include "BoidRotation.hpp"
#include "BoidSim.hpp"
#include "BoidVelocity.hpp"
#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/core/class_db.hpp>

using namespace godot;

// Engine interface

void BoidSim::BoidSim::_notification(int p_what) {
  if (Engine::get_singleton()->is_editor_hint()) {
    return;
  }

  switch (p_what) {

  case NOTIFICATION_PHYSICS_PROCESS: {

    if (Engine::get_singleton()->is_editor_hint())
      return;

    float delta = get_physics_process_delta_time();

    for (BoidSimType &type : types)
      type.physics_frame(delta);

    return;
  }

  case NOTIFICATION_PROCESS: {

    if (Engine::get_singleton()->is_editor_hint())
      return;

    float delta = get_process_delta_time();

    for (BoidSimType &type : types)
      type.graphics_frame(delta);

    return;
  }

  case NOTIFICATION_READY:

    if (Engine::get_singleton()->is_editor_hint())
      return;

    if (types_val.is_empty()) {
      UtilityFunctions::push_error("BoidType array is not set");
      queue_free();
      return;
    }

    if (types.empty()) {

      float collision_radius = 0.1;

      types.reserve(types_val.size());

      for (Ref<BoidType> boid_type : types_val)
        if (boid_type.is_valid()) {
          types.emplace_back(this, boid_type, flock);

          if (!types[types.size() - 1].is_valid()) {
            types.pop_back();
            queue_free();
            return;
          }

          collision_radius =
              Math::max(collision_radius, boid_type->radius_collision);
        }

      flock.set_max_collision_radius(collision_radius);
    }

    set_process(true);
    set_physics_process(true);

    return;
  }
}

void BoidSim::BoidSim::_bind_methods() {
  // types property
  ClassDB::bind_method(D_METHOD("set_types", "val"), &BoidSim::set_types);
  ClassDB::bind_method(D_METHOD("get_types"), &BoidSim::get_types);
  ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "types", PROPERTY_HINT_ARRAY_TYPE,
                            "BoidType"),
               "set_types", "get_types");

  // physics
  ClassDB::bind_method(D_METHOD("attack", "begin", "end", "amount"),
                       &BoidSim::attack);
  ClassDB::bind_method(D_METHOD("is_hit", "point", "radius"), &BoidSim::is_hit);
  ClassDB::bind_method(D_METHOD("free_radius", "pos", "radius"),
                       &BoidSim::free_radius);

  // boid lifetime
  ClassDB::bind_method(
      D_METHOD("insert", "type", "transform", "velocity", "health"),
      &BoidSim::insert);
  ClassDB::bind_method(D_METHOD("erase", "boid"), &BoidSim::erase);
  ClassDB::bind_method(D_METHOD("clear"), &BoidSim::clear);

  // state
  ClassDB::bind_method(D_METHOD("get_state", "boid"), &BoidSim::get_state);
  ClassDB::bind_method(D_METHOD("set_state", "boid", "state"),
                       &BoidSim::set_state);

  // signal
  ADD_SIGNAL(MethodInfo("boid_removed",
                        PropertyInfo(Variant::OBJECT, "boid_state",
                                     PROPERTY_HINT_NONE, "BoidState")));
}

// physics

bool BoidSim::BoidSim::attack(Vector3 begin, Vector3 end, int amount) {
  return flock.attack(begin, end, amount) != NODE_NULL;
}

bool BoidSim::BoidSim::is_hit(const Vector3 &point, float radius) {
  return flock.is_hit(point, radius);
}

void BoidSim::BoidSim::free_radius(const Vector3 &pos, float radius) {
  flock.free_radius(pos, radius);
}

// boid lifetime

int BoidSim::BoidSim::insert(int type, godot::Transform3D xform,
                             Vector3 velocity, int health) {

  if (type < 0 || type >= types.size())
    return NODE_NULL;

  NodeID result = types[type].insert(xform, velocity, health);

  return flock.to_global(type, result);
}

void BoidSim::BoidSim::erase(int boid) {
  if (!flock.node_is_valid(boid))
    return;

  TypeID type = flock.get_type(boid);

  if (flock.type_is_valid(type))
    types[type].queue_free(flock.to_local(boid));
}

void BoidSim::BoidSim::clear() {
  for (auto &type : types)
    type.clear();
}

// state

godot::Ref<BoidSim::BoidState> BoidSim::BoidSim::get_state(int node) {
  TypeID type = flock.get_type(node);

  if (!flock.type_is_valid(type))
    return nullptr;

  return types[type].get_state(flock.to_local(node));
}

void BoidSim::BoidSim::set_state(int node, godot::Ref<BoidState> state) {

  TypeID type = flock.get_type(node);

  if (!flock.type_is_valid(type))
    return;

  types[type].set_state(flock.to_local(node), state);
}

// FlockArrays

int BoidSim::FlockArrays::raycast(const Vector3 &begin, const Vector3 &end) {
  static std::vector<NodeID> ids;
  flock_collision.walk(ids, begin, end);

  real_t best = INFINITY;

  NodeID hit = NODE_NULL;

  for (NodeID id : ids) {

    if (end.distance_squared_to(position[id]) <
        flock_collision.node_size_max_squared) {
      Vector3 new_dir = position[id] - end;
      Vector3 &old_dir = avoid_dir[id];

      if (old_dir.is_zero_approx() ||
          new_dir.length_squared() < old_dir.length_squared())
        old_dir = new_dir;
    }

    const Type &type = types[node_type[id]];

    real_t dist = segment_sphere_intersect(begin, end, position[id],
                                           type.collision_radius);

    if (dist < best) {
      best = dist;
      hit = id;
    }
  }

  return hit;
}

int BoidSim::FlockArrays::attack(const Vector3 &begin, const Vector3 &end,
                                 uint8_t damage) {

  NodeID hit = raycast(begin, end);

  if (hit == NODE_NULL)
    return NODE_NULL;

  Type &type = types[node_type[hit]];

  type.health.take_damage(hit - type.begin, damage);

  return hit;
}

bool BoidSim::FlockArrays::is_hit(const Vector3 &point, float radius) {

  static std::vector<NodeID> ids;

  flock_collision.lookup_area(ids, point);

  for (auto id : ids) {
    const Type &type = types[node_type[id]];
    float r2 = type.collision_radius * type.collision_radius;
    if (position[id].distance_squared_to(point) < r2)
      return true;
  }

  return false;
}
void BoidSim::FlockArrays::free_radius(const Vector3 &pos, float radius) {

  static std::vector<NodeID> ids;

  flock_neighbors.lookup_area(ids, pos);

  float r2 = radius * radius;
  for (auto id : ids) {
    Type &type = types[node_type[id]];

    if (position[id].distance_squared_to(pos) < r2)
      type.allocator.queue_free(id - type.begin);
  }
}
// BoidSimType

void BoidSim::BoidSimType::physics_frame(double delta) {

  physics_interpolation.set_physics_delta(delta);

  reaper.reap();

  sound.start_frame();

  targets.update();

  slow.tick();

  for (size_t i = 0, max = allocator.size(); i < max; i++) {
    physics_interpolation.set_node(i);

    health.clear_flash(i);

    const Quaternion &rotation = arrays.get_rotation(i);
    const Vector3 &steering = arrays.get_steering(i);
    const Vector3 &velocity = arrays.get_velocity(i);
    const Vector3 &position = arrays.get_position(i);

    arrays.set_rotation(i, compute_rotation(delta, type, rotation, steering));
    arrays.set_velocity(i, compute_velocity(delta, type, position, rotation,
                                            velocity, steering));

    arrays.set_position(i, position + delta * velocity);
  }

  sound.finish_frame();
}

void BoidSim::BoidSimType::graphics_frame(double delta) {
  for (size_t i = 0, max = allocator.size(); i < max; i++) {
    godot::Transform3D xform = physics_interpolation.get_transform(i);
    type.mesh->push(xform, Color{(float)health.get_flash(i), 0, 0, 0});
  }
  physics_interpolation.accumulate_frame_time(delta);
}

BoidSim::NodeID BoidSim::BoidSimType::insert(godot::Transform3D xform,
                                             Vector3 velocity, int _health) {
  NodeID node = allocator.allocate();

  if (!allocator.is_valid(node))
    return NODE_NULL;

  arrays.set_position(node, xform.origin);
  arrays.set_rotation(node, xform.basis.get_rotation_quaternion());
  arrays.set_velocity(node, velocity);
  health.set_health(node, _health);
  health.clear_flash(node);
  physics_interpolation.set_node(node);

  return node;
}

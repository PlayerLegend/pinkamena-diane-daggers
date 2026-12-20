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

    set_process(true);
    set_physics_process(true);

    if (types_val.is_empty()) {
      UtilityFunctions::push_error("BoidType array is not set");
      queue_free();
      return;
    }

    types.reserve(types_val.size());

    for (Ref<BoidType> boid_type : types_val)
      types.emplace_back(this, boid_type, flock);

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

// BoidSimType

void BoidSim::BoidSimType::physics_frame(double delta) {

  physics_interpolation.set_physics_delta(delta);

  reaper.reap();

  sound.start_frame();

  targets.update();

  slow.tick();

  for (size_t i = 0, max = allocator.size(); i < max; i++) {
    physics_interpolation.set_node(i);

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
    type.mesh->push(physics_interpolation.get_transform(i),
                    Color{(float)health.get_flash(i), 0, 0, 0});
  }
  physics_interpolation.accumulate_frame_time(delta);
}

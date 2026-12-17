#include "BoidSim.hpp"
#include "BoidState.hpp"

using namespace godot;

BoidSim::BoidSim() : sound(arrays, this) {}

BoidSim::~BoidSim() {}

int BoidSim::add_boid(int t, Transform3D xform, Vector3 vel, int hp) {
  if (hp < 1) {
    Ref<BoidType> type = arrays.get_type_by_index(t);
    if (type.is_valid())
      hp = type->health;
  }

  BoidID id = arrays.add_boid(t, xform, vel, hp);
  return id == BOID_NULL ? -1 : (int)id;
}

Ref<BoidState> BoidSim::get_state(int boid) {
  if (arrays.boid_is_valid(boid))
    return arrays.get_state(boid);
  return nullptr;
}

void BoidSim::set_state(int boid, Ref<BoidState> state) {
  if (arrays.boid_is_valid(boid))
    arrays.set_state(boid, state);
}

Vector3 BoidSim::get_velocity(int boid) {
  if (arrays.boid_is_valid(boid))
    return arrays.vel[boid];
  return Vector3{};
}

void BoidSim::set_velocity(int boid, Vector3 velocity) {
  if (arrays.boid_is_valid(boid))
    arrays.vel[boid] = velocity;
}

void BoidSim::remove(int boid) {

  if (boid >= 0 && boid < MAX_BOIDS) {

    Ref<BoidState> state = arrays.get_state(boid);

    arrays.remove_boid(boid);

    if (state.is_valid()) {
      UtilityFunctions::print("Emit removed boid signal");
      emit_signal("boid_removed", state);
    }
  }
}
void BoidSim::clear() {
  arrays.clear();
  // mmi.clear();
}

void BoidSim::set_flash(int boid, double flash_time) {
  if (arrays.boid_is_valid(boid))
    arrays.flash[boid] = flash_time;
}

int BoidSim::get_type_index(BoidType *type) const {
  if (!type)
    return -1;

  for (int i = 0; i < types.size(); i++) {
    if (Object::cast_to<BoidType>(types[i]) == type)
      return i;
  }

  return -1;
}

// Engine interface

void BoidSim::set_types(TypedArray<BoidType> t) {
  types = t;
  _apply_types();
}

void BoidSim::_apply_types() {
  if (types.is_empty())
    return;
  arrays.set_types(types);
  sound.set_types(types);
  // mmi.set_types(this, types);
}

void BoidSim::_bind_methods() {
  ClassDB::bind_method(
      D_METHOD("add_boid", "type_index", "transform", "velocity", "health"),
      &BoidSim::add_boid);
  ClassDB::bind_method(D_METHOD("remove", "boid"), &BoidSim::remove);
  ClassDB::bind_method(D_METHOD("raycast", "origin", "direction"),
                       &BoidSim::raycast);
  ClassDB::bind_method(D_METHOD("set_types", "types"), &BoidSim::set_types);
  ClassDB::bind_method(D_METHOD("get_types"), &BoidSim::get_types);
  ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "types", PROPERTY_HINT_TYPE_STRING,
                            String::num_int64(Variant::OBJECT) + "/" +
                                String::num_int64(PROPERTY_HINT_RESOURCE_TYPE) +
                                ":BoidType"),
               "set_types", "get_types");

  ClassDB::bind_method(D_METHOD("get_state", "boid"), &BoidSim::get_state);
  ClassDB::bind_method(D_METHOD("set_state", "boid", "state"),
                       &BoidSim::set_state);

  ClassDB::bind_method(D_METHOD("get_health", "boid"), &BoidSim::get_health);
  ClassDB::bind_method(D_METHOD("set_health", "boid", "health"),
                       &BoidSim::set_health);

  ClassDB::bind_method(D_METHOD("get_velocity", "boid"),
                       &BoidSim::get_velocity);
  ClassDB::bind_method(D_METHOD("set_velocity", "boid", "velocity"),
                       &BoidSim::set_velocity);

  ClassDB::bind_method(D_METHOD("set_flash", "boid", "health"),
                       &BoidSim::set_flash);

  ClassDB::bind_method(D_METHOD("get_type_index", "type"),
                       &BoidSim::get_type_index);

  ClassDB::bind_method(D_METHOD("get_boids_in_near_radius", "pos", "radius"),
                       &BoidSim::get_boids_in_near_radius);

  ClassDB::bind_method(D_METHOD("clear"), &BoidSim::clear);

  ADD_SIGNAL(MethodInfo("boid_removed",
                        PropertyInfo(Variant::OBJECT, "boid_state",
                                     PROPERTY_HINT_NONE, "BoidState")));
}

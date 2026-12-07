#include "BoidArrays.hpp"
#include <godot_cpp/core/error_macros.hpp>

using namespace godot;

Ref<BoidState> BoidArrays::get_state(BoidID boid) {
  Ref<BoidState> result = memnew(BoidState);

  result->type = get_type(boid);
  result->health = health[boid];
  result->transform = Transform3D(rot[boid], pos[boid]);
  result->velocity = vel[boid];

  return result;
}

void BoidArrays::set_state(BoidID boid, Ref<BoidState> state) {
  health[boid] = state->health;
  set_pos(boid, state->transform.origin);
  rot[boid] = state->transform.basis.get_rotation_quaternion();
  vel[boid] = state->velocity;
}

void BoidArrays::_move_boid(int from, int to) {
  if (from == to)
    return;

  rot[to] = rot[from];
  vel[to] = vel[from];
  health[to] = health[from];
  steer[to] = steer[from];
  flash[to] = flash[from];
  type_index[to] = type_index[from];

  nearby_lookup.unlink(to);
  set_pos(to, pos[from]);
  nearby_lookup.unlink(from);
}

BoidID BoidArrays::add_boid(int type, const Transform3D &transform,
                            const Vector3 &v, int h) {
  if (boid_count >= MAX_BOIDS)
    return -1;

  if (type >= boid_types.size() || type < 0)
    return -1;

  BoidID boid = boid_count;

  if (boid >= MAX_BOIDS)
    return -1;

  boid_count++;

  set_transform(boid, transform);
  vel[boid] = v;
  health[boid] = h;
  steer[boid] = Vector3{};
  type_index[boid] = type;

  return boid;
}

Ref<BoidType> BoidArrays::get_type(BoidID boid) const {
  const uint8_t type = type_index[boid];
  if (type >= boid_types.size())
    return nullptr;

  return boid_types[type];
}

void BoidArrays::remove_boid(BoidID boid) {
  if (boid < boid_count) {
    BoidID from = boid_count - 1;
    if (from != boid)
      _move_boid(from, boid);
    else
      nearby_lookup.unlink(boid);
    boid_count--;
  }

  UtilityFunctions::print("Removed boid ", boid);
}

void BoidArrays::set_types(const TypedArray<const BoidType> &types) {
  if (boid_count != 0) {
    UtilityFunctions::push_warning("Second use of set_types ignored");
    return;
  }

  boid_types.resize(0);

  for (auto value : types) {
    Ref<BoidType> type_value = Object::cast_to<BoidType>(value);
    if (type_value.is_valid())
      boid_types.push_back(type_value);
  }
}

BoidArrays::BoidArrays() : pos(w_pos) {
  for (Quaternion &q : rot)
    q = Quaternion(0, 0, 0, 1);
}

#include "BoidArrays.hpp"
#include <godot_cpp/core/error_macros.hpp>

using namespace godot;

struct RefTransform {
  static constexpr uint8_t TRANSFORM_FLOATS = 12;
  float *t;
  RefTransform(float *begin) : t(begin) {}
  operator Transform3D() {
    return Transform3D(Basis(Vector3{t[0], t[1], t[2]},
                             Vector3{t[4], t[5], t[6]},
                             Vector3{t[8], t[9], t[10]}),
                       Vector3{t[3], t[7], t[11]});
  }

  void operator=(const Transform3D &rhs) {

    const Basis &b = rhs.basis;
    const Vector3 &o = rhs.origin;

    t[0] = b.rows[0].x;
    t[1] = b.rows[0].y;
    t[2] = b.rows[0].z;
    t[3] = o.x;
    t[4] = b.rows[1].x;
    t[5] = b.rows[1].y;
    t[6] = b.rows[1].z;
    t[7] = o.y;
    t[8] = b.rows[2].x;
    t[9] = b.rows[2].y;
    t[10] = b.rows[2].z;
    t[11] = o.z;
  }
};

void BoidArrays::set_transform(BoidID boid, const Transform3D &new_xform) {
  RefTransform ref(array_transform_floats_ptr + boid);
  ref = new_xform;
  nearby_lookup.insert(boid, new_xform.get_origin());
}

Transform3D BoidArrays::get_transform(BoidID boid) {
  return RefTransform(array_transform_floats_ptr + boid);
}

Ref<BoidState> BoidArrays::get_state(BoidID boid) {
  Ref<BoidState> result = memnew(BoidState);
  int type_index = type_of(boid);
  if (type_index < 0)
    return nullptr;

  BoidType *type = Object::cast_to<BoidType>(boid_types[type_index]);
  if (!type)
    return nullptr;

  result->type = type;
  result->health = array_health[boid];
  result->transform = RefTransform(array_transform_floats_ptr + boid);
  result->velocity = array_velocity[boid];

  return result;
}

void BoidArrays::_move_boid(int from, int to) {
  if (from == to)
    return;

  RefTransform ref_to(array_transform_floats_ptr + to);
  RefTransform ref_from(array_transform_floats_ptr + from);
  Transform3D from_transform = ref_from;
  ref_to = from_transform;
  array_velocity[to] = array_velocity[from];
  array_health[to] = array_health[from];
  array_steering[to] = array_steering[from];

  nearby_lookup.unlink(to);

  set_transform(to, from_transform);

  nearby_lookup.unlink(from);
}

BoidID BoidArrays::_new_boid_index(int type_index) {
  const int type_count = (int)type_end.size();
  if (type_index < 0 || type_index >= type_count || boid_count >= MAX_BOIDS)
    return BOID_NULL;

  int *ends = type_end.ptrw();

  boid_count++;

  for (int t = type_count - 1; t > type_index; t--) {
    const int first = ends[t - 1]; // first boid of type t
    const int past_last = ends[t]; // one past its last

    // For a non-empty section, move its first boid to the end, which frees
    // the slot at `first` for the previous type to grow into. An empty
    // section needs no move, only a shift.
    if (first != past_last)
      _move_boid(first, past_last);

    ends[t]++;
  }

  // The slot at the old end of our section is now free.
  return ends[type_index]++;
}

BoidID BoidArrays::add_boid(int type_index, const Transform3D &transform,
                            const Vector3 &velocity, int health) {
  if (boid_count >= MAX_BOIDS)
    return -1;

  if (type_index >= boid_types.size() || type_index < 0)
    return -1;

  BoidID boid = _new_boid_index(type_index);

  if (boid >= MAX_BOIDS)
    return -1;

  set_transform(boid, transform);
  array_velocity[boid] = velocity;
  array_health[boid] = health;
  array_steering[boid] = Vector3{};

  return boid;
}

int BoidArrays::type_of(BoidID boid) const {
  if (boid >= boid_count)
    return -1;

  for (int i = 0; i < type_count; i++) {
    if (boid < type_end[i])
      return i;
  }

  return -1;
}

void BoidArrays::remove_boid(BoidID boid) {
  const int type = type_of(boid);
  if (type < 0)
    return;

  const int type_count = (int)type_end.size();
  int *ends = type_end.ptrw();

  _move_boid(ends[type] - 1, boid);
  ends[type]--;

  for (int u = type + 1; u < type_count; u++) {
    const int hole = ends[u - 1];
    const int last = ends[u] - 1;

    if (last > hole)
      _move_boid(last, hole);

    ends[u]--;
  }

  boid_count--;
  nearby_lookup.unlink(boid_count);

  UtilityFunctions::print("Removed boid ", boid);
}

void BoidArrays::set_types(TypedArray<BoidType> types) {
  if (boid_count != 0) {
    UtilityFunctions::push_warning("Second use of set_types ignored");
    return;
  }

  boid_types = types;

  type_count = types.size();
  type_end.resize(type_count);
  type_iter.resize(type_count);
  type_end.fill(0);
  type_iter.fill(0);
}

BoidArrays::BoidArrays() {}

BoidArrays::Region::Region(BoidArrays &a, size_t index)
    : type_index(index), iter(a.type_iter[index]) {

  type = Object::cast_to<BoidType>(a.boid_types[index]);

  begin = (index > 0) ? a.type_end[index - 1] : 0;
  end = a.type_end[index];
  count = end - begin;
}

void BoidArrays::_bind_methods() {}

#pragma once

#include "BoidDefs.hpp"
#include "BoidState.hpp"
#include "BoidType.hpp"
#include "NearbyLookup.hpp"

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/packed_vector3_array.hpp>
#include <godot_cpp/variant/packed_vector4_array.hpp>
#include <godot_cpp/variant/quaternion.hpp>
#include <godot_cpp/variant/typed_array.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <godot_cpp/variant/vector4.hpp>

namespace godot {
class BoidArrays {

private:
  BoidID boid_count = 0;
  NearbyLookup nearby_lookup;
  float *array_transform_floats_ptr;

  std::vector<Ref<BoidType>> boid_types;

  BoidID _new_boid_index(int type_index);
  void _move_boid(int from, int to);

  std::array<Vector3, MAX_BOIDS> w_pos;

public:
  const std::array<Vector3, MAX_BOIDS> &pos;
  std::array<Quaternion, MAX_BOIDS> rot;
  std::array<Vector3, MAX_BOIDS> vel;
  std::array<int, MAX_BOIDS> health;
  std::array<Vector3, MAX_BOIDS> steer;
  std::array<uint8_t, MAX_BOIDS> type_index;
  std::array<float, MAX_BOIDS> flash;

  void set_pos(BoidID boid, Vector3 p) {
    w_pos[boid] = p;
    nearby_lookup.insert(boid, p);
  }

  Ref<BoidType> get_type_by_index(size_t type_index) const {
    if (type_index < boid_types.size())
      return boid_types[type_index];
    return nullptr;
  }

  void set_transform(BoidID boid, const Transform3D &new_xform) {
    set_pos(boid, new_xform.origin);
    rot[boid] = new_xform.basis.get_rotation_quaternion();
  }

  void get_nearby(std::vector<BoidID> &dest, Vector3 position,
                  double radius) const {
    NearbyLookup::Results results(nearby_lookup, position);
    results.fill_vector(dest, pos, radius);
  }
  Transform3D get_transform(BoidID boid) {
    return Transform3D(Basis(rot[boid]), pos[boid]);
  }

  size_t get_type_count() const { return boid_types.size(); }
  size_t get_boid_count() const { return boid_count; }

  bool boid_is_valid(int boid) const { return boid >= 0 && boid < boid_count; }
  bool boid_is_type_index(int boid, int tind) const {
    return boid_is_valid(boid) && type_index[boid] == tind;
  }

  NearbyLookup &get_nearby_lookup() { return nearby_lookup; }
  Ref<BoidType> get_type(BoidID boid) const;

  void set_types(const TypedArray<const BoidType> &boid_types);

  BoidID add_boid(int type_index, const Transform3D &transform,
                  const Vector3 &velocity, int health);

  void remove_boid(BoidID boid);

public:
  void clear() {
    boid_count = 0;
    nearby_lookup = NearbyLookup();
  }

  Ref<BoidState> get_state(BoidID boid);
  void set_state(BoidID, Ref<BoidState>);
  BoidArrays();
};
} // namespace godot

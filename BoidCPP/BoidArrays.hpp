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
  BoidTransforms transforms;
  std::array<Vector3, MAX_BOIDS> array_velocity;
  std::array<int, MAX_BOIDS> array_health;
  std::array<Vector3, MAX_BOIDS> array_steering;

  TypedArray<BoidType> boid_types;

  PackedInt32Array type_end; // last index of a type + 1
  PackedInt32Array type_iter;

  size_t type_count = 0;

  BoidID _new_boid_index(int type_index);
  void _move_boid(int from, int to);

public:
  void set_transform(BoidID boid, const Transform3D &new_xform) {

    transforms.set(boid, new_xform);
    nearby_lookup.insert(boid, new_xform.get_origin());
  }
  void get_nearby(std::vector<BoidID> &dest, Vector3 position, double radius) {
    NearbyLookup::Results results(nearby_lookup, position);
    results.fill_vector(dest, transforms, radius);
  }
  Transform3D get_transform(BoidID boid) { return transforms.get(boid); }
  Vector3 pos(BoidID boid) { return transforms.pos(boid); }
  Vector3 &vel(BoidID boid) { return array_velocity[boid]; }
  int &health(BoidID boid) { return array_health[boid]; }
  Vector3 &steering(BoidID boid) { return array_steering[boid]; }
  size_t get_type_count() { return type_count; }
  size_t get_boid_count() { return boid_count; }

  bool boid_is_valid(int boid) { return boid >= 0 && boid < boid_count; }

  NearbyLookup &get_nearby_lookup() { return nearby_lookup; }
  int get_type_index(BoidID boid) const;
  BoidType *get_type(BoidID boid) const;

  void set_types(TypedArray<BoidType> boid_types);

  BoidID add_boid(int type_index, const Transform3D &transform,
                  const Vector3 &velocity, int health);

  void remove_boid(BoidID boid);

  class Region {
    friend BoidArrays;
    int &iter;

  public:
    int type_index;
    const BoidType *type;
    size_t begin;
    size_t end;
    size_t count;

    size_t get_boid() { return begin + (uint32_t)(iter++) % count; }

    Region(BoidArrays &, size_t type_index);
  };

public:
  void clear() {
    boid_count = 0;
    type_end.fill(0);
    type_iter.fill(0);
    nearby_lookup = NearbyLookup();
  }

  Ref<BoidState> get_state(BoidID boid);
  BoidArrays();
};
} // namespace godot

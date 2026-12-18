#pragma once

#include "BoidDefs.hpp"
#include "BoidType.hpp"
#include "SpatialHash.hpp"
#include <godot_cpp/classes/node.hpp>

namespace godot {
class BoidFlockSpatialHash : public Node {
  GDCLASS(BoidFlockSpatialHash, Node);

  using SpatialHash = godot::SpatialHash<uint16_t, 10000, 32, 8, 32>;
  SpatialHash spatial_hash;

  using NodeID = SpatialHash::NodeID;
  static constexpr size_t NODE_NULL = SpatialHash::NODE_NULL;

  size_t reserved = 0;
  size_t type_count = 0;

  std::array<Vector3, SpatialHash::MAX_NODES> a_position;
  std::array<Vector3, SpatialHash::MAX_NODES> a_steer;
  std::array<uint8_t, SpatialHash::MAX_NODES> a_type;

  void unlink(NodeID id) { spatial_hash.unlink(id); }

  void insert(NodeID node, const Vector3 &pos) {
    a_position[node] = pos;
    spatial_hash.insert(node, pos);
  }

  void lookup_area(std::vector<NodeID> &dest, const Vector3 &pos) {
    spatial_hash.lookup_area(dest, pos);
  }

public:
  class Type;

  BoidFlockSpatialHash() {
    spatial_hash.set_node_size_max(BOID_NEIGHBOR_RADIUS);
  }

private:
  std::vector<Type *> types;

public:
  class Type {
    BoidFlockSpatialHash &spatial_hash;

    size_t begin = 0;
    size_t count = 0;
    size_t allocated = 0;

    Ref<BoidType> type;

    bool is_valid(NodeID id) { return id < allocated; }

  public:
    NodeID alloc() {
      if (allocated < count)
        return allocated++;
      else
        return NODE_NULL;
    }

    void insert(NodeID id, const Vector3 &pos) {

      if (!is_valid(id))
        return;

      spatial_hash.insert(id + begin, pos);
    }

    void free(NodeID id) {
      if (!is_valid(id))
        return;

      NodeID to = begin + id;
      NodeID from = begin + allocated - 1;

      if (to != from) {
        spatial_hash.insert(to, spatial_hash.a_position[from]);
        spatial_hash.a_steer[to] = spatial_hash.a_steer[from];
      }

      spatial_hash.unlink(from);

      allocated--;
    }

    struct State {
      const Vector3 &position;
      Vector3 &steering;
    };

    State get_state(NodeID id) {

      static Vector3 dummy;

      if (!is_valid(id))
        return State{dummy, dummy};

      id += begin;

      return State{spatial_hash.a_position[id], spatial_hash.a_steer[id]};
    }

    struct Sums {
      Vector3 dir_to_centroid = Vector3{};
      Vector3 steering = Vector3{};
    };

    Sums get_sums(NodeID id) {
      if (!is_valid(id))
        return Sums{};

      id += begin;

      static std::vector<NodeID> ids;

      spatial_hash.lookup_area(ids, spatial_hash.a_position[id]);

      Vector3 sum_steering;
      Vector3 sum_position;

      size_t count = 0;

      Vector3 position = spatial_hash.a_position[id];

      for (auto other : ids) {
        if (other == id)
          continue;

        if (spatial_hash.a_position[other].distance_squared_to(position) >
            BOID_NEIGHBOR_RADIUS_SQUARED)
          continue;

        count++;

        sum_steering += spatial_hash.a_steer[other];
        sum_position += spatial_hash.a_position[other];
      }

      if (!count)
        return Sums{};

      return Sums{
          sum_position / (double)count - position,
          sum_steering / (double)count,
      };
    }

    Type(BoidFlockSpatialHash &h, size_t _count, Ref<BoidType> boid_type)
        : spatial_hash(h), type(boid_type) {

      if (h.reserved + _count > SpatialHash::MAX_NODES) {
        UtilityFunctions::push_error("Cannot allocate boid slots");
      } else {

        begin = h.reserved;
        count = _count;
        h.reserved += _count;

        h.types.push_back(this);
      }
    }
  };
};

} // namespace godot

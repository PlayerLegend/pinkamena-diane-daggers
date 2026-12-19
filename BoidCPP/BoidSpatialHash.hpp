#pragma once

#include "BoidDefs.hpp"
#include "BoidType.hpp"
#include "SpatialHash.hpp"
#include <godot_cpp/classes/node.hpp>
#include <stack>

namespace godot {
class BoidFlockSpatialHash : public Node {
  GDCLASS(BoidFlockSpatialHash, Node);

  using SpatialHash = godot::SpatialHash<uint16_t, 32, 8, 32>;
  SpatialHash spatial_hash;

  std::vector<Vector3> a_position;
  std::vector<Vector3> a_velocity;
  std::vector<Vector3> a_avoid_dir;
  std::vector<int> a_type;

public:
  using NodeID = SpatialHash::NodeID;
  static constexpr size_t NODE_NULL = SpatialHash::NODE_NULL;

  void node_queue_free(NodeID node);

  void find_radius(std::vector<NodeID> &dest, const Vector3 &pos, float radius);

  class Type;

  BoidFlockSpatialHash() {
    spatial_hash.set_node_size_max(BOID_NEIGHBOR_RADIUS);
  }

private:
  std::vector<size_t> type_id_map;
  std::vector<Type> type_array;

public:
  class Type {
    size_t allocated = 0;
    BoidFlockSpatialHash &spatial_hash;

  public:
    struct TakeDamage {
      NodeID target;
      NodeID amount;
    };

    struct EraseMove {
      NodeID to = NODE_NULL;
      NodeID from = NODE_NULL;

      bool is_valid() { return to != NODE_NULL && from != NODE_NULL; }
    };

    using ReapSet = std::set<NodeID, std::greater<NodeID>>;

  private:
    std::stack<TakeDamage> to_damage;
    ReapSet to_free;

    void free(EraseMove);

  public:
    bool has_damage() { return !to_damage.empty(); }

    TakeDamage get_damage() {
      TakeDamage result = to_damage.top();
      to_damage.pop();
      return result;
    }

    const ReapSet &get_reap_set() { return to_free; };

    EraseMove reap_node();

    const size_t begin = 0;
    const size_t count = 0;

    bool is_valid(NodeID id) { return id < allocated; }
    bool is_full() { return allocated >= count; }

    Ref<BoidType> type;
    NodeID alloc(const Vector3 &pos, const Vector3 &vel);

    void insert(NodeID id, const Vector3 &pos);

    size_t size() { return allocated; }

    struct State {
      const Vector3 &position;
      Vector3 &velocity;
      Vector3 &avoid;
    };

    State get_state(NodeID id);

    struct Sums {
      Vector3 dir_to_centroid = Vector3{};
      Vector3 velocity = Vector3{};
    };

    Sums get_sums(NodeID id);

    void queue_free(NodeID node);
    void queue_damage(NodeID node, NodeID amount);
    Vector3 *get_positions() { return spatial_hash.a_position.data() + begin; }

    Type(BoidFlockSpatialHash &h, size_t _begin, size_t _count,
         Ref<BoidType> boid_type)
        : spatial_hash(h), begin(_begin), count(_count), type(boid_type) {}
  };

  void resize(size_t n);

  size_t size() { return spatial_hash.size(); }

  void unlink(NodeID id) { spatial_hash.unlink(id); }

  void insert(NodeID node, const Vector3 &pos) {
    a_position[node] = pos;
    spatial_hash.insert(node, pos);
  }

  void lookup_area(std::vector<NodeID> &dest, const Vector3 &pos) {
    spatial_hash.lookup_area(dest, pos);
  }

  bool add_type(Ref<BoidType> boid_type, size_t count);

  bool is_valid(NodeID id) { return id < size(); }

  Type *get_type_by_id(int id) {

    if (id < 0)
      return nullptr;

    if (id >= type_id_map.size())
      return nullptr;

    return &type_array[type_id_map[id]];
  }

  Type *get_node_type(NodeID id) {
    if (is_valid(id))
      return get_type_by_id(a_type[id]);
    return nullptr;
  }

  static void _bind_methods();

  // gdscript
  bool attack(Vector3 begin, Vector3 end, int amount);
  bool is_hit(const Vector3 &point, float radius);
  void free_radius(const Vector3 &pos, float radius);
};

} // namespace godot

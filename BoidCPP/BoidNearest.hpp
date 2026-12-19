#pragma once

#include <array>
#include <cstddef>
#include <godot_cpp/variant/vector3.hpp>
#include <math.h>
#include <unordered_set>
#include <vector>

namespace nearest {
using Vector3 = godot::Vector3;

template <typename NodeID, std::size_t N> class NodeNearest {
  static constexpr bool is_pow2(std::size_t n) {
    return n != 0 && (n & (n - 1)) == 0;
  }

  static constexpr NodeID NODE_NULL = -1;

  static_assert(is_pow2(N), "NodeNearest size must be a power of 2");

private:
  std::array<NodeID, N> id;
  std::array<float, N> distance;
  size_t nearest = 0;
  size_t count = 0;

  static size_t wrap(size_t n) { return n & (N - 1); }

  size_t find_destination(float new_distance) const;

  void shift_index(std::size_t pos);
  std::unordered_set<NodeID> node_set;

public:
  void insert(NodeID new_id, float new_distance);
  bool contains(NodeID node) const {
    return node_set.find(node) != node_set.end();
  }
  NodeID get_node(size_t i) const { return id[wrap(nearest + i)]; }
  float get_distance(size_t i) const { return distance[wrap(nearest + i)]; }
  void clear();
  std::size_t size() const { return count; }
  NodeNearest() { clear(); }
};

template <typename NodeID, std::size_t N> class NodeNearestSingle {
  NodeNearest<NodeID, N> nearest;

  Vector3 position;

public:
  void insert(NodeID node_id, const Vector3 &node_pos) {
    nearest.insert(node_id, position.distance_squared_to(node_pos));
  }

  bool contains(NodeID node) const { return nearest.contains(node); }
  NodeID get_node(size_t i) const { return nearest.get_node(i); }
  float get_distance(size_t i) const { return nearest.get_distance(i); }
  void clear() { nearest.clear(); }
  std::size_t size() const { return nearest.size(); }

  void set_position(const Vector3 &p) { position = p; }

  void refresh(const Vector3 *node_positions, NodeID node_count) {

    static std::vector<NodeID> ids;

    ids.resize(0);

    for (int i = nearest.size() - 1; i >= 0; i--) {
      NodeID node = get_node(i);
      if (node < node_count)
        ids.push_back(node);
    }

    clear();

    for (auto i : ids)
      insert(i, node_positions[i]);
  }
};

template <typename NodeID, std::size_t N> class NodeNearestGroup {
  NodeNearest<NodeID, N> nearest;

  static const Vector3 *
  get_nearest_position(const std::vector<Vector3> &positions,
                       const Vector3 &ref) {
    float best = INFINITY;
    const Vector3 *result = nullptr;

    for (const Vector3 &pos : positions) {
      float dist2 = pos.distance_squared_to(ref);
      if (dist2 < best) {
        best = dist2;
        result = &pos;
      }
    }

    return result;
  }

public:
  bool contains(NodeID node) const { return nearest.contains(node); }
  NodeID get_node(size_t i) const { return nearest.get_node(i); }
  float get_distance(size_t i) const { return nearest.get_distance(i); }
  std::size_t size() const { return nearest.size(); }

  void clear() { nearest.clear(); }

  const Vector3 *insert(const std::vector<Vector3> &positions, NodeID node_id,
                        const Vector3 &node_pos) {
    const Vector3 *near = get_nearest_position(positions, node_pos);

    if (near)
      nearest.insert(node_id, near->distance_squared_to(node_pos));

    return near;
  }

  void refresh(const std::vector<Vector3> &group_positions,
               const Vector3 *node_positions, NodeID node_count) {

    static std::vector<NodeID> ids;

    ids.resize(0);

    for (int i = nearest.size() - 1; i >= 0; i--) {
      NodeID node = get_node(i);
      if (node < node_count)
        ids.push_back(node);
    }

    clear();

    for (auto i : ids)
      insert(group_positions, i, node_positions[i]);
  }
};

} // namespace nearest

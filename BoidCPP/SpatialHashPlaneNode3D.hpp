#pragma once

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <unordered_map>
#include <vector>

namespace godot {
class SpatialHashPlaneNode3D : public Node3D {

  GDCLASS(SpatialHashPlaneNode3D, Node3D)

  static constexpr size_t MAX_NODES = 5000;
  static constexpr std::size_t ARRAY_WIDTH = 128;
  float node_size = 1.0;
  float node_size_squared = 1.0;
  float cell_size = node_size * 2.0;

  static constexpr bool is_pow2(std::size_t n) {
    return n != 0 && (n & (n - 1)) == 0;
  }

  int32_t f2i(float f) const { return (int32_t)std::floor(f / cell_size); }

  using NodeID = uint16_t;
  using CellIndex = uint16_t;
  using NodeInstance = uint64_t;
  static constexpr NodeID NODE_NULL = -1;

  NodeID free_list;

  struct NodeLink {
    static constexpr uint32_t CELL_NULL = -1;
    NodeID prev = NODE_NULL;
    NodeID next = NODE_NULL;
    uint32_t cell_index = CELL_NULL;
  };

  static_assert(ARRAY_WIDTH != 0);
  static_assert((ARRAY_WIDTH & (ARRAY_WIDTH - 1)) == 0,
                "ARRAY_WIDTH must be a power of 2");
  static_assert((CellIndex)(-1) >= ARRAY_WIDTH * ARRAY_WIDTH - 1);
  static_assert(MAX_NODES <= (NodeID)(-1));

  std::array<NodeLink, MAX_NODES> a_links;
  std::array<NodeID, ARRAY_WIDTH * ARRAY_WIDTH> a_cells;
  std::array<Vector3, MAX_NODES> a_positions;
  std::unordered_map<NodeInstance, NodeID> instance_to_id;
  std::array<NodeInstance, MAX_NODES> id_to_instance;

  NodeID wrap(size_t n) const {
    static constexpr size_t mask = ARRAY_WIDTH - 1;
    return n & mask;
  }

  Node *parent;

  static CellIndex get_cell_index(int32_t x, int32_t y) {
    constexpr int32_t mask = ARRAY_WIDTH - 1;
    return (y & mask) + ARRAY_WIDTH * (x & mask);
  }

  Vector2i get_cell_coords(Vector3 pos) const {
    const Basis &basis = get_transform().basis;
    return Vector2i{
        f2i(pos.dot(basis.get_column(0))),
        f2i(pos.dot(basis.get_column(2))),
    };
  }

  NodeID get_id(Node *node) const;

  std::array<NodeID, 4> lookup_area(Vector3 pos) const;
  void lookup_area(std::vector<NodeID> &results, Vector3 pos) const;

  void erase(NodeID id);
  void unlink(NodeID id);
  void insert_id(NodeID node, const Vector3 &pos);
  NodeID alloc_id();

  NodeID next(NodeID node) const {
    if (node < MAX_NODES)
      return a_links[node].next;
    return NODE_NULL;
  }

protected:
  static void _bind_methods();

public:
  void set_node_size(float s) {
    node_size = s;
    node_size_squared = s * s;
    cell_size = 2.0 * s;
  }

  float get_node_size() const { return node_size; }

  void insert(Node3D *);
  void _physics_process(double) override;
  Vector3 dir_to_centroid(Node3D *) const;
  SpatialHashPlaneNode3D();
};
} // namespace godot

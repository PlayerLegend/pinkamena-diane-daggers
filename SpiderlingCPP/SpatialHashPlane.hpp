#pragma once

#include <cassert>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <vector>

namespace godot {
template <size_t MAX_NODES, size_t ARRAY_WIDTH> class SpatialHashPlaneID {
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

  Basis basis;

  NodeID free_list = 0;
  NodeID live_list = NODE_NULL;

  struct NodeLink {
    static constexpr uint32_t CELL_NULL = -1;
    struct {
      NodeID prev = NODE_NULL;
      NodeID next = NODE_NULL;
    } cell, live;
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

  NodeID wrap(size_t n) const {
    static constexpr size_t mask = ARRAY_WIDTH - 1;
    return n & mask;
  }

  static CellIndex get_cell_index(int32_t x, int32_t y) {
    constexpr int32_t mask = ARRAY_WIDTH - 1;
    return (y & mask) + ARRAY_WIDTH * (x & mask);
  }

  Vector2i get_cell_coords(Vector3 pos) const {
    return Vector2i{
        f2i(pos.dot(basis.get_column(0))),
        f2i(pos.dot(basis.get_column(2))),
    };
  }

  NodeID cell_next(NodeID node) const {
    if (node < MAX_NODES)
      return a_links[node].cell.next;
    return NODE_NULL;
  }

  void unlink(NodeID id) {
    assert(id < MAX_NODES);
    NodeLink &link = a_links[id];

    if (link.cell.prev < MAX_NODES)
      a_links[link.cell.prev].cell.next = link.cell.next;

    if (link.cell.next < MAX_NODES)
      a_links[link.cell.next].cell.prev = link.cell.prev;

    if (link.cell_index != NodeLink::CELL_NULL) {
      NodeID &cell = a_cells[link.cell_index];
      if (cell == id)
        cell = link.cell.next;
    }

    link.cell.next = NODE_NULL;
    link.cell.prev = NODE_NULL;
    link.cell_index = NodeLink::CELL_NULL;
  }

  NodeID alloc_id() {
    if (free_list < MAX_NODES) {
      NodeID result = free_list;
      NodeLink &link = a_links[result];
      free_list = link.live.next;
      link.live.next = live_list;
      link.live.prev = NODE_NULL;
      if (live_list != NODE_NULL)
        a_links[live_list].live.prev = result;
      live_list = result;
      return result;
    } else {
      return NODE_NULL;
    }
  }

  std::array<NodeID, 4> lookup_area(const Vector3 &pos) const {

    const Vector3 offset =
        -(basis.get_column(0) + basis.get_column(2)) * node_size;

    Vector2i coords = get_cell_coords(pos + offset);

    std::array<NodeID, 4> heads;

    int n = 0;
    for (int32_t dy = 0; dy <= 1; dy++)
      for (int32_t dx = 0; dx <= 1; dx++)
        heads[n++] = a_cells[get_cell_index(coords.x + dx, coords.y + dy)];

    return heads;
  }

public:
  const std::array<Vector3, MAX_NODES> &position = a_positions;

  void set_node_size(float s) {
    node_size = s;
    node_size_squared = s * s;
    cell_size = 2.0 * s;
  }

  void insert(NodeID node, const Vector3 &pos) {
    assert(node < MAX_NODES);

    a_positions[node] = pos;

    Vector2i coords = get_cell_coords(pos);

    CellIndex cell_index = get_cell_index(coords.x, coords.y);

    NodeLink &link = a_links[node];

    if (link.cell_index == cell_index)
      return;

    unlink(node);
    NodeID &cell = a_cells[cell_index];

    if (cell < MAX_NODES)
      a_links[cell].cell.prev = node;

    link.cell.next = cell;
    link.cell_index = cell_index;
    cell = node;
  }

  void erase(NodeID id) {
    unlink(id);
    NodeLink &link = a_links[id];

    if (id == live_list)
      live_list = link.live.next;

    if (link.live.prev < MAX_NODES)
      a_links[link.live.prev].live.next = link.live.next;

    if (link.live.next < MAX_NODES)
      a_links[link.live.next].live.prev = link.live.prev;

    link.live.next = free_list;
    link.live.prev = NODE_NULL;

    free_list = id;
  }

  void lookup_area(std::vector<NodeID> &dest, const Vector3 &pos) const {
    dest.resize(0);

    std::array<NodeID, 4> heads = lookup_area(pos);

    for (NodeID node : heads) {
      while (node < MAX_NODES) {

        if (pos.distance_squared_to(a_positions[node]) < node_size_squared)
          dest.push_back(node);

        node = cell_next(node);
      }
    }
  }

  NodeID get_live_first() { return live_list; }

  NodeID get_live_next(NodeID node) const {
    if (node < MAX_NODES)
      return a_links[node].cell.next;
    return NODE_NULL;
  }

  SpatialHashPlaneID() {
    a_cells.fill(NODE_NULL);
    for (size_t i = MAX_NODES - 2; i < MAX_NODES; i--) {
      a_links[i].live.next = i + 1;
    }
  }
};
} // namespace godot

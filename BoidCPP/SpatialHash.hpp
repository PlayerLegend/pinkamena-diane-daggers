#pragma once

#include "TraversalAW.hpp"
#include <array>
#include <cmath>
#include <cstddef>
#include <godot_cpp/variant/vector3.hpp>
#include <ratio>
#include <vector>

namespace godot {

template <typename NodeIDType, typename NodeSizeRatio, size_t _MAX_NODES,
          size_t ARRAY_X, size_t ARRAY_Y, size_t ARRAY_Z>
class SpatialHash {
public:
  using NodeID = NodeIDType;
  using CellIndex = uint32_t;
  using CellFresh = uint32_t;

  static constexpr NodeID NODE_NULL = -1;
  static constexpr CellIndex CELL_NULL = -1;
  static constexpr size_t MAX_NODES = _MAX_NODES;

private:
  static constexpr float node_size_max =
      static_cast<float>(NodeSizeRatio::num) /
      static_cast<float>(NodeSizeRatio::den);
  static constexpr float node_size_max_squared = node_size_max * node_size_max;
  static constexpr float cell_size = 2.0 * node_size_max;

  static_assert(ARRAY_X != 0);
  static_assert(ARRAY_Y != 0);
  static_assert(ARRAY_Z != 0);

  static_assert((ARRAY_X & (ARRAY_X - 1)) == 0, "ARRAY_X must be a power of 2");
  static_assert((ARRAY_Y & (ARRAY_Y - 1)) == 0, "ARRAY_Y must be a power of 2");
  static_assert((ARRAY_Z & (ARRAY_Z - 1)) == 0, "ARRAY_Z must be a power of 2");

  static_assert(ARRAY_X * ARRAY_Y * ARRAY_Z <= CELL_NULL);
  static_assert(MAX_NODES <= NODE_NULL);

  struct CellLink {
    NodeID prev = NODE_NULL;
    NodeID next = NODE_NULL;
    CellIndex cell_index = CELL_NULL;
  };

  struct Cell {
    NodeID head = NODE_NULL;
    CellFresh fresh = 0;
  };

  CellIndex fresh = 0;

  std::array<CellLink, MAX_NODES> a_links;
  std::array<Cell, ARRAY_X * ARRAY_Y * ARRAY_Z> a_cells;

  void increment_fresh() {
    a_cells[fresh % a_cells.size()].fresh = fresh;
    fresh++;
  }

  struct CellCoords {
    CellIndex x, y, z;

    CellIndex get_index() const {
      return x + ARRAY_X * y + ARRAY_X * ARRAY_Y * z;
    }

    CellCoords delta(int dx, int dy, int dz) const {
      return CellCoords{x + dx, y + dy, z + dz};
    }

    template <size_t SIZE> static CellIndex wrap(CellIndex n) {
      static_assert((SIZE & (SIZE - 1)) == 0, "SIZE must be a power of 2");
      static constexpr size_t mask = SIZE - 1;
      return n & mask;
    }

    static int32_t f2i(float f) { return std::floor(f / cell_size); }

    void set_x(int val) { x = wrap<ARRAY_X>(val); }
    void set_y(int val) { y = wrap<ARRAY_Y>(val); }
    void set_z(int val) { z = wrap<ARRAY_Z>(val); }

    CellCoords(const TraversalAW3D &traversal)
        : x(wrap<ARRAY_X>(traversal.x.voxel)),
          y(wrap<ARRAY_Y>(traversal.y.voxel)),
          z(wrap<ARRAY_Z>(traversal.z.voxel)) {}

    CellCoords(const Vector3 &pos)
        : x(wrap<ARRAY_X>(f2i(pos.x))), y(wrap<ARRAY_Y>(f2i(pos.y))),
          z(wrap<ARRAY_Z>(f2i(pos.z))) {}

    CellCoords(CellIndex _x, CellIndex _y, CellIndex _z)
        : x(wrap<ARRAY_X>(_x)), y(wrap<ARRAY_Y>(_y)), z(wrap<ARRAY_Z>(_z)) {}
  };

  void append_nodes(std::vector<NodeID> &out, const CellCoords &coords) {
    Cell &cell = a_cells[coords.get_index()];

    if (cell.fresh == fresh)
      return;

    cell.fresh = fresh;

    NodeID node = cell.head;
    while (node < MAX_NODES) {
      out.push_back(node);
      node = a_links[node].next;
    }
  }

  void append_xyz(std::vector<NodeID> &out, const CellCoords &coords) {
    for (int32_t dz = 0; dz <= 1; dz++)
      for (int32_t dy = 0; dy <= 1; dy++)
        for (int32_t dx = 0; dx <= 1; dx++)
          append_nodes(out,
                       CellCoords{coords.x + dx, coords.y + dy, coords.z + dz});
  }

  void append_xy(std::vector<NodeID> &out, CellCoords coords) {
    for (int32_t dy = 0; dy <= 1; dy++)
      for (int32_t dx = 0; dx <= 1; dx++)
        append_nodes(out, coords.delta(dx, dy, 0));
  }

  void append_xz(std::vector<NodeID> &out, CellCoords coords) {
    for (int32_t dz = 0; dz <= 1; dz++)
      for (int32_t dx = 0; dx <= 1; dx++)
        append_nodes(out, coords.delta(dx, 0, dz));
  }

  void append_yz(std::vector<NodeID> &out, CellCoords coords) {
    for (int32_t dz = 0; dz <= 1; dz++)
      for (int32_t dy = 0; dy <= 1; dy++)
        append_nodes(out, coords.delta(0, dy, dz));
  }

public:
  void lookup_area(std::vector<NodeID> &dest, const Vector3 &pos) {
    increment_fresh();
    dest.clear();

    const Vector3 offset = Vector3{-1, -1, -1} * node_size_max;

    CellCoords coords(pos + offset);

    append_xyz(dest, coords);
  }

  void walk(std::vector<NodeID> &out, const Vector3 &begin,
            const Vector3 &end) {
    increment_fresh();
    out.clear();

    Vector3 offset = Vector3{-1, -1, -1} * node_size_max;

    Vector3 begin_offset = begin + offset;

    append_xyz(out, CellCoords(begin_offset));

    if (begin.is_equal_approx(end))
      return;

    TraversalAW3D traversal(begin_offset, end + offset, cell_size);

    CellCoords cell_coords(traversal);

    while (true) {

      if (traversal.should_x()) {
        traversal.x.step();

        if (traversal.x.is_finished())
          break;

        cell_coords.set_x(traversal.x.voxel);

        append_yz(out, cell_coords.delta(traversal.x.voxel_step_01, 0, 0));
      }

      else if (traversal.should_y()) {
        traversal.y.step();

        if (traversal.y.is_finished())
          break;

        cell_coords.set_y(traversal.y.voxel);

        append_xz(out, cell_coords.delta(0, traversal.y.voxel_step_01, 0));
      } else {
        traversal.z.step();

        if (traversal.z.is_finished())
          break;

        cell_coords.set_z(traversal.z.voxel);

        append_xy(out, cell_coords.delta(0, 0, traversal.z.voxel_step_01));
      }
    }
  }

  void insert(NodeID node, const Vector3 &pos) {
    if (node >= MAX_NODES)
      return;

    CellCoords coords(pos);

    CellIndex cell_index = coords.get_index();

    CellLink &link = a_links[node];

    if (link.cell_index == cell_index)
      return;

    unlink(node);

    Cell &cell = a_cells[cell_index];

    if (cell.head < MAX_NODES)
      a_links[cell.head].prev = node;

    link.next = cell.head;
    link.cell_index = cell_index;

    cell.head = node;
  }

  void unlink(NodeID id) {

    if (id >= MAX_NODES)
      return;

    CellLink &link = a_links[id];

    if (link.prev < MAX_NODES)
      a_links[link.prev].next = link.next;

    if (link.next < MAX_NODES)
      a_links[link.next].prev = link.prev;

    if (link.cell_index != CELL_NULL) {
      Cell &cell = a_cells[link.cell_index];
      if (cell.head == id)
        cell.head = link.next;
    }

    link.next = NODE_NULL;
    link.prev = NODE_NULL;
    link.cell_index = CELL_NULL;
  }
};

inline static void test() {
  using type = SpatialHash<uint16_t, std::ratio<1, 1>, 1024, 32, 32, 8>;
  type test;
  std::vector<type::NodeID> out;

  test.walk(out, Vector3{}, Vector3{});
  test.insert(0, Vector3{});
  test.unlink(0);
}
} // namespace godot

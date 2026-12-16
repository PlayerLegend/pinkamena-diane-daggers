#pragma once

#include <cassert>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <vector>

namespace godot {
template <typename NodeIDType, size_t _MAX_NODES, size_t ARRAY_WIDTH>
class SpatialHashPlaneID {
  float node_size = 1.0;
  float node_size_squared = 1.0;
  float cell_size = node_size * 2.0;

  static constexpr bool is_pow2(std::size_t n) {
    return n != 0 && (n & (n - 1)) == 0;
  }

  int32_t f2i(float f) const { return (int32_t)std::floor(f / cell_size); }

public:
  using NodeID = NodeIDType;
  static constexpr NodeID NODE_NULL = -1;
  static constexpr size_t MAX_NODES = _MAX_NODES;

private:
  using CellIndex = uint16_t;
  using NodeInstance = uint64_t;

  Basis basis;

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
  static_assert(NODE_NULL >= MAX_NODES);

  std::array<NodeLink, MAX_NODES> a_links;
  std::array<NodeID, ARRAY_WIDTH * ARRAY_WIDTH> a_cells;
  std::array<Vector3, MAX_NODES> a_positions;

  NodeID wrap(size_t n) const {
    static constexpr size_t mask = ARRAY_WIDTH - 1;
    return n & mask;
  }
  struct CellSpan {
    int32_t first;
    int32_t last;
  };

  Vector2 project_to_plane(const Vector3 &pos) const {
    return Vector2{pos.dot(basis.get_column(0)), pos.dot(basis.get_column(2))};
  }

  CellSpan cell_span(float a, float b) const {
    const int32_t first = f2i(std::min(a, b) - node_size);
    const int32_t last = std::min(f2i(std::max(a, b) + node_size),
                                  first + (int32_t)ARRAY_WIDTH - 1);
    return {first, last};
  }

  static CellIndex get_cell_index(int32_t x, int32_t y) {
    constexpr int32_t mask = ARRAY_WIDTH - 1;
    return (y & mask) + ARRAY_WIDTH * (x & mask);
  }

  Vector2i get_cell_coords(Vector3 pos) const {
    const Vector2 p = project_to_plane(pos);
    return Vector2i{f2i(p.x), f2i(p.y)};
  }

  NodeID next(NodeID node) const {
    if (node < MAX_NODES)
      return a_links[node].next;
    return NODE_NULL;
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
      a_links[cell].prev = node;

    link.next = cell;
    link.cell_index = cell_index;
    cell = node;
  }

  void lookup_area(std::vector<NodeID> &dest, const Vector3 &pos) const {
    dest.resize(0);

    std::array<NodeID, 4> heads = lookup_area(pos);

    for (NodeID node : heads) {
      while (node < MAX_NODES) {

        if (pos.distance_squared_to(a_positions[node]) < node_size_squared)
          dest.push_back(node);

        node = next(node);
      }
    }
  }

  void unlink(NodeID id) {
    assert(id < MAX_NODES);
    NodeLink &link = a_links[id];

    if (link.prev < MAX_NODES)
      a_links[link.prev].next = link.next;

    if (link.next < MAX_NODES)
      a_links[link.next].prev = link.prev;

    if (link.cell_index != NodeLink::CELL_NULL) {
      NodeID &cell = a_cells[link.cell_index];
      if (cell == id)
        cell = link.next;
    }

    link.next = NODE_NULL;
    link.prev = NODE_NULL;
    link.cell_index = NodeLink::CELL_NULL;
  }

  // Ray vs sphere. `dir` must be normalized.
  // Returns true if the ray hits within [0, max_dist]; t_out is the distance
  // along the ray to the hit. If the origin starts inside the sphere, t_out =
  // 0.
  static inline bool ray_sphere_intersect(Vector3 origin, Vector3 dir,
                                          Vector3 center, float radius,
                                          float max_dist, float &t_out) {
    const Vector3 oc = center - origin;
    const float tca = oc.dot(dir); // distance to closest approach
    const float d2 = oc.length_squared() - tca * tca;
    const float r2 = radius * radius;

    if (d2 > r2)
      return false; // ray misses

    const float thc = Math::sqrt(r2 - d2);
    const float t_near = tca - thc;
    const float t_far = tca + thc;

    if (t_far < 0.0f)
      return false; // sphere is entirely behind the origin

    const float t = t_near < 0.0f ? 0.0f : t_near; // origin inside sphere
    if (t > max_dist)
      return false;

    t_out = t;
    return true;
  }

private:
  // Per-axis state for the grid traversal (Amanatides & Woo).
  struct AxisTraversal {
    int32_t step = 1;
    float t_max = INFINITY;
    float t_delta = INFINITY;

    // Initialization phase for a single axis.
    // u: ray origin on this axis, v: ray direction on this axis,
    // x: voxel coordinate of the origin on this axis.
    AxisTraversal(float u, float v, int32_t x, float cell_size) {

      if (v == 0.0f)
        return; // ray never moves on this axis, so it never steps

      step = v > 0.0f ? 1 : -1;

      const int32_t next_boundary = step > 0 ? x + 1 : x;
      t_max = (next_boundary * cell_size - u) / v;
      t_delta = cell_size / std::abs(v);
    }
  };

  void append_cell_nodes(std::vector<NodeID> &out, int32_t x, int32_t y) const {
    NodeID node = a_cells[get_cell_index(x, y)];
    while (node < MAX_NODES) {
      out.push_back(node);
      node = next(node);
    }
  }

  // The 2x2 block of cells anchored at (x, y). Because the ray is shifted by
  // -node_size, this block covers every cell that could hold a node whose
  // sphere touches the ray at this point.
  void append_footprint_nodes(std::vector<NodeID> &out, int32_t x,
                              int32_t y) const {
    for (int32_t dy = 0; dy <= 1; dy++)
      for (int32_t dx = 0; dx <= 1; dx++)
        append_cell_nodes(out, x + dx, y + dy);
  }

public:
  void walk(std::vector<NodeID> &out, const Vector3 &begin,
            const Vector3 &end) const {
    out.clear();

    // Ray is u + t*v for t in [0, 1], shifted so the footprint covers the
    // ray's inflated extent (same trick as lookup_area).
    const Vector2 shift{node_size, node_size};
    const Vector2 u = project_to_plane(begin) - shift;
    const Vector2 v = (project_to_plane(end) - shift) - u;

    int32_t x = f2i(u.x);
    int32_t y = f2i(u.y);
    const int32_t end_x = f2i(u.x + v.x);
    const int32_t end_y = f2i(u.y + v.y);

    AxisTraversal axis_x(u.x, v.x, x, cell_size);
    AxisTraversal axis_y(u.y, v.y, y, cell_size);

    // Each iteration crosses exactly one voxel boundary, so the iteration
    // count is the Manhattan distance between start and end voxels. Past
    // ARRAY_WIDTH * 2 the wrapped grid has been fully covered.
    const int32_t iterations = std::min(
        std::abs(end_x - x) + std::abs(end_y - y), (int32_t)ARRAY_WIDTH * 2);

    append_footprint_nodes(out, x, y);

    for (int32_t i = 0; i < iterations; i++) {
      if (axis_x.t_max < axis_y.t_max) {
        axis_x.t_max += axis_x.t_delta;
        x += axis_x.step;

        // Moving along x reveals one new column of the footprint.
        const int32_t new_column = axis_x.step > 0 ? x + 1 : x;
        append_cell_nodes(out, new_column, y);
        append_cell_nodes(out, new_column, y + 1);
      } else {
        axis_y.t_max += axis_y.t_delta;
        y += axis_y.step;

        // Moving along y reveals one new row of the footprint.
        const int32_t new_row = axis_y.step > 0 ? y + 1 : y;
        append_cell_nodes(out, x, new_row);
        append_cell_nodes(out, x + 1, new_row);
      }
    }
  }

  Vector3 dir_to_centroid(NodeID node) const {
    if (node >= MAX_NODES)
      return Vector3{};

    const Vector3 &position = a_positions[node];

    static std::vector<NodeID> ids;

    lookup_area(ids, position);

    size_t count = 0;
    Vector3 sum = Vector3{};

    for (NodeID id : ids) {
      if (id == node)
        continue;

      sum += a_positions[id];
      count++;
    }

    if (!count)
      return Vector3{};

    return (sum / (double)count) - position;
  }

  float get_node_size() const { return node_size; }

  SpatialHashPlaneID() { a_cells.fill(NODE_NULL); }
};
} // namespace godot

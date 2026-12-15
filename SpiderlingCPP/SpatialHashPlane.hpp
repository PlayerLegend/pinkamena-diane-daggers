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

public:
  using NodeID = uint16_t;
  static constexpr NodeID NODE_NULL = -1;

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

  NodeID raycast(Vector3 origin, Vector3 direction) const {
    const float ray_length = direction.length();
    if (ray_length <= CMP_EPSILON) {
      UtilityFunctions::push_warning("Bad direction in raycast ", direction);
      return NODE_NULL;
    }
    direction /= ray_length;

    const Vector2 start = project_to_plane(origin);
    const Vector2 end = project_to_plane(origin + direction * ray_length);

    const CellSpan span_u = cell_span(start.x, end.x);
    const CellSpan span_v = cell_span(start.y, end.y);

    NodeID nearest_node = NODE_NULL;
    float nearest_hit_dist = ray_length;

    for (int32_t cell_u = span_u.first; cell_u <= span_u.last; cell_u++) {
      for (int32_t cell_v = span_v.first; cell_v <= span_v.last; cell_v++) {
        for (NodeID node = a_cells[get_cell_index(cell_u, cell_v)];
             node < MAX_NODES; node = a_links[node].next) {

          float hit_dist;
          if (!ray_sphere_intersect(origin, direction, a_positions[node],
                                    node_size, nearest_hit_dist, hit_dist))
            continue;

          if (nearest_node == NODE_NULL || hit_dist < nearest_hit_dist) {
            nearest_hit_dist = hit_dist;
            nearest_node = node;
          }
        }
      }
    }

    return nearest_node;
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

  SpatialHashPlaneID() { a_cells.fill(NODE_NULL); }
};
} // namespace godot

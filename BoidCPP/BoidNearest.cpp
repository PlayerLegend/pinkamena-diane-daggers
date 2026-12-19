#include "BoidNearest.hpp"

using namespace nearest;

template <typename NodeID, std::size_t N>
size_t NodeNearest<NodeID, N>::find_destination(float new_distance) const {
  size_t near = nearest;
  size_t far = wrap(near - 1);

  while (near != far) {
    size_t span = wrap(far - near);
    size_t mid = wrap(near + span / 2);

    if (distance[mid] < new_distance)
      near = wrap(mid + 1);
    else
      far = mid;
  }

  return near;
}

template <typename NodeID, std::size_t N>
void NodeNearest<NodeID, N>::shift_index(std::size_t pos) {
  size_t far = wrap(nearest - 1);
  size_t near = wrap(far - 1);

  while (far != pos) {
    distance[far] = distance[near];
    id[far] = id[near];

    far = near;
    near = wrap(near - 1);
  }
}

template <typename NodeID, std::size_t N> void NodeNearest<NodeID, N>::clear() {

  for (size_t i = 0; i < N; i++) {
    id[i] = NODE_NULL;
    distance[i] = INFINITY;
  }

  nearest = 0;
  count = 0;

  node_set.clear();
}

template <typename NodeID, std::size_t N>
void NodeNearest<NodeID, N>::insert(NodeID new_id, float new_distance) {
  size_t last = wrap(nearest - 1);

  if (distance[last] < new_distance)
    return;

  if (node_set.find(new_id) != node_set.end())
    return;

  if (count == N)
    node_set.erase(id[last]);

  if (new_distance < distance[nearest]) {
    nearest = wrap(nearest - 1);
    id[nearest] = new_id;
    distance[nearest] = new_distance;
  } else {
    size_t dest = find_destination(new_distance);
    shift_index(dest);
    id[dest] = new_id;
    distance[dest] = new_distance;
  }

  node_set.insert(new_id);

  if (count < N)
    count++;
}

// template <typename NodeID, std::size_t N>
// std::size_t NodeNearest<NodeID, N>::count_within(float radius) {
//   for (size_t i = 0; i < count; i++) {

//     if (distance[wrap(nearest + i)] > radius)
//       return i;
//   }

//   return count;
// }

// template <std::size_t N>
// void NodeNearest<N>::refresh(const NodeArrays &arrays, Vector3 position,
//                              uint8_t type_index) {
//   static std::vector<NodeID> ids;

//   ids.resize(0);

//   for (int i = count - 1; i >= 0; i--) {
//     NodeID node = get_node(i);
//     if (arrays.node_is_type_index(node, type_index))
//       ids.push_back(node);
//   }

//   clear();

//   for (auto i : ids)
//     insert(arrays, position, i);
// }

// template <std::size_t N>
// void NodeNearest<N>::refresh(const NodeArrays &arrays,
//                              const std::vector<NodeTarget> &targets) {
//   static std::vector<NodeID> ids;

//   ids.resize(0);

//   for (int i = count - 1; i >= 0; i--) {
//     NodeID node = get_node(i);
//     if (arrays.node_is_valid(node))
//       ids.push_back(node);
//   }

//   clear();

//   for (auto i : ids)
//     insert(i, nearest_distance2(arrays, targets, i));
// }

namespace nearest {
template class NodeNearest<uint16_t, 16>;
template class NodeNearest<uint16_t, 8>;
template class NodeNearest<uint16_t, 4>;
} // namespace nearest

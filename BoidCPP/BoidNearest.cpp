#include "BoidNearest.hpp"
#include "BoidArrays.hpp"

using namespace godot;

template <std::size_t N>
size_t BoidNearest<N>::find_destination(float new_distance) const {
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

template <std::size_t N> void BoidNearest<N>::shift_index(std::size_t pos) {
  size_t far = wrap(nearest - 1);
  size_t near = wrap(far - 1);

  while (far != pos) {
    distance[far] = distance[near];
    id[far] = id[near];

    far = near;
    near = wrap(near - 1);
  }
}

template <std::size_t N>
void BoidNearest<N>::insert(BoidID new_id, float new_distance) {
  size_t last = wrap(nearest - 1);

  if (distance[last] < new_distance)
    return;

  if (boid_set.find(new_id) != boid_set.end())
    return;

  if (count == N)
    boid_set.erase(id[last]);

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

  boid_set.insert(new_id);

  if (count < N)
    count++;
}

template <std::size_t N>
void BoidNearest<N>::insert(const BoidArrays &arrays, Vector3 position,
                            BoidID new_id) {
  float distance2 = position.distance_squared_to(arrays.pos[new_id]);
  insert(new_id, distance2);
}

template <std::size_t N>
void BoidNearest<N>::refresh(const BoidArrays &arrays, Vector3 position,
                             uint8_t type_index) {
  static std::vector<BoidID> ids;

  ids.resize(0);

  for (int i = count - 1; i >= 0; i--) {
    BoidID boid = get_boid(i);
    if (arrays.boid_is_type_index(boid, type_index))
      ids.push_back(boid);
  }

  clear();

  for (auto i : ids)
    insert(arrays, position, i);
}

static double nearest_distance2(const BoidArrays &arrays,
                                const std::vector<BoidTarget> &targets,
                                BoidID new_id) {

  float best = INFINITY;

  const Vector3 &boid_pos = arrays.pos[new_id];

  for (const auto &target : targets) {
    float dist2 = target.position.distance_squared_to(boid_pos);
    if (dist2 < best)
      best = dist2;
  }

  return best;
}

template <std::size_t N>
void BoidNearest<N>::refresh(const BoidArrays &arrays,
                             const std::vector<BoidTarget> &targets) {
  static std::vector<BoidID> ids;

  ids.resize(0);

  for (int i = count - 1; i >= 0; i--) {
    BoidID boid = get_boid(i);
    if (arrays.boid_is_valid(boid))
      ids.push_back(boid);
  }

  clear();

  for (auto i : ids)
    insert(i, nearest_distance2(arrays, targets, i));
}

template <std::size_t N>
std::size_t BoidNearest<N>::count_within(float radius) {
  for (size_t i = 0; i < count; i++) {

    if (distance[wrap(nearest + i)] > radius)
      return i;
  }

  return count;
}

template <std::size_t N> void BoidNearest<N>::clear() {

  for (size_t i = 0; i < N; i++) {
    id[i] = BOID_NULL;
    distance[i] = INFINITY;
  }

  nearest = 0;
  count = 0;

  boid_set.clear();
}

namespace godot {
template class BoidNearest<16>;
template class BoidNearest<4>;
} // namespace godot

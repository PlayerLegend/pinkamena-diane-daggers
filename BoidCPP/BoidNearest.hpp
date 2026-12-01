#include "BoidDefs.hpp"
#include <array>
#include <cstddef>
#include <math.h>

namespace godot {
template <std::size_t B> class BoidNearest {
  static constexpr std::size_t N = 1 << B;

  std::array<BoidID, N> id;
  std::array<float, N> distance;
  size_t nearest = 0;
  size_t wrap(size_t n) const {
    constexpr std::size_t Nmask = N - 1;
    return n & Nmask;
  }

  size_t find_destination(float new_distance) {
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

  void insert(BoidID new_id, float new_distance) {
    size_t last = wrap(nearest - 1);

    if (distance[last] < new_distance)
      return;

    if (new_distance < distance[nearest]) {
      nearest = wrap(nearest - 1);
      id[nearest] = new_id;
      distance[nearest] = new_distance;
    } else {
      size_t dest = find_destination(new_distance);
      id[dest] = new_id;
      distance[dest] = new_distance;
    }
  }

  BoidNearest() {
    for (size_t i = 0; i < N; i++) {
      id[i] = BOID_NULL;
      distance[i] = INFINITY;
    }
  }
};

} // namespace godot

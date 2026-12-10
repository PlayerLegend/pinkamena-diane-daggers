#pragma once

#include "BoidDefs.hpp"
#include <array>
#include <cstddef>
#include <godot_cpp/variant/vector3.hpp>
#include <math.h>
#include <unordered_set>
#include <vector>

namespace godot {

struct BoidTarget {
  Vector3 position;
  Vector3 direction;
};

class BoidArrays;

template <std::size_t N> class BoidNearest {
  static constexpr bool is_pow2(std::size_t n) {
    return n != 0 && (n & (n - 1)) == 0;
  }

  static_assert(is_pow2(N), "BoidNearest size must be a power of 2");

private:
  std::array<BoidID, N> id;
  std::array<float, N> distance;
  size_t nearest = 0;
  size_t count = 0;

  static size_t wrap(size_t n) {
    constexpr std::size_t Nmask = N - 1;
    return n & Nmask;
  }

  size_t find_destination(float new_distance) const;

  void shift_index(std::size_t pos);

  void insert(BoidID new_id, float new_distance);

public:
  std::unordered_set<BoidID> boid_set;

  bool contains(BoidID boid) { return boid_set.find(boid) != boid_set.end(); }

  void insert(const BoidArrays &arrays, Vector3 position, BoidID new_id);

  std::size_t size() const { return count; }

  std::size_t count_within(float radius);

  BoidID get_boid(size_t i) { return id[wrap(nearest + i)]; }
  float get_distance(size_t i) { return distance[wrap(nearest + i)]; }

  void clear();
  void refresh(const BoidArrays &arrays, Vector3 position, uint8_t type_index);
  void refresh(const BoidArrays &arrays,
               const std::vector<BoidTarget> &targets);

  BoidNearest() { clear(); }
};

} // namespace godot

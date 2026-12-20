#include "BoidDir.hpp"
#include "BoidSim.hpp"

namespace BoidSim {
Vector3 compute_steering(const TypeArrays &arrays, const BoidType &type,
                         const Vector3 *target_pos, const Vector3 *target_dir,
                         NodeID node) {

  TypeArrays::LocalSums sums(arrays, node);

  TypeArrays::FlockConstRef state(arrays, node);

  Vector3 dir = BoidDir::separation(type, sums.dir_to_centroid) +       //
                BoidDir::alignment(type, sums.velocity) +               //
                BoidDir::cohesion(type, sums.dir_to_centroid) +         //
                BoidDir::bounds(type, state.position, state.velocity) + //
                BoidDir::height(type, state.position, state.velocity) + //
                BoidDir::avoid(type, state.avoid);

  if (target_pos && target_dir)
    dir += BoidDir::chase(type, state.position, *target_pos, *target_dir);

  if (state.position.y < type.floor_height)
    dir.y = 10.0;
  else if (state.position.y < type.floor_height + 0.01)
    dir.y = 1.0;

  return dir;
}
} // namespace BoidSim

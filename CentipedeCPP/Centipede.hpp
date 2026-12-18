#pragma once

#include "CentipedeConfig.hpp"
#include <godot_cpp/classes/multi_mesh.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/script.hpp>
#include <godot_cpp/variant/typed_array.hpp>

#include <godot_cpp/variant/utility_functions.hpp>
#include <vector>

namespace godot {
class CentipedeBase {
  static constexpr size_t RECENT_WINDOW = 4;

  Vector3 animation_lastpos = Vector3{};
  double interp_fac = 0;
  double animation_time = 0;
  double travel_frac = 0;
  int head_index = 0;

public:
  struct PathNode {
    Vector3 position = Vector3{};
    Quaternion rotation = Quaternion{0, 0, 0, 1};
    Transform3D lerp(const PathNode &other, double fac) const {
      Vector3 pos = position.lerp(other.position, fac);
      Quaternion rot = rotation.slerp(other.rotation, fac);
      return Transform3D(Basis(rot), pos);
    }
  };

private:
  template <typename T> class Ring {

  private:
    std::vector<T> data;

  public:
    void assign(size_t n, const T &fill) { data.assign(n, fill); }
    size_t size() const { return data.size(); }
    size_t wrap(size_t n) const {
      const size_t s = (size_t)data.size();
      return ((n % s) + s) % s;
    }

    T &operator[](size_t n) { return data[wrap(n)]; }
  };

  Ring<PathNode> path;

public:
  double animation_distance = 20.0;
  double segment_spacing = 1.0;

  PathNode &operator[](size_t n) { return path[n]; }

  void advance(const Transform3D &xform);

  Transform3D get_segment_transform(size_t i) {
    size_t prev = i + head_index;
    size_t next = prev + 1;
    return path[next].lerp(path[prev], interp_fac);
  }

  double get_animation_time(int i) const {
    double result = animation_time - (segment_spacing / animation_distance) * i;
    result -= std::floor(result);
    return result;
  };

  void initialize(size_t n, const Transform3D &xform) {
    path.assign(n + 1 + RECENT_WINDOW,
                PathNode{xform.origin, xform.basis.get_rotation_quaternion()});
  }
};

class Centipede : public Node3D {
  GDCLASS(Centipede, Node3D)

  CentipedeBase path;

  std::vector<Ref<MultiMeshCount>> segment_multimeshes;

  void setup_multiplayer();
  void advance_targets();
  void advance_children();
  void set_children_visuals();
  void setup_arrays();

  void set_mmi_transforms();

  TypedArray<CentipedeConfig> config;

  void setup_config();

protected:
  static void _bind_methods();

public:
  void _notification(int p_what);
  void set_segment_spacing(double v) {
    if (!(v > 0.0) || !std::isfinite(v)) {
      ERR_PRINT("Centipede: segment_spacing must be > 0 and finite.");
      return;
    }
    path.segment_spacing = v;
  }

  double get_segment_spacing() const { return path.segment_spacing; }

  double get_animation_time(int i) const { return path.get_animation_time(i); };

  void set_config(const TypedArray<CentipedeConfig> &val) { config = val; }

  TypedArray<CentipedeConfig> get_config() { return config; }
};
} // namespace godot

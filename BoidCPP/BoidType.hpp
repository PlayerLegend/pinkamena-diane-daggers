#pragma once

#include <godot_cpp/classes/audio_stream.hpp>
#include <godot_cpp/classes/material.hpp>
#include <godot_cpp/classes/mesh.hpp>
#include <godot_cpp/classes/resource.hpp>

#include "MultiMeshCount.hpp"

namespace BoidSim {
class BoidType : public godot::Resource {
  GDCLASS(BoidType, Resource)

public:
  int id = -1;

  godot::Ref<godot::MultiMeshCount> mesh;
  godot::Ref<godot::AudioStream> idle_sound;
  int max_count = 2000;
  int health = 1;
  float max_speed = 10;
  float min_speed = 4.0;
  float acceleration = 1.0;
  float friction = 0.0;
  float chase_dot = 0.0;

  float weight_separation = 1.0;
  float weight_alignment = 0.1;
  float weight_cohesion = 0.1;
  float weight_floor = 1.0;
  float weight_bounds = 0.3;
  float weight_obstacles = 1.0;
  float weight_avoidance = 1.0;
  float weight_chase = 1.2;
  float weight_ceiling = 0.1;

  float radius_collision = 0.5;

  float floor_height = 0;

  float ceiling_height = 1.5;

  float height_target = 0.5;

  float turn_rate = 4.0;

  int gib_count = 0;
  bool drops_xtal = false;
  bool cowardly = false;

  static void _bind_methods();

#define BOID_PROP(T, N)                                                        \
  void set_##N(T v) { N = v; }                                                 \
  T get_##N() const { return N; }

  BOID_PROP(godot::Ref<godot::MultiMeshCount>, mesh)
  BOID_PROP(godot::Ref<godot::AudioStream>, idle_sound)
  BOID_PROP(int, id)
  BOID_PROP(int, health)
  BOID_PROP(int, max_count)
  BOID_PROP(float, max_speed)
  BOID_PROP(float, min_speed)
  BOID_PROP(float, acceleration)
  BOID_PROP(float, friction)
  BOID_PROP(float, chase_dot)
  BOID_PROP(float, weight_separation)
  BOID_PROP(float, weight_alignment)
  BOID_PROP(float, weight_cohesion)
  BOID_PROP(float, weight_floor)
  BOID_PROP(float, weight_bounds)
  BOID_PROP(float, weight_obstacles)
  BOID_PROP(float, weight_chase)
  BOID_PROP(float, weight_ceiling)
  BOID_PROP(float, radius_collision)
  BOID_PROP(float, floor_height)
  BOID_PROP(float, ceiling_height)
  BOID_PROP(float, height_target)
  BOID_PROP(float, turn_rate)
  BOID_PROP(int, gib_count)
  BOID_PROP(bool, drops_xtal)
  BOID_PROP(bool, cowardly)

#undef BOID_PROP
};
} // namespace BoidSim

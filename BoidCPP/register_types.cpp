#include "register_types.hpp"

#include "Centipede.hpp"
#include "GibSim.hpp"
#include "MultiMeshCount.hpp"
#include "SpatialHashPlaneNode3D.hpp"
#include "SpiderlingSim.hpp"
#include "SpiderlingState.hpp"
#include "TrackMMI.hpp"
#include "XtalPickupSim.hpp"
#include "boid.hpp"
#include "physics_character.hpp"

#include <gdextension_interface.h>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/defs.hpp>
#include <godot_cpp/godot.hpp>

using namespace godot;

void initialize_boidsim(ModuleInitializationLevel p_level) {
  if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
    return;
  }

  GDREGISTER_CLASS(BoidType);
  GDREGISTER_CLASS(BoidState);
  GDREGISTER_CLASS(BoidSim);
  GDREGISTER_CLASS(BoidFlockSpatialHash);
  GDREGISTER_CLASS(SpatialHashPlaneNode3D);
  GDREGISTER_CLASS(SpiderlingState);
  GDREGISTER_CLASS(SpiderlingSim);
  GDREGISTER_CLASS(MMITarget);
  GDREGISTER_CLASS(MMITracker);

  GDREGISTER_CLASS(MultiMeshCount);
  GDREGISTER_CLASS(MultiMeshUser3D);
  GDREGISTER_CLASS(MultiMeshCountInstance3D);
  GDREGISTER_CLASS(MultiMeshCountManager);

  GDREGISTER_CLASS(GibSim);
  GDREGISTER_CLASS(XtalPickupPlayer);
  GDREGISTER_CLASS(XtalPickupSpider);
  GDREGISTER_CLASS(XtalPickupSim);

  GDREGISTER_CLASS(PhysicsCollision);
  GDREGISTER_CLASS(PhysicsCharacter);

  GDREGISTER_CLASS(Centipede);
  GDREGISTER_CLASS(CentipedeConfig);
}

void uninitialize_boidsim(ModuleInitializationLevel p_level) {
  if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
    return;
  }
}

extern "C" {
GDExtensionBool GDE_EXPORT
boidsim_init(GDExtensionInterfaceGetProcAddress p_get_proc_address,
             const GDExtensionClassLibraryPtr p_library,
             GDExtensionInitialization *r_initialization) {
  godot::GDExtensionBinding::InitObject init_obj(p_get_proc_address, p_library,
                                                 r_initialization);

  init_obj.register_initializer(initialize_boidsim);
  init_obj.register_terminator(uninitialize_boidsim);
  init_obj.set_minimum_library_initialization_level(
      MODULE_INITIALIZATION_LEVEL_SCENE);

  return init_obj.init();
}
}

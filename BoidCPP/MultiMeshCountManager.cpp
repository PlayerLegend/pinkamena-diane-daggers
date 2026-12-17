#include "TrackMMI.hpp"

using namespace godot;

void MultiMeshCountManager::create_instances() {
  for (int i = 0; i < multimeshes.size(); i++) {
    Ref<MultiMeshCount> mm = multimeshes[i];

    if (!mm.is_valid()) {
      UtilityFunctions::push_warning(
          "MultiMeshCountManager: null entry at index ", i);
      continue;
    }

    MultiMeshCountInstance3D *mmi = memnew(MultiMeshCountInstance3D);

    mmi->set_multimesh(mm);

    add_child(mmi);
  }
}

void MultiMeshCountManager::_notification(int p_what) {
  if (Engine::get_singleton()->is_editor_hint()) {
    return;
  }

  switch (p_what) {
  case NOTIFICATION_READY:
    create_instances();
    return;
  }
}

void MultiMeshCountManager::_bind_methods() {
  ClassDB::bind_method(D_METHOD("set_multimeshes", "multimeshes"),
                       &MultiMeshCountManager::set_multimeshes);
  ClassDB::bind_method(D_METHOD("get_multimeshes"),
                       &MultiMeshCountManager::get_multimeshes);

  ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "multimeshes",
                            PROPERTY_HINT_ARRAY_TYPE, "MultiMeshCount"),
               "set_multimeshes", "get_multimeshes");
}

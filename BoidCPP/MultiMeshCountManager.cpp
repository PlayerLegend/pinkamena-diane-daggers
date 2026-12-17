#include "MultiMeshCount.hpp"
#include <unordered_set>

using namespace godot;

void MultiMeshCountManager::create_instances() {
  std::unordered_set<uint64_t> seen;

  for (int i = 0; i < multimeshes.size(); i++) {
    Ref<MultiMeshCount> mm = multimeshes[i];

    if (!mm.is_valid()) {
      UtilityFunctions::push_warning(
          "MultiMeshCountManager: null entry at index ", i);
      continue;
    }

    if (!seen.insert(mm->get_instance_id()).second) {
      UtilityFunctions::push_warning(
          "MultiMeshCountManager: duplicate entry at index ", i);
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

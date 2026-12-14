#include "BoidSound.hpp"

using namespace godot;

BoidSound::BoidSoundType *BoidSound::get_type(BoidID boid) {
  if (!arrays.boid_is_valid(boid))
    return nullptr;

  uint8_t type_index = arrays.type_index[boid];

  if (type_index >= types.size())
    return nullptr;

  BoidSoundType &sound_type = types[type_index];

  if (!sound_type.is_valid)
    return nullptr;

  return &sound_type;
}

static float get_boid_distance(const BoidArrays &arrays, Vector3 player,
                               BoidID boid) {
  return (player - arrays.pos[boid]).length_squared();
}

void BoidSound::BoidSoundType::assign_voice(BoidID boid) {

  auto pair = used_voices.find(boid);
  if (pair != used_voices.end())
    return;

  if (free_voices.empty()) {
    UtilityFunctions::push_error("Too many voices assigned, shouldn't happen");
    return;
  }

  AudioStreamPlayer3D *new_voice = free_voices.top();

  float pitch_variation = 0.1;
  float pitch_scale =
      1.0 + UtilityFunctions::randf_range(-pitch_variation, pitch_variation);
  new_voice->set_pitch_scale(pitch_scale);
  new_voice->play(idle_sound_length * UtilityFunctions::randf_range(0, 1));
  used_voices[boid] = new_voice;
  free_voices.pop();
}
void BoidSound::BoidSoundType::start_frame(const BoidArrays &arrays,
                                           Vector3 player) {
  nearest.refresh(arrays, player, type_index);
}

void BoidSound::BoidSoundType::insert(const BoidArrays &arrays, Vector3 player,
                                      BoidID boid) {
  nearest.insert(arrays, player, boid);
}

void BoidSound::BoidSoundType::finish_frame(const BoidArrays &arrays) {
  stale_voice_count = 0;

  prune_voices(arrays);

  for (size_t i = 0, max = nearest.size(); i < max; i++)
    assign_voice(nearest.get_boid(i));

  for (auto &pair : used_voices)
    pair.second->set_position(arrays.pos[pair.first]);
}

void BoidSound::process(Vector3 player) {

  const size_t boid_count = arrays.get_boid_count();

  for (auto &type : types)
    type.start_frame(arrays, player);

  for (size_t boid = 0; boid < boid_count; boid++) {
    BoidSoundType *type = get_type(boid);

    if (!type)
      continue;

    type->insert(arrays, player, boid);
  }

  for (auto &type : types)
    type.finish_frame(arrays);
}

void BoidSound::BoidSoundType::prune_voices(const BoidArrays &arrays) {
  static std::vector<BoidID> bad;

  bad.clear();

  for (auto &pair : used_voices)
    if (!arrays.boid_is_type_index(pair.first, type_index) ||
        !nearest.contains(pair.first))
      bad.push_back(pair.first);

  for (auto boid : bad) {
    AudioStreamPlayer3D *free = used_voices[boid];
    free->stop();
    free_voices.push(free);
    used_voices.erase(boid);
  }
}

BoidSound::BoidSound(const BoidArrays &a, Node *p) : arrays(a), parent(p) {}

BoidSound::BoidSoundType::BoidSoundType(const BoidArrays &a, Node *parent,
                                        uint8_t type_index_arg)
    : arrays(a), type_index(type_index_arg) {

  Ref<BoidType> type = arrays.get_type_by_index(type_index);

  if (!type.is_valid()) {
    UtilityFunctions::push_error("Null boid type");
    return;
  }

  Ref<AudioStream> idle_sound = type->idle_sound;

  if (!idle_sound.is_valid()) {
    // UtilityFunctions::push_error("Null boid idle sound");
    return;
  }

  idle_sound_length = idle_sound->get_length();

  if (!parent) {
    UtilityFunctions::push_error("Null parent in BoidSoundType constructor");
    return;
  }

  for (int i = 0; i < voice_count; i++) {
    AudioStreamPlayer3D *audio_player = memnew(AudioStreamPlayer3D);
    if (!audio_player) {
      UtilityFunctions::push_error("Failed allocating memory");
      return;
    }

    audio_player->set_stream(idle_sound);
    parent->add_child(audio_player);
    free_voices.push(audio_player);
  }

  is_valid = true;
}

void BoidSound::set_types(const TypedArray<const BoidType> &input) {
  if (!types.empty()) {
    UtilityFunctions::push_warning("Second use of set_types ignored");
    return;
  }

  for (size_t i = 0, max = input.size(); i < max; i++)
    types.emplace_back(arrays, parent, i);
}

#include "BoidSound.hpp"

using namespace godot;
void BoidSound::remove_boid(BoidID boid) {

  auto pair = used_voices.find(boid);

  if (pair == used_voices.end())
    return;

  free_voices.push_back(pair->second);

  used_voices.erase(pair);
}

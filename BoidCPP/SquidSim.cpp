#include "SquidSim.hpp"

using namespace godot;

void SquidType::_bind_methods() {
  ClassDB::bind_method(D_METHOD("get_squid_name"), &SquidType::get_squid_name);
  ClassDB::bind_method(D_METHOD("set_squid_name", "name"),
                       &SquidType::set_squid_name);
  ADD_PROPERTY(PropertyInfo(Variant::STRING, "squid_name"), "set_squid_name",
               "get_squid_name");

  ClassDB::bind_method(D_METHOD("get_squid_health"),
                       &SquidType::get_squid_health);
  ClassDB::bind_method(D_METHOD("set_squid_health", "health"),
                       &SquidType::set_squid_health);
  ADD_PROPERTY(PropertyInfo(Variant::INT, "squid_health"), "set_squid_health",
               "get_squid_health");

  ClassDB::bind_method(D_METHOD("get_squid_skulls"),
                       &SquidType::get_squid_skulls);
  ClassDB::bind_method(D_METHOD("set_squid_skulls", "skulls"),
                       &SquidType::set_squid_skulls);
  ADD_PROPERTY(PropertyInfo(Variant::PACKED_INT32_ARRAY, "squid_skulls"),
               "set_squid_skulls", "get_squid_skulls");
}

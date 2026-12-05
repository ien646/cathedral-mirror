#include <cathedral/project/serialization/engine/nodes/directional_light_node.hpp>

CEREAL_REGISTER_TYPE(cathedral::engine::directional_light_node);
CEREAL_REGISTER_POLYMORPHIC_RELATION(cathedral::engine::node, cathedral::engine::directional_light_node);
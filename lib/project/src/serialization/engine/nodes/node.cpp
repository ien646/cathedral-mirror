#include <cathedral/project/serialization/engine/nodes/node.hpp>

CEREAL_REGISTER_TYPE(cathedral::engine::node);
CEREAL_REGISTER_POLYMORPHIC_RELATION(cathedral::engine::scene_object, cathedral::engine::node);
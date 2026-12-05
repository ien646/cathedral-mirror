#include <cathedral/project/serialization/engine/nodes/text_node.hpp>

CEREAL_REGISTER_TYPE(cathedral::engine::text_node);
CEREAL_REGISTER_POLYMORPHIC_RELATION(cathedral::engine::node, cathedral::engine::text_node);
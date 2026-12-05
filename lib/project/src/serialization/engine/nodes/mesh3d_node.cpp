#include <cathedral/project/serialization/engine/nodes/mesh3d_node.hpp>

CEREAL_REGISTER_TYPE(cathedral::engine::mesh3d_node);
CEREAL_REGISTER_POLYMORPHIC_RELATION(cathedral::engine::node, cathedral::engine::mesh3d_node);
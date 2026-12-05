#include <cathedral/project/serialization/engine/nodes/point_light_node.hpp>

CEREAL_REGISTER_TYPE(cathedral::engine::point_light_node);
CEREAL_REGISTER_POLYMORPHIC_RELATION(cathedral::engine::scene_object, cathedral::engine::point_light_node);
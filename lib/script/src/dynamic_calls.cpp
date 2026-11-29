#include <cathedral/script/dynamic_calls.hpp>

#include <cathedral/engine/nodes/camera2d_node.hpp>
#include <cathedral/engine/nodes/camera3d_node.hpp>
#include <cathedral/engine/nodes/directional_light_node.hpp>
#include <cathedral/engine/nodes/mesh3d_node.hpp>
#include <cathedral/engine/nodes/node.hpp>
#include <cathedral/engine/nodes/point_light_node.hpp>
#include <cathedral/engine/nodes/text_node.hpp>

// NOLINTBEGIN
CATHEDRAL_IMPL_NODE_DYNCALL(cathedral::engine::camera2d_node);
CATHEDRAL_IMPL_NODE_DYNCALL(cathedral::engine::camera3d_node);
CATHEDRAL_IMPL_NODE_DYNCALL(cathedral::engine::directional_light_node);
CATHEDRAL_IMPL_NODE_DYNCALL(cathedral::engine::mesh3d_node);
CATHEDRAL_IMPL_NODE_DYNCALL(cathedral::engine::node);
CATHEDRAL_IMPL_NODE_DYNCALL(cathedral::engine::point_light_node);
CATHEDRAL_IMPL_NODE_DYNCALL(cathedral::engine::text_node);
// NOLINTEND
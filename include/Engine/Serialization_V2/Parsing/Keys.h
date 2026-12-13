#pragma once

#include <string_view>

namespace Serialization::Keys {
    inline constexpr std::string_view WORLD_STATE = "world_state";
    inline constexpr std::string_view TOPOLOGY = "topology";
    inline constexpr std::string_view OBJECTS = "objects";
    inline constexpr std::string_view OBJECT = "object";
    inline constexpr std::string_view NODE_ID = "node_id";
    inline constexpr std::string_view TYPE_ID = "type_id";
    inline constexpr std::string_view CLASS_NAME = "class_name";
    inline constexpr std::string_view PARENTS = "parents";
    inline constexpr std::string_view PARENT = "parent";
    inline constexpr std::string_view CHILDREN = "children";
    inline constexpr std::string_view CHILD = "child";
    inline constexpr std::string_view FIELDS = "fields";
}
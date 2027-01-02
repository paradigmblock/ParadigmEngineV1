// camera.hpp
#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <entt/entt.hpp>

namespace paradigm::camera
{
    struct Camera
    {
        float fov_deg    = 90.0f;
        float near_plane = 0.1f;
        float far_plane  = 100.0f;
    };

    glm::mat4 get_view_matrix(const glm::vec3& pos, const glm::quat& rot);
    glm::mat4 get_projection_matrix(const Camera& cam, float aspect_ratio);
    glm::mat4 get_view_projection(const Camera& cam, const glm::vec3& pos, const glm::quat& rot, float aspect_ratio);
}

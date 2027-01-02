// camera.cpp
#include "camera.hpp"
#include <glm/gtc/matrix_transform.hpp>

namespace paradigm::camera
{
    glm::mat4 get_view_matrix(const glm::vec3& pos, const glm::quat& rot)
    {
        const glm::vec3 forward = rot * glm::vec3(0.0f, 0.0f, 1.0f);
        const glm::vec3 up      = rot * glm::vec3(0.0f, 1.0f, 0.0f);
        return glm::lookAtLH(pos, pos + forward, up);
    }

    glm::mat4 get_projection_matrix(const Camera& cam, float aspect_ratio)
    {
        return glm::perspectiveLH_ZO(
            glm::radians(cam.fov_deg),
            aspect_ratio,
            cam.near_plane,
            cam.far_plane
        );
    }

    glm::mat4 get_view_projection(const Camera& cam, const glm::vec3& pos, const glm::quat& rot, float aspect_ratio)
    {
        return get_projection_matrix(cam, aspect_ratio) * get_view_matrix(pos, rot);
    }
}

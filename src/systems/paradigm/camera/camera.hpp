// paradigm/camera/camera.hpp
#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace paradigm::camera 
{
    struct Camera 
    {
        float fov = 60.0f;         // vertical field of view in degrees
        float near_plane = 0.1f;
        float far_plane = 1000.0f;

        // Euler angles in degrees (for FPS / third-person look)
        float yaw = -90.0f;        // -90 points down -Z (standard OpenGL/Jolt forward)
        float pitch = 0.0f;

        // Cached basis vectors (updated from yaw/pitch)
        glm::vec3 forward{0.0f, 0.0f, -1.0f};
        glm::vec3 right{1.0f, 0.0f, 0.0f};
        glm::vec3 up{0.0f, 1.0f, 0.0f};

        // Matrices passed to your renderer each frame
        glm::mat4 view{1.0f};
        glm::mat4 projection{1.0f};
    };

    void update_vectors(Camera& cam);
    void update_matrices(Camera& cam, const glm::vec3& position, float aspect_ratio);
}

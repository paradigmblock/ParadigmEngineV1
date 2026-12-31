// paradigm/camera/camera.cpp
#include "camera.hpp"
#include <algorithm>
#include <cmath>

namespace paradigm::camera 
{
	void update_vectors(Camera& cam) 
	{
		// Prevent flipping upside down when looking straight up/down
		cam.pitch = std::clamp(cam.pitch, -89.0f, 89.0f);

		float yaw_rad = glm::radians(cam.yaw);
		float pitch_rad = glm::radians(cam.pitch);

		glm::vec3 dir;
		dir.x = std::cos(yaw_rad) * std::cos(pitch_rad);
		dir.y = std::sin(pitch_rad);
		dir.z = std::sin(yaw_rad) * std::cos(pitch_rad);

		cam.forward = glm::normalize(dir);
		const glm::vec3 world_up{0.0f, 1.0f, 0.0f};
		cam.right = glm::normalize(glm::cross(cam.forward, world_up));
		cam.up = glm::normalize(glm::cross(cam.right, cam.forward));
	}

	void update_matrices(Camera& cam, const glm::vec3& position, float aspect_ratio) 
	{
		cam.view = glm::lookAt(position, position + cam.forward, cam.up);
		cam.projection = glm::perspective(
			glm::radians(cam.fov),
			aspect_ratio,
			cam.near_plane,
			cam.far_plane
		);
	}
}

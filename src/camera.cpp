#include "camera.h"
#include <algorithm>
#include <cmath>

void Camera::processMouseDrag(float dx, float dy)
{
    yaw_ += dx * 0.3f;
    pitch_ += dy * 0.3f;
    pitch_ = std::max(-89.0f, std::min(89.0f, pitch_));
}

void Camera::processScroll(float yOffset)
{
    distance_ -= yOffset * 0.2f;
    distance_ = std::max(0.5f, std::min(20.0f, distance_));
}

glm::mat4 Camera::getViewMatrix() const
{

    float yawRad = glm::radians(yaw_);
    float pitchRad = glm::radians(pitch_);

    glm::vec3 cameraPos;
    cameraPos.x = distance_ * cosf(pitchRad) * sinf(yawRad);
    cameraPos.y = distance_ * sinf(pitchRad);
    cameraPos.z = distance_ * cosf(pitchRad) * cosf(yawRad);

    return glm::lookAt(cameraPos, glm::vec3(0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
}

glm::mat4 Camera::getProjectionMatrix(float aspectRatio) const
{

    return glm::perspective(glm::radians(45.0f), aspectRatio, 0.1f, 100.0f);
}
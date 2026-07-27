#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <GLFW/glfw3.h>

class Camera
{

public:
    void processMouseDrag(float dx, float dy);
    void processPan(float dx, float dy);
    void processScroll(float yOffset);

    glm::mat4 getViewMatrix() const;
    glm::mat4 getProjectionMatrix(float aspectRatio) const;

private:
    float yaw_ = 0.0f;
    float pitch_ = 20.0f;
    float distance_ = 3.0f;
    glm::vec3 target_ = glm::vec3(0.0f);
};
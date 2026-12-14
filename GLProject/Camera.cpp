
#include "Camera.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>
#include <algorithm>
#include <cmath>

// ------------------------------------
// Constructor
// ------------------------------------

Camera::Camera()
{
    position = glm::vec3(0.0f, cameraHeight, 5.0f);

    front = glm::vec3(0.0f, 0.0f, -1.0f);
    up = glm::vec3(0.0f, 1.0f, 0.0f);

    movementSpeed = 5.0f;

    // Initial camera direction
    yaw = -90.0f;
    pitch = 0.0f;

    // Free movement
    baseHeight = cameraHeight;

    // Jump and slide states
    jumping = false;
    sliding = false;

    jumpTimer = 0.0f;
    slideTimer = 0.0f;

    updateCameraDirection();
}

// ------------------------------------
// Update camera direction
// ------------------------------------

void Camera::updateCameraDirection()
{
    glm::vec3 direction;

    direction.x =
        cos(glm::radians(yaw)) *
        cos(glm::radians(pitch));

    direction.y = sin(glm::radians(pitch));

    direction.z =
        sin(glm::radians(yaw)) *
        cos(glm::radians(pitch));

    front = glm::normalize(direction);
}

// ------------------------------------
// Camera rotation
// ------------------------------------

void Camera::rotate(float xOffset, float yOffset)
{
    float sensitivity = 0.08f;

    yaw += xOffset * sensitivity;
    pitch += yOffset * sensitivity;

    // Prevent camera flipping
    pitch = glm::clamp(pitch, -89.0f, 89.0f);

    updateCameraDirection();
}

// ------------------------------------
// Forward and backward movement
// ------------------------------------

void Camera::moveForwardDistance(float distance)
{
    position += front * distance;

    // Keep base height synchronized
    baseHeight = position.y;
}

// ------------------------------------
// Horizontal movement
// ------------------------------------

void Camera::moveRight(float deltaTime)
{
    glm::vec3 right =
        glm::normalize(glm::cross(front, up));

    position += right * movementSpeed * deltaTime;
}

void Camera::moveLeft(float deltaTime)
{
    glm::vec3 right =
        glm::normalize(glm::cross(front, up));

    position -= right * movementSpeed * deltaTime;
}

// ------------------------------------
// Vertical movement
// ------------------------------------

void Camera::moveUp(float deltaTime)
{
    baseHeight += movementSpeed * deltaTime;
    position.y = baseHeight;
}

void Camera::moveDown(float deltaTime)
{
    baseHeight -= movementSpeed * deltaTime;
    position.y = baseHeight;
}

// ------------------------------------
// Look controls
// ------------------------------------

void Camera::lookUp(float deltaTime)
{
    rotate(0.0f, 60.0f * deltaTime);
}

void Camera::lookDown(float deltaTime)
{
    rotate(0.0f, -60.0f * deltaTime);
}

void Camera::lookLeft(float deltaTime)
{
    rotate(-60.0f * deltaTime, 0.0f);
}

void Camera::lookRight(float deltaTime)
{
    rotate(60.0f * deltaTime, 0.0f);
}

// ------------------------------------
// Lane functions (no longer needed)
// ------------------------------------

void Camera::switchLaneLeft()
{
}

void Camera::switchLaneRight()
{
}

void Camera::updateLaneMovement(float deltaTime)
{
}

// ------------------------------------
// Start jump
// ------------------------------------

void Camera::startJump()
{
    if (jumping || sliding)
        return;

    jumping = true;
    jumpTimer = 0.0f;
}

// ------------------------------------
// Start slide
// ------------------------------------

void Camera::startSlide()
{
    if (jumping || sliding)
        return;

    sliding = true;
    slideTimer = 0.0f;
}

// ------------------------------------
// Update jump and slide
// ------------------------------------

void Camera::updateActionMovement(float deltaTime)
{
    float verticalOffset = 0.0f;

    if (jumping)
    {
        jumpTimer += deltaTime;

        float t = jumpTimer / jumpDuration;

        if (t >= 1.0f)
        {
            jumping = false;
            jumpTimer = 0.0f;
        }
        else
        {
            verticalOffset =
                4.0f * jumpHeight * t * (1.0f - t);
        }
    }
    else if (sliding)
    {
        slideTimer += deltaTime;

        float t = slideTimer / slideDuration;

        if (t >= 1.0f)
        {
            sliding = false;
            slideTimer = 0.0f;
        }
        else
        {
            float slideAmount =
                std::sin(glm::pi<float>() * t);

            verticalOffset = -slideHeight * slideAmount;
        }
    }

    position.y = baseHeight + verticalOffset;
}

// ------------------------------------
// Action state getters
// ------------------------------------

bool Camera::isJumping()
{
    return jumping;
}

bool Camera::isSliding()
{
    return sliding;
}

// ------------------------------------
// View matrix
// ------------------------------------

glm::mat4 Camera::getViewMatrix()
{
    return glm::lookAt(
        position,
        position + front,
        up
    );
}

// ------------------------------------
// Camera position
// ------------------------------------

glm::vec3 Camera::getPosition()
{
    return position;
}

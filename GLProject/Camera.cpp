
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

    yaw = -90.0f;
    pitch = -10.0f;

    // Start in the middle lane
    currentLane = 1;
    targetX = 0.0f;

    laneChangeSpeed = 8.0f;

    // Initial action states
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

    // Limit horizontal rotation
    yaw = glm::clamp(
        yaw,
        -115.0f,
        -65.0f
    );

    // Limit vertical rotation
    pitch = glm::clamp(
        pitch,
        -25.0f,
        5.0f
    );

    updateCameraDirection();
}

// ------------------------------------
// Forward movement
// ------------------------------------

void Camera::moveForwardDistance(float distance)
{
    position.z -= distance;
}

// ------------------------------------
// Horizontal movement
// ------------------------------------

void Camera::moveRight(float deltaTime)
{
    switchLaneRight();
}

void Camera::moveLeft(float deltaTime)
{
    switchLaneLeft();
}

// ------------------------------------
// Vertical movement
// ------------------------------------

void Camera::moveUp(float deltaTime)
{
    // Vertical movement is controlled by jump.
}

void Camera::moveDown(float deltaTime)
{
    // Vertical movement is controlled by jump and slide.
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
// Lane switching
// ------------------------------------

void Camera::switchLaneLeft()
{
    if (currentLane > 0)
    {
        currentLane--;

        targetX = (currentLane - 1) * 4.0f;
    }
}

void Camera::switchLaneRight()
{
    if (currentLane < 2)
    {
        currentLane++;

        targetX = (currentLane - 1) * 4.0f;
    }
}

// ------------------------------------
// Smooth lane movement
// ------------------------------------

void Camera::updateLaneMovement(float deltaTime)
{
    float difference = targetX - position.x;

    float step = laneChangeSpeed *
        std::min(deltaTime, 0.05f);

    if (std::abs(difference) <= step)
    {
        position.x = targetX;
    }
    else
    {
        position.x +=
            (difference > 0.0f ? step : -step);
    }

    // Keep camera inside the road
    position.x = glm::clamp(
        position.x,
        -4.0f,
        4.0f
    );
}

// ------------------------------------
// Start jump
// ------------------------------------

void Camera::startJump()
{
    // Cannot jump while jumping or sliding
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
    // Cannot slide while jumping or sliding
    if (jumping || sliding)
        return;

    sliding = true;
    slideTimer = 0.0f;
}

// ------------------------------------
// Update jump and slide movement
// ------------------------------------

void Camera::updateActionMovement(float deltaTime)
{
    float verticalOffset = 0.0f;

    // -------------------------
    // Jump
    // -------------------------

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
            // Smooth parabolic jump
            verticalOffset =
                4.0f * jumpHeight * t * (1.0f - t);
        }
    }

    // -------------------------
    // Slide
    // -------------------------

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
            // Smooth slide transition
            float slideAmount = std::sin(
                glm::pi<float>() * t
            );

            verticalOffset = -slideHeight * slideAmount;
        }
    }

    // Apply vertical movement
    position.y = cameraHeight + verticalOffset;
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
// Get camera position
// ------------------------------------

glm::vec3 Camera::getPosition()
{
    return position;
}

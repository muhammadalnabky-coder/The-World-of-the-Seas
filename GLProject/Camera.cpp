
#include "Camera.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>
#include <algorithm>
#include <cmath>

static float getGroundHeight(float x, float z)
{
    return
        0.8f * std::sin(0.12f * x) *
        std::cos(0.12f * z)
        +
        0.3f * std::sin(0.25f * z);
}

void Camera::updateGroundHeight()
{
    // Preserve current jump or slide offset.
    float verticalOffset = position.y - baseHeight;

    // Keep the camera 1.5 units above the terrain.
    baseHeight =
        getGroundHeight(position.x, position.z)
        + cameraHeight;

    position.y = baseHeight + verticalOffset;
}
// ------------------------------------
// Constructor
// ------------------------------------

   
Camera::Camera():
   b(position.x , position.y , position.z ,0.5f)
{
    position = glm::vec3(
        0.0f,
        getGroundHeight(0.0f, 5.0f) + cameraHeight,
        5.0f
    );

    baseHeight = position.y;
    front = glm::vec3(0.0f, 0.0f, -1.0f);
    up = glm::vec3(0.0f, 1.0f, 0.0f);

    movementSpeed = 5.0f;

    // Initial camera direction
    yaw = -90.0f;
    pitch = 0.0f;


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
    // Ignore the vertical component of the viewing direction.
    glm::vec3 horizontalFront =
        glm::normalize(glm::vec3(front.x, 0.0f, front.z));

    glm::vec3 nextPosition = position + horizontalFront * distance;

    // Keep the player inside the terrain and away from the cliff edge.
    nextPosition.x = glm::clamp(nextPosition.x, -49.0f, 49.0f);
    nextPosition.z = glm::clamp(nextPosition.z, -36.5f, 49.0f);

    position.x = nextPosition.x;
    position.z = nextPosition.z;
            b.setcenter(position.x , position.y ,position.z , 0.5f);

    updateGroundHeight();
}

void Camera::moveRight(float deltaTime)
{

    glm::vec3 horizontalFront =
        glm::normalize(glm::vec3(front.x, 0.0f, front.z));

    glm::vec3 right =
        glm::normalize(glm::cross(horizontalFront, up));

    position += right * movementSpeed * deltaTime;

    position.x = glm::clamp(position.x, -49.0f, 49.0f);
    position.z = glm::clamp(position.z, -33.5f, 49.0f);
            b.setcenter(position.x , position.y ,position.z , 0.5f);

    updateGroundHeight();
}

void Camera::moveLeft(float deltaTime)
{
    glm::vec3 horizontalFront =
        glm::normalize(glm::vec3(front.x, 0.0f, front.z));

    glm::vec3 right =
        glm::normalize(glm::cross(horizontalFront, up));

    position -= right * movementSpeed * deltaTime;

    position.x = glm::clamp(position.x, -49.0f, 49.0f);
    position.z = glm::clamp(position.z, -33.5f, 49.0f);
            b.setcenter(position.x , position.y ,position.z , 0.5f);

    updateGroundHeight();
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

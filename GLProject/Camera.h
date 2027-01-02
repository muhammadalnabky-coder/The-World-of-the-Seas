
#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "bsphere.h"

class Camera
{
private:
    glm::vec3 position;
    glm::vec3 front;
    glm::vec3 up;

    float movementSpeed;
    float yaw;
    float pitch;
    float baseHeight;

    // Three lane system
    int currentLane;
    float targetX;
    float laneChangeSpeed;

    // Camera height
    const float cameraHeight = 1.5f;

    // Road boundaries
    const float minRoadZ = -499.0f;
    const float maxRoadZ = 499.0f;

    // Jump settings
    const float jumpDuration = 0.75f;
    const float jumpHeight = 1.5f;

    // Slide settings
    const float slideDuration = 0.8f;
    const float slideHeight = 0.65f;

    // Action states
    bool jumping;
    bool sliding;

    float jumpTimer;
    float slideTimer;

    void updateCameraDirection();
    
    void updateGroundHeight();
public:

    bsphere b ;
    Camera();

    glm::mat4 getViewMatrix();

    // Forward movement
    void moveForwardDistance(float distance);

    // Lane movement
    void moveRight(float deltaTime);
    void moveLeft(float deltaTime);

    // Vertical movement
    void moveUp(float deltaTime);
    void moveDown(float deltaTime);

    // Camera rotation
    void rotate(float xOffset, float yOffset);

    void lookUp(float deltaTime);
    void lookDown(float deltaTime);
    void lookLeft(float deltaTime);
    void lookRight(float deltaTime);

    // Lane switching
    void switchLaneLeft();
    void switchLaneRight();
    void updateLaneMovement(float deltaTime);

    // Jump and slide
    void startJump();
    void startSlide();
    void updateActionMovement(float deltaTime);

    bool isJumping();
    bool isSliding();

    // Get camera position
    glm::vec3 getPosition();

    void setPosition(glm::vec3 pos ){

        this->position = pos;
    };




};

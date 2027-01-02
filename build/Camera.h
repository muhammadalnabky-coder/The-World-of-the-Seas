#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "bsphere.h"

class MarineLab;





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
    float verticalMovementOffset;

    int currentLane;
    float targetX;
    float laneChangeSpeed;

    const float cameraHeight = 1.5f;

    const float minRoadZ = -499.0f;
    const float maxRoadZ = 499.0f;

    const float jumpDuration = 0.75f;
    const float jumpHeight = 1.5f;

    const float slideDuration = 0.8f;
    const float slideHeight = 0.65f;

    bool jumping;
    bool sliding;

    float jumpTimer;
    float slideTimer;

    void updateCameraDirection();
    void updateGroundHeight();
    void resolveLabCollision(const glm::vec3& prevPos);

    const MarineLab* m_lab = nullptr;

public:

    bsphere b ;

    Camera();

    void setMarineLab(const MarineLab* lab) { m_lab = lab; }

    glm::mat4 getViewMatrix();

    void moveForwardDistance(float distance);
    void moveRight(float deltaTime);
    void moveLeft(float deltaTime);
    void moveUp(float deltaTime);
    void moveDown(float deltaTime);

    void rotate(float xOffset, float yOffset);

    void lookUp(float deltaTime);
    void lookDown(float deltaTime);
    void lookLeft(float deltaTime);
    void lookRight(float deltaTime);

    void switchLaneLeft();
    void switchLaneRight();
    void updateLaneMovement(float deltaTime);

    void startJump();
    void startSlide();
    void updateActionMovement(float deltaTime);

    bool isJumping();
    bool isSliding();



    glm::vec3 getPosition();


    void setPosition(glm::vec3 pos ){

        this->position = pos;
    };

    void printPosition();
};

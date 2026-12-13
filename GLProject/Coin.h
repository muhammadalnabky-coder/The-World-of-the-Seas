#pragma once

#include "textured_model.h"
#include <glm/glm.hpp>

class Coin
{
private:
    TexturedModel coinModel;
    glm::vec3 position;
    float radius;
    bool active;
    bool collected;

public:
    Coin(glm::vec3 startPosition, float coinRadius = 0.45f);

    // animationTime is shared by all coins so their movement stays synchronized.
    void draw(GLint modelLocation, float animationTime);

    bool update(glm::vec3 playerPosition);
    void setPosition(glm::vec3 newPosition);
    glm::vec3 getPosition();
    bool isActive();
    bool isCollected();
};
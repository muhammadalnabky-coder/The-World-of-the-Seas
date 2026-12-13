#include "Coin.h"

#include <vector>
#include <cmath>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

using namespace std;
using namespace glm;

static const float COIN_PI = 3.14159265359f;
static const int COIN_SEGMENTS = 32;

// Build a flat circular coin in the XY plane. Its front faces +Z.
static vector<vec3> makeCoinPositions(float radius)
{
    vector<vec3> positions;
    vec3 center(0.0f, 0.0f, 0.0f);

    for (int i = 0; i < COIN_SEGMENTS; i++)
    {
        float angle1 = 2.0f * COIN_PI * i / COIN_SEGMENTS;
        float angle2 = 2.0f * COIN_PI * (i + 1) / COIN_SEGMENTS;

        vec3 a(radius * cos(angle1), radius * sin(angle1), 0.0f);
        vec3 b(radius * cos(angle2), radius * sin(angle2), 0.0f);

        positions.push_back(center);
        positions.push_back(a);
        positions.push_back(b);
    }

    return positions;
}

static vector<vec2> makeCoinUVs()
{
    vector<vec2> uvs;

    for (int i = 0; i < COIN_SEGMENTS; i++)
    {
        float angle1 = 2.0f * COIN_PI * i / COIN_SEGMENTS;
        float angle2 = 2.0f * COIN_PI * (i + 1) / COIN_SEGMENTS;

        uvs.push_back(vec2(0.5f, 0.5f));
        uvs.push_back(vec2(0.5f + 0.5f * cos(angle1),
                           0.5f + 0.5f * sin(angle1)));
        uvs.push_back(vec2(0.5f + 0.5f * cos(angle2),
                           0.5f + 0.5f * sin(angle2)));
    }

    return uvs;
}

static vector<vec3> makeCoinNormals()
{
    return vector<vec3>(COIN_SEGMENTS * 3, vec3(0.0f, 0.0f, 1.0f));
}

Coin::Coin(vec3 startPosition, float coinRadius)
    : coinModel(makeCoinPositions(coinRadius),
                makeCoinUVs(),
                makeCoinNormals()),
      position(startPosition),
      radius(coinRadius),
      active(true),
      collected(false)
{
}

void Coin::draw(GLint modelLocation, float animationTime)
{
    if (!active)
        return;

    // All coins use the same time value, so they bob and rotate in sync.
    const float bobAmplitude = 0.18f;
    const float bobSpeed = 2.0f;
    const float rotationSpeed = 2.5f;

    float verticalOffset = bobAmplitude * sin(animationTime * bobSpeed);
    float rotationAngle = animationTime * rotationSpeed;

    mat4 model(1.0f);
    model = translate(model, position + vec3(0.0f, verticalOffset, 0.0f));
    model = rotate(model, rotationAngle, vec3(0.0f, 1.0f, 0.0f));

    glUniformMatrix4fv(modelLocation, 1, GL_FALSE, value_ptr(model));
    coinModel.draw();
}

bool Coin::update(vec3 playerPosition)
{
    if (!active)
        return false;

    float distanceX = abs(playerPosition.x - position.x);
    float distanceZ = abs(playerPosition.z - position.z);
    float distanceY = abs(playerPosition.y - position.y);

    if (distanceX < 0.65f && distanceZ < 0.9f && distanceY < 1.5f)
    {
        active = false;
        collected = true;
        return true;
    }

    if (playerPosition.z < position.z - 1.0f)
        active = false;

    return false;
}

void Coin::setPosition(vec3 newPosition)
{
    position = newPosition;
    active = true;
    collected = false;
}

vec3 Coin::getPosition()
{
    return position;
}

bool Coin::isActive()
{
    return active;
}

bool Coin::isCollected()
{
    return collected;
}

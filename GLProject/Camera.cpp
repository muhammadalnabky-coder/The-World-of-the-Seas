#include "Camera.h"
#include "MarineLab/MarineLab.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>
#include <algorithm>
#include <iostream>
#include <iomanip>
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
    float verticalOffset = position.y - baseHeight;

    baseHeight =
        getGroundHeight(position.x, position.z)
        + 5.0f;

    position.y = baseHeight + verticalOffset;
}

Camera::Camera()
{
    position = glm::vec3(
        0.0f,
        getGroundHeight(0.0f, 5.0f) + 5.0f,
        5.0f
    );

    baseHeight = position.y;
    verticalMovementOffset = 0.0f;

    front = glm::vec3(0.0f, 0.0f, -1.0f);
    up = glm::vec3(0.0f, 1.0f, 0.0f);

    movementSpeed = 5.0f;

    yaw = -90.0f;
    pitch = 0.0f;

    jumping = false;
    sliding = false;

    jumpTimer = 0.0f;
    slideTimer = 0.0f;

    updateCameraDirection();
}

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

void Camera::rotate(float xOffset, float yOffset)
{
    float sensitivity = 0.08f;

    yaw += xOffset * sensitivity;
    pitch += yOffset * sensitivity;

    pitch = glm::clamp(pitch, -89.0f, 89.0f);

    updateCameraDirection();
}

void Camera::resolveLabCollision(const glm::vec3& prevPos)
{
    if (!m_lab) return;

    const float wallHalf = 0.30f;
    const float margin = 0.45f;
    bool changed = false;

    auto isInsideOpenDoor = [&](const std::string& roomName, bool isXWall, float wallPos, const glm::vec3& p)
    {
        if (!m_lab->areDoorsOpen()) return false;
        for (const auto& o : m_lab->openings())
        {
            if (o.type != "door" || o.roomName != roomName) continue;
            if (p.y < o.center.y - o.size.y * 0.5f || p.y > o.center.y + o.size.y * 0.5f) continue;

            if (isXWall)
            {
                if (o.size.x < o.size.z && std::abs(o.center.x - wallPos) < 0.5f)
                {
                    if (std::abs(p.z - o.center.z) < o.size.z * 0.5f - 0.15f)
                        return true;
                }
            }
            else
            {
                if (o.size.z < o.size.x && std::abs(o.center.z - wallPos) < 0.5f)
                {
                    if (std::abs(p.x - o.center.x) < o.size.x * 0.5f - 0.15f)
                        return true;
                }
            }
        }
        return false;
    };

    const glm::vec3 domeCenter(28.0f, 9.8f, 0.0f);
    const float domeRadius = 6.0f;
    const float holeRadius = 5.65f;

    // 1. التصادم مع جدران وأسقف الغرف الأربع (مع السماح بالمرور من الأبواب المفتوحة فقط)
    for (const auto& r : m_lab->rooms())
    {
        const float minX = r.center.x - r.size.x * 0.5f;
        const float maxX = r.center.x + r.size.x * 0.5f;
        const float minZ = r.center.z - r.size.z * 0.5f;
        const float maxZ = r.center.z + r.size.z * 0.5f;
        const float minY = r.center.y - r.size.y * 0.5f;
        const float maxY = r.center.y + r.size.y * 0.5f;

        if (position.y > minY - 0.1f && position.y < maxY + 0.1f)
        {
            if (position.x >= minX - margin && position.x <= maxX + margin)
            {
                for (float wallZ : {minZ, maxZ})
                {
                    if (std::abs(position.z - wallZ) < wallHalf + margin)
                    {
                        if (!isInsideOpenDoor(r.name, false, wallZ, position))
                        {
                            position.z = (prevPos.z >= wallZ)
                                ? (wallZ + wallHalf + margin)
                                : (wallZ - wallHalf - margin);
                            changed = true;
                        }
                    }
                }
            }

            if (position.z >= minZ - margin && position.z <= maxZ + margin)
            {
                for (float wallX : {minX, maxX})
                {
                    if (std::abs(position.x - wallX) < wallHalf + margin)
                    {
                        if (!isInsideOpenDoor(r.name, true, wallX, position))
                        {
                            position.x = (prevPos.x >= wallX)
                                ? (wallX + wallHalf + margin)
                                : (wallX - wallHalf - margin);
                            changed = true;
                        }
                    }
                }
            }
        }

        // التصادم مع السقف (ما عدا الفتحة الدائرية في سقف BioDomeBase)
        const bool inRoofXZ =
            position.x >= minX - margin && position.x <= maxX + margin &&
            position.z >= minZ - margin && position.z <= maxZ + margin;
        if (inRoofXZ)
        {
            bool inHole = false;
            if (r.name == "BioDomeBase")
            {
                float hDist = glm::length(glm::vec2(position.x - domeCenter.x, position.z - domeCenter.z));
                inHole = (hDist < holeRadius - margin);
            }

            const float roofBot = maxY - wallHalf;
            const float roofTop = maxY + wallHalf;
            if (!inHole && position.y > roofBot - margin && position.y < roofTop + margin)
            {
                if (prevPos.y <= roofBot - margin + 0.08f)
                    position.y = roofBot - margin;
                else if (prevPos.y >= roofTop + margin - 0.08f)
                    position.y = roofTop + margin;
                else
                {
                    position.x = prevPos.x;
                    position.z = prevPos.z;
                }
                changed = true;
            }

            // التصادم مع أرضية الغرفة (من الأعلى والأسفل)
            const float floorBot = minY - wallHalf;
            const float floorTop = minY + wallHalf;
            const float floorMargin = 0.55f;
            if (position.y > floorBot - floorMargin && position.y < floorTop + floorMargin)
            {
                if (prevPos.y >= floorTop - 0.10f)
                    position.y = floorTop + floorMargin;
                else if (prevPos.y <= floorBot + 0.10f)
                    position.y = floorBot - floorMargin;
                else
                    position.y = floorTop + floorMargin;
                changed = true;
            }
        }
    }

    // التصادم مع أرضية المنصة الخارجية والممرات الثلاثة
    auto checkFloorSlab = [&](bool insideXZ, float floorTop, float floorBot)
    {
        const float floorMargin = 0.55f;
        if (insideXZ && position.y > floorBot - floorMargin && position.y < floorTop + floorMargin)
        {
            if (prevPos.y >= floorTop - 0.10f)
                position.y = floorTop + floorMargin;
            else
                position.y = floorBot - floorMargin;
            changed = true;
        }
    };

    // المنصة الخارجية أمام LaunchPlatform
    checkFloorSlab(position.x >= -36.0f && position.x <= -20.0f &&
                   position.z >=   8.0f && position.z <=  20.0f, 3.8f, 3.2f);

    // الممرات الثلاثة (الأرضية + جدران وسقف الأنبوب من الداخل والخارج)
    const glm::vec3 corridors[3][2] = {
        {{  8.0f, 4.0f,   0.0f}, { 21.0f, 4.50f,   0.0f}},
        {{  0.0f, 4.0f,  -7.0f}, {  0.0f, 4.45f, -20.0f}},
        {{ -8.0f, 4.0f,   0.0f}, {-20.0f, 5.50f,   0.0f}}
    };
    const float tubeRadius = 2.2f;
    const float tubeHalfThick = 0.17f;
    const float tubeMargin = 0.42f;
    const float innerR = tubeRadius - tubeHalfThick - tubeMargin;
    const float outerR = tubeRadius + tubeHalfThick + tubeMargin;

    for (const auto& c : corridors)
    {
        glm::vec3 ab = c[1] - c[0];
        float len2 = glm::dot(ab, ab);
        float t = glm::dot(position - c[0], ab) / len2;

        if (t > 0.02f && t < 0.98f)
        {
            glm::vec3 axisPt = c[0] + ab * t;
            glm::vec3 radial = position - axisPt;
            float dist = glm::length(radial);

            float prevT = glm::clamp(glm::dot(prevPos - c[0], ab) / len2, 0.0f, 1.0f);
            float prevDist = glm::length(prevPos - (c[0] + ab * prevT));

            // أرضية الممر (من الداخل)
            if (prevDist < tubeRadius)
            {
                float floorTop = axisPt.y - 1.7f;
                float floorBot = floorTop - 0.25f;
                checkFloorSlab(true, floorTop, floorBot);
                radial = position - axisPt;
                dist = glm::length(radial);
            }

            // جدران وسقف الأنبوب
            if (dist > 0.001f)
            {
                if (prevDist < tubeRadius && dist > innerR && dist < outerR + 0.5f)
                {
                    position = axisPt + (radial / dist) * innerR;
                    changed = true;
                }
                else if (prevDist >= tubeRadius && dist < outerR)
                {
                    position = axisPt + (radial / dist) * outerR;
                    changed = true;
                }
            }
        }
    }

    // 2. التصادم مع جدار القبة الزجاجية (نصف الكرة) من الداخل والخارج
    if (position.y >= domeCenter.y - 0.05f)
    {
        const float domeMargin = 0.50f;
        glm::vec3 delta = position - domeCenter;
        float dist = glm::length(delta);
        float prevDist = glm::length(prevPos - domeCenter);

        if (std::abs(dist - domeRadius) < domeMargin)
        {
            glm::vec3 dir = (dist > 0.001f) ? (delta / dist) : glm::vec3(0.0f, 1.0f, 0.0f);
            bool fromInside = (prevDist < domeRadius);
            float targetR = fromInside ? (domeRadius - domeMargin) : (domeRadius + domeMargin);
            position = domeCenter + dir * targetR;
            changed = true;
        }
    }

    if (changed)
    {
        baseHeight = getGroundHeight(position.x, position.z) + 5.0f;
        verticalMovementOffset = glm::clamp(position.y - baseHeight, -4.0f, 20.0f);
        position.y = baseHeight + verticalMovementOffset;
    }
}

void Camera::moveForwardDistance(float distance)
{
    glm::vec3 prevPos = position;

    glm::vec3 horizontalFront =
        glm::normalize(glm::vec3(front.x, 0.0f, front.z));

    glm::vec3 nextPosition = position + horizontalFront * distance;

    nextPosition.x = glm::clamp(nextPosition.x, -49.0f, 49.0f);
    nextPosition.z = glm::clamp(nextPosition.z, -36.5f, 49.0f);

    position.x = nextPosition.x;
    position.z = nextPosition.z;

    updateGroundHeight();
    resolveLabCollision(prevPos);
}

void Camera::moveRight(float deltaTime)
{
    glm::vec3 prevPos = position;

    glm::vec3 horizontalFront =
        glm::normalize(glm::vec3(front.x, 0.0f, front.z));

    glm::vec3 right =
        glm::normalize(glm::cross(horizontalFront, up));

    position += right * movementSpeed * deltaTime;

    position.x = glm::clamp(position.x, -49.0f, 49.0f);
    position.z = glm::clamp(position.z, -33.5f, 49.0f);

    updateGroundHeight();
    resolveLabCollision(prevPos);
}

void Camera::moveLeft(float deltaTime)
{
    glm::vec3 prevPos = position;

    glm::vec3 horizontalFront =
        glm::normalize(glm::vec3(front.x, 0.0f, front.z));

    glm::vec3 right =
        glm::normalize(glm::cross(horizontalFront, up));

    position -= right * movementSpeed * deltaTime;

    position.x = glm::clamp(position.x, -49.0f, 49.0f);
    position.z = glm::clamp(position.z, -33.5f, 49.0f);

    updateGroundHeight();
    resolveLabCollision(prevPos);
}

void Camera::moveUp(float deltaTime)
{
    glm::vec3 prevPos = position;
    verticalMovementOffset += movementSpeed * deltaTime;
    verticalMovementOffset = glm::clamp(verticalMovementOffset, -4.0f, 20.0f);
    position.y = baseHeight + verticalMovementOffset;
    resolveLabCollision(prevPos);
}

void Camera::moveDown(float deltaTime)
{
    glm::vec3 prevPos = position;
    verticalMovementOffset -= movementSpeed * deltaTime;
    verticalMovementOffset = glm::clamp(verticalMovementOffset, -4.0f, 20.0f);
    position.y = baseHeight + verticalMovementOffset;
    resolveLabCollision(prevPos);
}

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

void Camera::switchLaneLeft()
{
}

void Camera::switchLaneRight()
{
}

void Camera::updateLaneMovement(float deltaTime)
{
}

void Camera::startJump()
{
    if (jumping || sliding)
        return;

    jumping = true;
    jumpTimer = 0.0f;
}

void Camera::startSlide()
{
    if (jumping || sliding)
        return;

    sliding = true;
    slideTimer = 0.0f;
}

void Camera::updateActionMovement(float deltaTime)
{
    float actionOffset = 0.0f;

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
            actionOffset =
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

            actionOffset = -slideHeight * slideAmount;
        }
    }

    position.y = baseHeight + verticalMovementOffset + actionOffset;
}

bool Camera::isJumping()
{
    return jumping;
}

bool Camera::isSliding()
{
    return sliding;
}

glm::mat4 Camera::getViewMatrix()
{
    return glm::lookAt(
        position,
        position + front,
        up
    );
}

glm::vec3 Camera::getPosition()
{
    return position;
}

void Camera::printPosition()
{
    std::cout << std::fixed << std::setprecision(2);

    std::cout << "Camera Position: "
              << "X = " << position.x
              << ", Y = " << position.y
              << ", Z = " << position.z
              << std::endl;
}
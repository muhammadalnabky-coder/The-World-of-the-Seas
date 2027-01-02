#include "MarineLab.h"

#include <glad/glad.h>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <cstddef>

MarineLab::MarineLab() = default;

MarineLab::~MarineLab() {
    cleanup();
}

void MarineLab::appendBox(std::vector<LabVertex>& out,
                          const glm::vec3& center,
                          const glm::vec3& size,
                          float uvScale) const {
    const glm::vec3 h = size * 0.5f;

    struct Face {
        glm::vec3 n;
        glm::vec3 c[4];
        float uSpan;
        float vSpan;
    };

    const Face faces[6] = {
        {{0, 0, 1}, {{-h.x,-h.y,h.z}, {h.x,-h.y,h.z}, {h.x,h.y,h.z}, {-h.x,h.y,h.z}}, size.x, size.y},
        {{0, 0,-1}, {{h.x,-h.y,-h.z}, {-h.x,-h.y,-h.z}, {-h.x,h.y,-h.z}, {h.x,h.y,-h.z}}, size.x, size.y},
        {{1, 0, 0}, {{h.x,-h.y,h.z}, {h.x,-h.y,-h.z}, {h.x,h.y,-h.z}, {h.x,h.y,h.z}}, size.z, size.y},
        {{-1,0, 0}, {{-h.x,-h.y,-h.z}, {-h.x,-h.y,h.z}, {-h.x,h.y,h.z}, {-h.x,h.y,-h.z}}, size.z, size.y},
        {{0, 1, 0}, {{-h.x,h.y,h.z}, {h.x,h.y,h.z}, {h.x,h.y,-h.z}, {-h.x,h.y,-h.z}}, size.x, size.z},
        {{0,-1, 0}, {{-h.x,-h.y,-h.z}, {h.x,-h.y,-h.z}, {h.x,-h.y,h.z}, {-h.x,-h.y,h.z}}, size.x, size.z},
    };

    const int idx[6] = {0, 1, 2, 2, 3, 0};

    for (const auto& f : faces) {
        glm::vec2 uv[4] = {
            {0.0f, 0.0f},
            {f.uSpan * uvScale, 0.0f},
            {f.uSpan * uvScale, f.vSpan * uvScale},
            {0.0f, f.vSpan * uvScale}
        };
        for (int i : idx) {
            LabVertex v;
            v.position = center + f.c[i];
            v.texCoord = uv[i];
            v.normal = f.n;
            out.push_back(v);
        }
    }
}

void MarineLab::appendRoofWithHole(std::vector<LabVertex>& out,
                                   const glm::vec3& center,
                                   float sizeX,
                                   float sizeZ,
                                   float thickness,
                                   float holeRadius,
                                   int segments) const {
    const float halfX = sizeX * 0.5f;
    const float halfZ = sizeZ * 0.5f;
    const float halfY = thickness * 0.5f;
    const float topY = center.y + halfY;
    const float botY = center.y - halfY;

    auto outerPt = [&](float a) {
        float c = std::cos(a);
        float s = std::sin(a);
        float tx = (std::abs(c) > 1e-5f) ? halfX / std::abs(c) : 1e6f;
        float tz = (std::abs(s) > 1e-5f) ? halfZ / std::abs(s) : 1e6f;
        float t = std::min(tx, tz);
        return glm::vec2(center.x + c * t, center.z + s * t);
    };

    auto push = [&](const glm::vec3& p, const glm::vec3& n) {
        out.push_back({p, {p.x * 0.2f, p.z * 0.2f}, n});
    };

    for (int i = 0; i < segments; ++i) {
        float a0 = glm::two_pi<float>() * i / segments;
        float a1 = glm::two_pi<float>() * (i + 1) / segments;
        float c0 = std::cos(a0), s0 = std::sin(a0);
        float c1 = std::cos(a1), s1 = std::sin(a1);

        glm::vec2 in0(center.x + c0 * holeRadius, center.z + s0 * holeRadius);
        glm::vec2 in1(center.x + c1 * holeRadius, center.z + s1 * holeRadius);
        glm::vec2 out0 = outerPt(a0);
        glm::vec2 out1 = outerPt(a1);

        push({in0.x, topY, in0.y}, {0, 1, 0});
        push({in1.x, topY, in1.y}, {0, 1, 0});
        push({out0.x, topY, out0.y}, {0, 1, 0});
        push({in1.x, topY, in1.y}, {0, 1, 0});
        push({out1.x, topY, out1.y}, {0, 1, 0});
        push({out0.x, topY, out0.y}, {0, 1, 0});

        push({in0.x, botY, in0.y}, {0, -1, 0});
        push({out0.x, botY, out0.y}, {0, -1, 0});
        push({in1.x, botY, in1.y}, {0, -1, 0});
        push({in1.x, botY, in1.y}, {0, -1, 0});
        push({out0.x, botY, out0.y}, {0, -1, 0});
        push({out1.x, botY, out1.y}, {0, -1, 0});

        glm::vec3 nIn0(-c0, 0, -s0), nIn1(-c1, 0, -s1);
        push({in0.x, botY, in0.y}, nIn0);
        push({in1.x, botY, in1.y}, nIn1);
        push({in0.x, topY, in0.y}, nIn0);
        push({in1.x, botY, in1.y}, nIn1);
        push({in1.x, topY, in1.y}, nIn1);
        push({in0.x, topY, in0.y}, nIn0);

        glm::vec3 ob0(out0.x, botY, out0.y), ob1(out1.x, botY, out1.y);
        glm::vec3 ot0(out0.x, topY, out0.y), ot1(out1.x, topY, out1.y);
        glm::vec3 nOut = glm::normalize(glm::cross(ot0 - ob0, ob1 - ob0));
        push(ob0, nOut);
        push(ot0, nOut);
        push(ob1, nOut);
        push(ob1, nOut);
        push(ot0, nOut);
        push(ot1, nOut);
    }
}

void MarineLab::appendOrientedBox(std::vector<LabVertex>& out,
                                  const glm::vec3& center,
                                  const glm::vec3& size,
                                  const glm::mat4& rotation,
                                  float uvScale) const {
    const glm::vec3 h = size * 0.5f;

    struct Face {
        glm::vec3 n;
        glm::vec3 c[4];
        float uSpan;
        float vSpan;
    };

    const Face faces[6] = {
        {{0, 0, 1}, {{-h.x,-h.y,h.z}, {h.x,-h.y,h.z}, {h.x,h.y,h.z}, {-h.x,h.y,h.z}}, size.x, size.y},
        {{0, 0,-1}, {{h.x,-h.y,-h.z}, {-h.x,-h.y,-h.z}, {-h.x,h.y,-h.z}, {h.x,h.y,-h.z}}, size.x, size.y},
        {{1, 0, 0}, {{h.x,-h.y,h.z}, {h.x,-h.y,-h.z}, {h.x,h.y,-h.z}, {h.x,h.y,h.z}}, size.z, size.y},
        {{-1,0, 0}, {{-h.x,-h.y,-h.z}, {-h.x,-h.y,h.z}, {-h.x,h.y,h.z}, {-h.x,h.y,-h.z}}, size.z, size.y},
        {{0, 1, 0}, {{-h.x,h.y,h.z}, {h.x,h.y,h.z}, {h.x,h.y,-h.z}, {-h.x,h.y,-h.z}}, size.x, size.z},
        {{0,-1, 0}, {{-h.x,-h.y,-h.z}, {h.x,-h.y,-h.z}, {h.x,-h.y,h.z}, {-h.x,-h.y,h.z}}, size.x, size.z},
    };

    const int idx[6] = {0, 1, 2, 2, 3, 0};
    const glm::mat3 rot3(rotation);

    for (const auto& f : faces) {
        glm::vec2 uv[4] = {
            {0.0f, 0.0f},
            {f.uSpan * uvScale, 0.0f},
            {f.uSpan * uvScale, f.vSpan * uvScale},
            {0.0f, f.vSpan * uvScale}
        };
        glm::vec3 worldN = glm::normalize(rot3 * f.n);
        for (int i : idx) {
            LabVertex v;
            v.position = center + (rot3 * f.c[i]);
            v.texCoord = uv[i];
            v.normal = worldN;
            out.push_back(v);
        }
    }
}

void MarineLab::appendWallWithDoorOpening(std::vector<LabVertex>& out,
                                          std::vector<LabVertex>& trimOut,
                                          const glm::vec3& wallCenter,
                                          float wallLength,
                                          float wallHeight,
                                          float thickness,
                                          float doorWidth,
                                          float doorHeight,
                                          bool alongX) const {
    const float sideLen = std::max(0.0f, (wallLength - doorWidth) * 0.5f);
    const float lintelH = std::max(0.0f, wallHeight - doorHeight);
    const float frameT = 0.24f;
    const float frameDepth = thickness + 0.30f;
    const float bottomY = wallCenter.y - wallHeight * 0.5f;

    if (alongX) {
        if (sideLen > 0.01f) {
            float offset = (doorWidth * 0.5f) + (sideLen * 0.5f);
            appendBox(out, wallCenter + glm::vec3(-offset, 0.0f, 0.0f), {sideLen, wallHeight, thickness});
            appendBox(out, wallCenter + glm::vec3( offset, 0.0f, 0.0f), {sideLen, wallHeight, thickness});
        }
        if (lintelH > 0.01f) {
            float y = bottomY + doorHeight + (lintelH * 0.5f);
            appendBox(out, {wallCenter.x, y, wallCenter.z}, {doorWidth, lintelH, thickness});
        }
        appendBox(trimOut, {wallCenter.x - doorWidth * 0.5f, bottomY + doorHeight * 0.5f, wallCenter.z},
                  {frameT, doorHeight, frameDepth});
        appendBox(trimOut, {wallCenter.x + doorWidth * 0.5f, bottomY + doorHeight * 0.5f, wallCenter.z},
                  {frameT, doorHeight, frameDepth});
        appendBox(trimOut, {wallCenter.x, bottomY + doorHeight, wallCenter.z},
                  {doorWidth + frameT, frameT, frameDepth});
        appendBox(trimOut, {wallCenter.x, bottomY - 0.05f, wallCenter.z + thickness * 0.5f + 0.55f},
                  {doorWidth + 1.0f, 0.45f, 1.3f});
    } else {
        if (sideLen > 0.01f) {
            float offset = (doorWidth * 0.5f) + (sideLen * 0.5f);
            appendBox(out, wallCenter + glm::vec3(0.0f, 0.0f, -offset), {thickness, wallHeight, sideLen});
            appendBox(out, wallCenter + glm::vec3(0.0f, 0.0f,  offset), {thickness, wallHeight, sideLen});
        }
        if (lintelH > 0.01f) {
            float y = bottomY + doorHeight + (lintelH * 0.5f);
            appendBox(out, {wallCenter.x, y, wallCenter.z}, {thickness, lintelH, doorWidth});
        }
        appendBox(trimOut, {wallCenter.x, bottomY + doorHeight * 0.5f, wallCenter.z - doorWidth * 0.5f},
                  {frameDepth, doorHeight, frameT});
        appendBox(trimOut, {wallCenter.x, bottomY + doorHeight * 0.5f, wallCenter.z + doorWidth * 0.5f},
                  {frameDepth, doorHeight, frameT});
        appendBox(trimOut, {wallCenter.x, bottomY + doorHeight, wallCenter.z},
                  {frameDepth, frameT, doorWidth + frameT});
        appendBox(trimOut, {wallCenter.x + thickness * 0.5f + 0.55f, bottomY - 0.05f, wallCenter.z},
                  {1.3f, 0.45f, doorWidth + 1.0f});
    }
}

void MarineLab::appendWallWithWindowOpening(std::vector<LabVertex>& out,
                                            std::vector<LabVertex>& trimOut,
                                            const glm::vec3& wallCenter,
                                            float wallLength,
                                            float wallHeight,
                                            float thickness,
                                            float winWidth,
                                            float winHeight,
                                            float sillHeight,
                                            bool alongX) const {
    const float sideLen = std::max(0.0f, (wallLength - winWidth) * 0.5f);
    const float topH = std::max(0.0f, wallHeight - (sillHeight + winHeight));
    const float bottomY = wallCenter.y - (wallHeight * 0.5f);
    const float frameT = 0.22f;
    const float frameDepth = thickness + 0.26f;
    const float mullionT = 0.14f;

    if (alongX) {
        if (sillHeight > 0.01f) {
            appendBox(out, {wallCenter.x, bottomY + sillHeight * 0.5f, wallCenter.z},
                      {winWidth, sillHeight, thickness});
        }
        if (topH > 0.01f) {
            appendBox(out, {wallCenter.x, bottomY + sillHeight + winHeight + topH * 0.5f, wallCenter.z},
                      {winWidth, topH, thickness});
        }
        if (sideLen > 0.01f) {
            float offset = (winWidth * 0.5f) + (sideLen * 0.5f);
            appendBox(out, wallCenter + glm::vec3(-offset, 0.0f, 0.0f), {sideLen, wallHeight, thickness});
            appendBox(out, wallCenter + glm::vec3( offset, 0.0f, 0.0f), {sideLen, wallHeight, thickness});
        }
        appendBox(trimOut, {wallCenter.x, bottomY + sillHeight, wallCenter.z}, {winWidth, frameT, frameDepth});
        appendBox(trimOut, {wallCenter.x, bottomY + sillHeight + winHeight, wallCenter.z}, {winWidth, frameT, frameDepth});
        appendBox(trimOut, {wallCenter.x - winWidth * 0.5f, bottomY + sillHeight + winHeight * 0.5f, wallCenter.z},
                  {frameT, winHeight, frameDepth});
        appendBox(trimOut, {wallCenter.x + winWidth * 0.5f, bottomY + sillHeight + winHeight * 0.5f, wallCenter.z},
                  {frameT, winHeight, frameDepth});
        appendBox(trimOut, {wallCenter.x, bottomY + sillHeight + winHeight * 0.5f, wallCenter.z},
                  {mullionT, winHeight, frameDepth * 0.9f});
        appendBox(trimOut, {wallCenter.x, bottomY + sillHeight + winHeight * 0.5f, wallCenter.z},
                  {winWidth, mullionT, frameDepth * 0.9f});
    } else {
        if (sillHeight > 0.01f) {
            appendBox(out, {wallCenter.x, bottomY + sillHeight * 0.5f, wallCenter.z},
                      {thickness, sillHeight, winWidth});
        }
        if (topH > 0.01f) {
            appendBox(out, {wallCenter.x, bottomY + sillHeight + winHeight + topH * 0.5f, wallCenter.z},
                      {thickness, topH, winWidth});
        }
        if (sideLen > 0.01f) {
            float offset = (winWidth * 0.5f) + (sideLen * 0.5f);
            appendBox(out, wallCenter + glm::vec3(0.0f, 0.0f, -offset), {thickness, wallHeight, sideLen});
            appendBox(out, wallCenter + glm::vec3(0.0f, 0.0f,  offset), {thickness, wallHeight, sideLen});
        }
        appendBox(trimOut, {wallCenter.x, bottomY + sillHeight, wallCenter.z}, {frameDepth, frameT, winWidth});
        appendBox(trimOut, {wallCenter.x, bottomY + sillHeight + winHeight, wallCenter.z}, {frameDepth, frameT, winWidth});
        appendBox(trimOut, {wallCenter.x, bottomY + sillHeight + winHeight * 0.5f, wallCenter.z - winWidth * 0.5f},
                  {frameDepth, winHeight, frameT});
        appendBox(trimOut, {wallCenter.x, bottomY + sillHeight + winHeight * 0.5f, wallCenter.z + winWidth * 0.5f},
                  {frameDepth, winHeight, frameT});
        appendBox(trimOut, {wallCenter.x, bottomY + sillHeight + winHeight * 0.5f, wallCenter.z},
                  {frameDepth * 0.9f, winHeight, mullionT});
        appendBox(trimOut, {wallCenter.x, bottomY + sillHeight + winHeight * 0.5f, wallCenter.z},
                  {frameDepth * 0.9f, mullionT, winWidth});
    }
}

void MarineLab::appendCorridor(std::vector<LabVertex>& out,
                               std::vector<LabVertex>& trimOut,
                               const glm::vec3& start,
                               const glm::vec3& end,
                               float radius,
                               int segments,
                               int ribCount) const {
    glm::vec3 diff = end - start;
    float length = glm::length(diff);
    if (length < 0.001f) return;
    glm::vec3 dir = diff / length;

    glm::vec3 up = (std::abs(dir.y) > 0.99f) ? glm::vec3(1, 0, 0) : glm::vec3(0, 1, 0);
    glm::vec3 right = glm::normalize(glm::cross(up, dir));
    glm::vec3 orthoUp = glm::cross(dir, right);

    glm::mat4 basis(1.0f);
    basis[0] = glm::vec4(right, 0.0f);
    basis[1] = glm::vec4(orthoUp, 0.0f);
    basis[2] = glm::vec4(dir, 0.0f);

    const float panelThick = 0.34f;
    const float arcWidth = 2.0f * radius * std::sin(glm::pi<float>() / segments) + 0.07f;
    const glm::vec3 mid = (start + end) * 0.5f;

    for (int i = 0; i < segments; ++i) {
        float midA = glm::two_pi<float>() * (i + 0.5f) / segments;
        glm::vec3 radialDir = right * std::cos(midA) + orthoUp * std::sin(midA);

        glm::mat4 segRot = basis * glm::rotate(glm::mat4(1.0f), midA, glm::vec3(0.0f, 0.0f, 1.0f));
        glm::vec3 segCenter = mid + radialDir * radius;
        appendOrientedBox(out, segCenter, {panelThick, arcWidth, length}, segRot, 0.2f);
    }

    const float ribThick = 0.44f;
    const float ribWidth = arcWidth + 0.50f;
    const float ribDepth = 0.54f;
    for (int r = 0; r <= ribCount; ++r) {
        float t = (ribCount == 0) ? 0.5f : static_cast<float>(r) / ribCount;
        glm::vec3 ribPos = glm::mix(start, end, t);
        for (int i = 0; i < segments; ++i) {
            float midA = glm::two_pi<float>() * (i + 0.5f) / segments;
            glm::vec3 radialDir = right * std::cos(midA) + orthoUp * std::sin(midA);
            glm::mat4 segRot = basis * glm::rotate(glm::mat4(1.0f), midA, glm::vec3(0.0f, 0.0f, 1.0f));
            appendOrientedBox(trimOut, ribPos + radialDir * (radius + 0.14f),
                              {ribThick, ribWidth, ribDepth}, segRot, 0.25f);
        }
    }

    appendOrientedBox(out, mid - orthoUp * 1.8f, {2.8f, 0.2f, length + 0.4f}, basis, 0.25f);
}

void MarineLab::appendCorridorCollar(std::vector<LabVertex>& trimOut,
                                     const glm::vec3& center,
                                     const glm::vec3& dir,
                                     float radius,
                                     int segments) const {
    glm::vec3 nDir = glm::normalize(dir);
    glm::vec3 up = (std::abs(nDir.y) > 0.99f) ? glm::vec3(1, 0, 0) : glm::vec3(0, 1, 0);
    glm::vec3 right = glm::normalize(glm::cross(up, nDir));
    glm::vec3 orthoUp = glm::cross(nDir, right);

    glm::mat4 basis(1.0f);
    basis[0] = glm::vec4(right, 0.0f);
    basis[1] = glm::vec4(orthoUp, 0.0f);
    basis[2] = glm::vec4(nDir, 0.0f);

    const float arcWidth = 2.0f * radius * std::sin(glm::pi<float>() / segments) + 0.36f;
    for (int i = 0; i < segments; ++i) {
        float midA = glm::two_pi<float>() * (i + 0.5f) / segments;
        glm::vec3 radialDir = right * std::cos(midA) + orthoUp * std::sin(midA);
        glm::mat4 segRot = basis * glm::rotate(glm::mat4(1.0f), midA, glm::vec3(0.0f, 0.0f, 1.0f));
        appendOrientedBox(trimOut, center + radialDir * (radius + 0.24f),
                          {0.56f, arcWidth, 0.72f}, segRot, 0.25f);
    }
}

void MarineLab::buildRoomWithPortals(std::vector<LabVertex>& out,
                                     std::vector<LabVertex>& trimOut,
                                     const RoomBounds& room,
                                     float thickness,
                                     const RoomPortals& portals) const {
    const float halfX = room.size.x * 0.5f;
    const float halfZ = room.size.z * 0.5f;
    const float halfY = room.size.y * 0.5f;
    const float bottomY = room.center.y - halfY;
    const float topY = room.center.y + halfY;

    appendBox(out, {room.center.x, bottomY, room.center.z}, {room.size.x, thickness, room.size.z});
    if (room.name == "BioDomeBase") {
        appendRoofWithHole(out, {room.center.x, topY, room.center.z}, room.size.x, room.size.z, thickness, 5.65f, 32);
    } else {
        appendBox(out, {room.center.x, topY, room.center.z}, {room.size.x, thickness, room.size.z});
    }

    auto ring = [&](float y, float h, float over) {
        const float depth = (over - thickness) * 0.5f + 0.05f;
        const float w = room.size.x + over;
        const float d = room.size.z + over;
        for (float s : {-1.0f, 1.0f}) {
            appendBox(trimOut, {room.center.x, y, room.center.z + s * (d - depth) * 0.5f}, {w, h, depth});
            appendBox(trimOut, {room.center.x + s * (w - depth) * 0.5f, y, room.center.z}, {depth, h, d});
        }
    };
    ring(bottomY, 0.54f, 1.1f);
    ring(bottomY + 4.3f, 0.36f, 0.88f);
    ring(topY - 0.35f, 0.62f, 1.265f);

    const float ribOffsetsX[2] = {-room.size.x * 0.28f, room.size.x * 0.28f};
    for (float rx : ribOffsetsX) {
        appendBox(trimOut, {room.center.x + rx, room.center.y, room.center.z + halfZ + 0.14f},
                  {0.34f, room.size.y - 0.8f, 0.34f});
        appendBox(trimOut, {room.center.x + rx, room.center.y, room.center.z - halfZ - 0.14f},
                  {0.34f, room.size.y - 0.8f, 0.34f});
    }

    const float colW = thickness + 0.68f;
    const float stiltDrop = 6.1f;
    const float stiltH = room.size.y + stiltDrop;
    const float sx[2] = {-halfX + thickness * 0.25f, halfX - thickness * 0.25f};
    const float sz[2] = {-halfZ + thickness * 0.25f, halfZ - thickness * 0.25f};
    for (float x : sx) {
        for (float z : sz) {
            appendBox(trimOut, {room.center.x + x, room.center.y - stiltDrop * 0.5f, room.center.z + z},
                      {colW, stiltH, colW});
            appendBox(trimOut, {room.center.x + x, bottomY - stiltDrop + 0.25f, room.center.z + z},
                      {colW + 0.9f, 0.5f, colW + 0.9f});
        }
    }

    auto wall = [&](const glm::vec3& offset, float len, bool alongX, bool corridor, bool door) {
        const glm::vec3 c = room.center + offset;
        const float sill = thickness * 0.5f;
        if (corridor)
            appendWallWithDoorOpening(out, trimOut, c, len, room.size.y, thickness, 2.8f, 3.6f + sill, alongX);
        else if (door)
            appendWallWithDoorOpening(out, trimOut, c, len, room.size.y, thickness, 2.4f, 3.2f + sill, alongX);
        else
            appendWallWithWindowOpening(out, trimOut, c, len, room.size.y, thickness, 4.0f, 2.2f, 1.4f, alongX);
    };
    if (room.name == "ControlRoom") {
        const float z = room.center.z + halfZ;
        appendWallWithDoorOpening(out, trimOut, {room.center.x, room.center.y, z}, 3.0f, room.size.y,
                                  thickness, 2.4f, 3.2f + thickness * 0.5f, true);
        for (float s : {-1.0f, 1.0f}) {
            appendWallWithWindowOpening(out, trimOut, {room.center.x + s * 2.85f, room.center.y, z}, 2.7f,
                                        room.size.y, thickness, 2.2f, 2.2f, 1.4f, true);
            appendBox(out, {room.center.x + s * 6.1f, room.center.y, z}, {3.8f, room.size.y, thickness});
        }
    } else {
        wall({0.0f, 0.0f, halfZ}, room.size.x, true, portals.frontCorridor, portals.frontDoor);
    }
    wall({0.0f, 0.0f, -halfZ}, room.size.x, true,  portals.backCorridor,  false);
    wall({ halfX, 0.0f, 0.0f}, room.size.z, false, portals.rightCorridor, false);
    wall({-halfX, 0.0f, 0.0f}, room.size.z, false, portals.leftCorridor,  false);
}

void MarineLab::buildRoom(std::vector<LabVertex>& out,
                          std::vector<LabVertex>& trimOut,
                          const RoomBounds& room,
                          float thickness,
                          bool hasDoorFront,
                          bool hasWindowSide) const {
    RoomPortals p;
    p.frontDoor = hasDoorFront;
    p.rightWindow = hasWindowSide;
    buildRoomWithPortals(out, trimOut, room, thickness, p);
}

void MarineLab::build(float seaFloorY) {
    cleanup();
    m_rooms.clear();
    m_openings.clear();

    const float baseY = seaFloorY + 7.0f;
    const float wallT = 0.6f;

    m_rooms.push_back({"ControlRoom", {0.0f, baseY, 0.0f}, {16.0f, 8.0f, 14.0f}});
    m_rooms.push_back({"BioDomeBase", {28.0f, baseY, 0.0f}, {14.0f, 7.0f, 14.0f}});
    m_rooms.push_back({"SubBay", {0.0f, baseY + 0.7f, -28.0f}, {18.0f, 8.5f, 16.0f}});
    m_rooms.push_back({"LaunchPlatform", {-28.0f, baseY + 0.5f, 0.0f}, {16.0f, 6.0f, 16.0f}});

    std::vector<LabVertex> structureVerts;
    std::vector<LabVertex> trimVerts;
    structureVerts.reserve(24000);
    trimVerts.reserve(20000);

    RoomPortals controlPortals{true, false, true, true, true, false};
    RoomPortals bioPortals{true, true, false, true, false, false};
    RoomPortals subPortals{true, false, false, false, false, true};
    RoomPortals launchPortals{true, false, true, false, false, false};

    buildRoomWithPortals(structureVerts, trimVerts, m_rooms[0], wallT, controlPortals);
    buildRoomWithPortals(structureVerts, trimVerts, m_rooms[1], wallT, bioPortals);
    buildRoomWithPortals(structureVerts, trimVerts, m_rooms[2], wallT, subPortals);
    buildRoomWithPortals(structureVerts, trimVerts, m_rooms[3], wallT, launchPortals);

    const RoomPortals portals[4] = {controlPortals, bioPortals, subPortals, launchPortals};
    for (int i = 0; i < 4; ++i) {
        const RoomBounds& r = m_rooms[i];
        const RoomPortals& p = portals[i];
        const float base = r.center.y - r.size.y * 0.5f;
        auto add = [&](bool corridor, bool door, float dx, float dz, bool alongX) {
            const bool isDoor = corridor || door;
            const float w = corridor ? 2.8f : (door ? 2.4f : 4.0f);
            const float h = corridor ? 3.6f : (door ? 3.2f : 2.2f);
            const float y = base + h * 0.5f + (isDoor ? wallT * 0.5f : 1.4f);
            const glm::vec3 size = alongX ? glm::vec3(w, h, wallT) : glm::vec3(wallT, h, w);
            m_openings.push_back({r.name, isDoor ? "door" : "window",
                                  {r.center.x + dx, y, r.center.z + dz}, size});
        };
        add(p.frontCorridor, p.frontDoor, 0.0f,  r.size.z * 0.5f, true);
        add(p.backCorridor,  false,       0.0f, -r.size.z * 0.5f, true);
        add(p.rightCorridor, false,  r.size.x * 0.5f, 0.0f, false);
        add(p.leftCorridor,  false, -r.size.x * 0.5f, 0.0f, false);
    }

    for (float s : {-1.0f, 1.0f}) {
        const RoomBounds& c = m_rooms[0];
        m_openings.push_back({c.name, "window",
                              {c.center.x + s * 2.85f, c.center.y - c.size.y * 0.5f + 2.5f, c.center.z + c.size.z * 0.5f},
                              {2.2f, 2.2f, wallT}});
    }

    auto axis = [&](const RoomBounds& r, float dx, float dz) {
        return glm::vec3(r.center.x + dx,
                         r.center.y - r.size.y * 0.5f + wallT * 0.5f + 1.7f,
                         r.center.z + dz);
    };
    const glm::vec3 links[3][2] = {
        {axis(m_rooms[0],  8.0f, 0.0f), axis(m_rooms[1], -7.0f, 0.0f)},
        {axis(m_rooms[0], 0.0f, -7.0f), axis(m_rooms[2], 0.0f,  8.0f)},
        {axis(m_rooms[0], -8.0f, 0.0f), axis(m_rooms[3],  8.0f, 0.0f)}};
    const std::size_t corridorStart = structureVerts.size();
    std::vector<std::size_t> plateEnds;
    for (const auto& l : links) {
        appendCorridor(structureVerts, trimVerts, l[0], l[1], 2.2f, 18, 4);
        plateEnds.push_back(structureVerts.size());
        appendCorridorCollar(trimVerts, l[0], l[1] - l[0], 2.2f, 18);
        appendCorridorCollar(trimVerts, l[1], l[1] - l[0], 2.2f, 18);
    }

    const std::size_t corridorEnd = structureVerts.size();

    m_doors.clear();
    std::vector<LabVertex> doorVerts;
    for (const auto& o : m_openings) {
        if (o.type != "door") continue;
        m_doors.push_back(o);
        glm::vec3 size = o.size;
        if (size.x > size.z) size.z = 0.15f;
        else size.x = 0.15f;
        appendBox(doorVerts, o.center, size);
    }
    uploadBuffer(doorVerts, m_doorVao, m_doorVbo, m_doorVertexCount);

    {
        const RoomBounds& l = m_rooms[3];
        const float x = l.center.x;
        const float y = l.center.y - l.size.y * 0.5f;
        const float z = l.center.z + l.size.z * 0.5f;
        const float top = y + wallT * 0.5f;
        appendBox(structureVerts, {x, y, z + 6.0f}, {16.0f, wallT, 12.0f});
        appendBox(trimVerts, {x, top + 1.1f, z + 11.9f}, {16.0f, 0.12f, 0.12f});
        for (int i = 0; i <= 8; ++i) {
            appendBox(trimVerts, {x - 7.9f + i * 1.975f, top + 0.55f, z + 11.9f}, {0.12f, 1.1f, 0.12f});
        }
        for (float side : {-1.0f, 1.0f}) {
            appendBox(trimVerts, {x + side * 7.9f, top + 1.1f, z + 6.0f}, {0.12f, 0.12f, 12.0f});
            for (int i = 0; i <= 5; ++i) {
                appendBox(trimVerts, {x + side * 7.9f, top + 0.55f, z + i * 2.2f}, {0.12f, 1.1f, 0.12f});
            }
            appendBox(trimVerts, {x + side * 7.0f, y - 3.25f, z + 11.0f}, {0.6f, 6.5f, 0.6f});
        }
    }

    std::vector<LabVertex> shaded[4];
    for (std::size_t i = 0; i + 2 < structureVerts.size(); i += 3) {
        const glm::vec3& n = structureVerts[i].normal;
        int k = std::abs(n.x) > std::abs(n.z) ? 2 : 3;
        if (i >= corridorStart && i < corridorEnd) {
            k = 3;
            for (std::size_t end : plateEnds) {
                if (i >= end - 36 && i < end) k = 0;
            }
        } else if (n.y > 0.7f) {
            k = structureVerts[i].position.y < baseY + 2.0f ? 0 : 3;
        } else if (n.y < -0.7f) {
            k = 1;
        }
        shaded[k].insert(shaded[k].end(), structureVerts.begin() + i, structureVerts.begin() + i + 3);
    }
    structureVerts.clear();
    for (int k = 0; k < 4; ++k) {
        m_shadeCount[k] = static_cast<int>(shaded[k].size());
        structureVerts.insert(structureVerts.end(), shaded[k].begin(), shaded[k].end());
    }

    uploadBuffer(structureVerts, m_structureVao, m_structureVbo, m_structureVertexCount);
    uploadBuffer(trimVerts, m_trimVao, m_trimVbo, m_trimVertexCount);
}

void MarineLab::uploadBuffer(const std::vector<LabVertex>& verts,
                             unsigned int& vao,
                             unsigned int& vbo,
                             int& vertexCount) {
    vertexCount = static_cast<int>(verts.size());
    if (vertexCount == 0) return;

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(LabVertex), verts.data(), GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(LabVertex),
                          reinterpret_cast<void*>(offsetof(LabVertex, position)));

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(LabVertex),
                          reinterpret_cast<void*>(offsetof(LabVertex, texCoord)));

    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(LabVertex),
                          reinterpret_cast<void*>(offsetof(LabVertex, normal)));

    glBindVertexArray(0);
}

void MarineLab::openDoors() {
    m_doorTarget = 1.0f;
}

void MarineLab::closeDoors() {
    m_doorTarget = 0.0f;
}

void MarineLab::update(float deltaTime) {
    const float speed = 1.8f;
    if (m_doorOpen < m_doorTarget) {
        m_doorOpen = std::min(m_doorTarget, m_doorOpen + speed * deltaTime);
    } else if (m_doorOpen > m_doorTarget) {
        m_doorOpen = std::max(m_doorTarget, m_doorOpen - speed * deltaTime);
    }
}

void MarineLab::draw(unsigned int shaderProgramID) const {
    if (shaderProgramID == 0) return;

    glUseProgram(shaderProgramID);

    glm::mat4 model(1.0f);
    GLint loc = glGetUniformLocation(shaderProgramID, "model");
    if (loc != -1) glUniformMatrix4fv(loc, 1, GL_FALSE, &model[0][0]);

    loc = glGetUniformLocation(shaderProgramID, "useSeaweedSway");
    if (loc != -1) glUniform1i(loc, GL_FALSE);

    loc = glGetUniformLocation(shaderProgramID, "useAlphaCutout");
    if (loc != -1) glUniform1i(loc, GL_FALSE);

    loc = glGetUniformLocation(shaderProgramID, "useUnlitTexture");
    if (loc != -1) glUniform1i(loc, GL_FALSE);

    loc = glGetUniformLocation(shaderProgramID, "useEmission");
    if (loc != -1) glUniform1i(loc, GL_FALSE);

    GLint useColorLoc = glGetUniformLocation(shaderProgramID, "useObjectColor");
    if (useColorLoc != -1) glUniform1i(useColorLoc, GL_TRUE);

    GLint colorLoc = glGetUniformLocation(shaderProgramID, "objectColor");

    if (m_structureVao != 0 && m_structureVertexCount > 0) {
        const glm::vec3 shades[4] = {
            {0.36f, 0.33f, 0.30f},
            {0.66f, 0.76f, 0.84f},
            {0.38f, 0.54f, 0.66f},
            {0.48f, 0.65f, 0.77f}
        };
        glBindVertexArray(m_structureVao);
        int first = 0;
        for (int k = 0; k < 4; ++k) {
            if (colorLoc != -1) glUniform4f(colorLoc, shades[k].r, shades[k].g, shades[k].b, 1.0f);
            glDrawArrays(GL_TRIANGLES, first, m_shadeCount[k]);
            first += m_shadeCount[k];
        }
    }

    if (m_trimVao != 0 && m_trimVertexCount > 0) {
        if (colorLoc != -1) glUniform4f(colorLoc, 0.17f, 0.24f, 0.31f, 1.0f);
        glBindVertexArray(m_trimVao);
        glDrawArrays(GL_TRIANGLES, 0, m_trimVertexCount);
    }

    if (m_doorVao != 0 && m_doorVertexCount > 0) {
        if (colorLoc != -1) glUniform4f(colorLoc, 0.72f, 0.52f, 0.20f, 1.0f);
        GLint modelLoc = glGetUniformLocation(shaderProgramID, "model");
        glBindVertexArray(m_doorVao);
        const float scaleY = 1.0f - 0.92f * m_doorOpen;
        for (std::size_t i = 0; i < m_doors.size(); ++i) {
            const float topY = m_doors[i].center.y + m_doors[i].size.y * 0.5f;
            glm::mat4 doorModel(1.0f);
            doorModel = glm::translate(doorModel, {0.0f, topY, 0.0f});
            doorModel = glm::scale(doorModel, {1.0f, scaleY, 1.0f});
            doorModel = glm::translate(doorModel, {0.0f, -topY, 0.0f});
            if (modelLoc != -1) glUniformMatrix4fv(modelLoc, 1, GL_FALSE, &doorModel[0][0]);
            glDrawArrays(GL_TRIANGLES, static_cast<GLint>(i * 36), 36);
        }
        if (modelLoc != -1) glUniformMatrix4fv(modelLoc, 1, GL_FALSE, &model[0][0]);
    }

    glBindVertexArray(0);

    if (useColorLoc != -1) glUniform1i(useColorLoc, GL_FALSE);
}

void MarineLab::cleanup() {
    if (m_structureVbo != 0) { glDeleteBuffers(1, &m_structureVbo); m_structureVbo = 0; }
    if (m_structureVao != 0) { glDeleteVertexArrays(1, &m_structureVao); m_structureVao = 0; }
    m_structureVertexCount = 0;

    if (m_trimVbo != 0) { glDeleteBuffers(1, &m_trimVbo); m_trimVbo = 0; }
    if (m_trimVao != 0) { glDeleteVertexArrays(1, &m_trimVao); m_trimVao = 0; }
    m_trimVertexCount = 0;

    if (m_doorVbo != 0) { glDeleteBuffers(1, &m_doorVbo); m_doorVbo = 0; }
    if (m_doorVao != 0) { glDeleteVertexArrays(1, &m_doorVao); m_doorVao = 0; }
    m_doorVertexCount = 0;
}
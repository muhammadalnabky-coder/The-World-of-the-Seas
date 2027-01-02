#pragma once

#include <glm/glm.hpp>
#include <string>
#include <vector>

struct LabVertex {
    glm::vec3 position;
    glm::vec2 texCoord;
    glm::vec3 normal;
};

struct RoomBounds {
    std::string name;
    glm::vec3 center;
    glm::vec3 size;
};

struct LabOpening {
    std::string roomName;
    std::string type;
    glm::vec3 center;
    glm::vec3 size;
};

struct RoomPortals {
    bool frontDoor = true;
    bool rightWindow = false;
    bool rightCorridor = false;
    bool leftCorridor = false;
    bool backCorridor = false;
    bool frontCorridor = false;
};

class MarineLab {
public:
    MarineLab();
    ~MarineLab();

    void build(float seaFloorY);
    void update(float deltaTime);
    void draw(unsigned int shaderProgramID) const;
    void cleanup();

    void openDoors();
    void closeDoors();
    bool areDoorsOpen() const { return m_doorOpen > 0.65f; }
    float doorOpenAmount() const { return m_doorOpen; }

    const std::vector<RoomBounds>& rooms() const { return m_rooms; }
    const std::vector<LabOpening>& openings() const { return m_openings; }

private:
    void appendBox(std::vector<LabVertex>& out,
                   const glm::vec3& center,
                   const glm::vec3& size,
                   float uvScale = 0.25f) const;

    void appendRoofWithHole(std::vector<LabVertex>& out,
                            const glm::vec3& center,
                            float sizeX,
                            float sizeZ,
                            float thickness,
                            float holeRadius,
                            int segments = 32) const;

    void appendOrientedBox(std::vector<LabVertex>& out,
                           const glm::vec3& center,
                           const glm::vec3& size,
                           const glm::mat4& rotation,
                           float uvScale = 0.25f) const;

    void appendWallWithDoorOpening(std::vector<LabVertex>& out,
                                   std::vector<LabVertex>& trimOut,
                                   const glm::vec3& wallCenter,
                                   float wallLength,
                                   float wallHeight,
                                   float thickness,
                                   float doorWidth,
                                   float doorHeight,
                                   bool alongX) const;

    void appendWallWithWindowOpening(std::vector<LabVertex>& out,
                                     std::vector<LabVertex>& trimOut,
                                     const glm::vec3& wallCenter,
                                     float wallLength,
                                     float wallHeight,
                                     float thickness,
                                     float winWidth,
                                     float winHeight,
                                     float sillHeight,
                                     bool alongX) const;

    void appendCorridor(std::vector<LabVertex>& out,
                        std::vector<LabVertex>& trimOut,
                        const glm::vec3& start,
                        const glm::vec3& end,
                        float radius,
                        int segments,
                        int ribCount) const;

    void appendCorridorCollar(std::vector<LabVertex>& trimOut,
                              const glm::vec3& center,
                              const glm::vec3& dir,
                              float radius,
                              int segments) const;

    void buildRoomWithPortals(std::vector<LabVertex>& out,
                              std::vector<LabVertex>& trimOut,
                              const RoomBounds& room,
                              float thickness,
                              const RoomPortals& portals) const;

    void buildRoom(std::vector<LabVertex>& out,
                   std::vector<LabVertex>& trimOut,
                   const RoomBounds& room,
                   float thickness,
                   bool hasDoorFront,
                   bool hasWindowSide) const;

    static void uploadBuffer(const std::vector<LabVertex>& verts,
                             unsigned int& vao,
                             unsigned int& vbo,
                             int& vertexCount);

    std::vector<RoomBounds> m_rooms;
    std::vector<LabOpening> m_openings;

    unsigned int m_structureVao = 0;
    unsigned int m_structureVbo = 0;
    int m_structureVertexCount = 0;
    int m_shadeCount[4] = {};

    unsigned int m_trimVao = 0;
    unsigned int m_trimVbo = 0;
    int m_trimVertexCount = 0;

    unsigned int m_doorVao = 0;
    unsigned int m_doorVbo = 0;
    int m_doorVertexCount = 0;
    std::vector<LabOpening> m_doors;
    float m_doorOpen = 0.0f;
    float m_doorTarget = 0.0f;
};
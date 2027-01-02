
#include "Seaweed.h"
#include "Terrain.h"

#include <stb_image.h>
#include <GLFW/glfw3.h>

#include <glm/gtc/constants.hpp>

#include <cmath>
#include <iostream>
#include <random>
#include <vector>
#include <algorithm>
#include <utility>
#include <array>

namespace
{
    constexpr float PI = 3.14159265359f;

    constexpr int NORMAL_CLUSTER_COUNT = 150;
    constexpr int ABYSS_CLUSTER_COUNT = 480;

    constexpr int ABYSS_EDGE_PERCENT = 78;

    constexpr float ABYSS_NEAR_SIZE = 1.25f;
    constexpr float ABYSS_DEEP_SIZE = 7.6f;

    constexpr float ABYSS_EDGE_MARGIN = 0.18f;
    constexpr float ABYSS_MAX_EDGE_DISTANCE = 2.2f;

    constexpr int TUBE_RINGS = 10;
    constexpr int TUBE_SEGMENTS = 10;

    struct MeshData
    {
        std::vector<glm::vec3> positions;
        std::vector<glm::vec2> uvs;
        std::vector<glm::vec3> normals;
    };

    float getSeaweedGroundHeight(float x, float z)
    {
        return
            0.8f * std::sin(0.12f * x) * std::cos(0.12f * z)
            + 0.3f * std::sin(0.25f * z);
    }

    glm::vec3 safeNormalize(const glm::vec3& v)
    {
        float len = glm::length(v);

        if (len < 0.00001f)
            return glm::vec3(0.0f, 1.0f, 0.0f);

        return v / len;
    }

    float randomFloat(
        std::mt19937& rng,
        float minValue,
        float maxValue
    )
    {
        std::uniform_real_distribution<float> dist(
            minValue,
            maxValue
        );

        return dist(rng);
    }

    int randomInt(
        std::mt19937& rng,
        int minValue,
        int maxValue
    )
    {
        std::uniform_int_distribution<int> dist(
            minValue,
            maxValue
        );

        return dist(rng);
    }

    glm::vec3 randomDirection(
        std::mt19937& rng
    )
    {
        float angle = randomFloat(rng, 0.0f, 2.0f * PI);
        float y = randomFloat(rng, -0.35f, 0.65f);

        float horizontal = std::sqrt(
            std::max(0.0f, 1.0f - y * y)
        );

        return safeNormalize(glm::vec3(
            std::cos(angle) * horizontal,
            y,
            std::sin(angle) * horizontal
        ));
    }

    void addTriangleSmooth(
        MeshData& mesh,
        const glm::vec3& a,
        const glm::vec3& b,
        const glm::vec3& c,
        const glm::vec3& normalA,
        const glm::vec3& normalB,
        const glm::vec3& normalC,
        const glm::vec2& uvA,
        const glm::vec2& uvB,
        const glm::vec2& uvC
    )
    {
        mesh.positions.push_back(a);
        mesh.positions.push_back(b);
        mesh.positions.push_back(c);

        mesh.normals.push_back(safeNormalize(normalA));
        mesh.normals.push_back(safeNormalize(normalB));
        mesh.normals.push_back(safeNormalize(normalC));

        mesh.uvs.push_back(uvA);
        mesh.uvs.push_back(uvB);
        mesh.uvs.push_back(uvC);
    }

    // --------------------------------------------------
    // Organic curved tube
    // Used for branches, fingers, worms and coral.
    // --------------------------------------------------

    void addOrganicTube(
        MeshData& mesh,
        const glm::vec3& start,
        const glm::vec3& end,
        float startRadius,
        float endRadius,
        float bend,
        float secondaryBend,
        float phase,
        float irregularity
    )
    {
        glm::vec3 direction = end - start;

        if (glm::length(direction) < 0.0001f)
            return;

        glm::vec3 axis = safeNormalize(direction);

        glm::vec3 reference(0.0f, 1.0f, 0.0f);

        if (std::abs(glm::dot(axis, reference)) > 0.92f)
            reference = glm::vec3(1.0f, 0.0f, 0.0f);

        glm::vec3 side = safeNormalize(
            glm::cross(axis, reference)
        );

        glm::vec3 forward = safeNormalize(
            glm::cross(side, axis)
        );

        auto centerAt = [&](float t)
        {
            float curve = std::sin(PI * t);

            glm::vec3 center = glm::mix(start, end, t);

            center += side * (
                bend * curve
                + 0.10f * bend * std::sin(2.0f * PI * t + phase)
            );

            center += forward * (
                secondaryBend * curve
                + 0.08f * secondaryBend
                * std::sin(2.0f * PI * t + phase * 1.7f)
            );

            return center;
        };

        std::array<std::array<glm::vec3, TUBE_SEGMENTS>, TUBE_RINGS + 1>
            vertices;

        std::array<std::array<glm::vec3, TUBE_SEGMENTS>, TUBE_RINGS + 1>
            normals;

        for (int ring = 0; ring <= TUBE_RINGS; ++ring)
        {
            float t = static_cast<float>(ring) / TUBE_RINGS;

            glm::vec3 center = centerAt(t);

            float beforeT = std::max(0.0f, t - 0.01f);
            float afterT = std::min(1.0f, t + 0.01f);

            glm::vec3 tangent = safeNormalize(
                centerAt(afterT) - centerAt(beforeT)
            );

            glm::vec3 localSide = safeNormalize(
                glm::cross(tangent, reference)
            );

            glm::vec3 localUp = safeNormalize(
                glm::cross(localSide, tangent)
            );

            float taper = glm::mix(
                startRadius,
                endRadius,
                t
            );

            // Smooth organic taper.
            taper *= 1.0f + 0.12f * std::sin(
                t * PI * 3.0f + phase
            );

            for (int segment = 0; segment < TUBE_SEGMENTS; ++segment)
            {
                float angle =
                    2.0f * PI * segment / TUBE_SEGMENTS;

                float surfaceNoise =
                    1.0f
                    + irregularity
                    * std::sin(angle * 3.0f + phase)
                    * std::sin(t * PI * 2.5f + phase);

                float radius = taper * surfaceNoise;

                glm::vec3 radial =
                    localSide * std::cos(angle)
                    + localUp * std::sin(angle);

                vertices[ring][segment] =
                    center + radial * radius;

                normals[ring][segment] = radial;
            }
        }

        for (int ring = 0; ring < TUBE_RINGS; ++ring)
        {
            float v0 = static_cast<float>(ring) / TUBE_RINGS;
            float v1 = static_cast<float>(ring + 1) / TUBE_RINGS;

            for (int segment = 0; segment < TUBE_SEGMENTS; ++segment)
            {
                int next = (segment + 1) % TUBE_SEGMENTS;

                float u0 =
                    static_cast<float>(segment) / TUBE_SEGMENTS;

                float u1 =
                    static_cast<float>(segment + 1) / TUBE_SEGMENTS;

                const glm::vec3& a = vertices[ring][segment];
                const glm::vec3& b = vertices[ring][next];
                const glm::vec3& c = vertices[ring + 1][segment];
                const glm::vec3& d = vertices[ring + 1][next];

                const glm::vec3& na = normals[ring][segment];
                const glm::vec3& nb = normals[ring][next];
                const glm::vec3& nc = normals[ring + 1][segment];
                const glm::vec3& nd = normals[ring + 1][next];

                addTriangleSmooth(
                    mesh, a, b, c,
                    na, nb, nc,
                    { u0, v0 }, { u1, v0 }, { u0, v1 }
                );

                addTriangleSmooth(
                    mesh, b, d, c,
                    nb, nd, nc,
                    { u1, v0 }, { u1, v1 }, { u0, v1 }
                );
            }
        }
    }

    // --------------------------------------------------
    // Irregular organic sphere
    // --------------------------------------------------

    void addLobedSphere(
        MeshData& mesh,
        const glm::vec3& center,
        float radius,
        float phase,
        float lobeStrength,
        int longitudeSegments = 18,
        int latitudeSegments = 12
    )
    {
        std::vector<std::vector<glm::vec3>> vertices(
            latitudeSegments + 1,
            std::vector<glm::vec3>(longitudeSegments + 1)
        );

        std::vector<std::vector<glm::vec3>> normals(
            latitudeSegments + 1,
            std::vector<glm::vec3>(longitudeSegments + 1)
        );

        for (int lat = 0; lat <= latitudeSegments; ++lat)
        {
            float v = static_cast<float>(lat) / latitudeSegments;
            float theta = PI * v;

            for (int lon = 0; lon <= longitudeSegments; ++lon)
            {
                float u = static_cast<float>(lon) / longitudeSegments;
                float phi = 2.0f * PI * u;

                float lobe =
                    std::sin(3.0f * theta + phase)
                    * std::cos(4.0f * phi + phase);

                lobe += 0.45f *
                    std::sin(5.0f * phi + phase * 1.3f)
                    * std::sin(2.0f * theta);

                lobe += 0.25f *
                    std::cos(7.0f * phi + phase)
                    * std::sin(4.0f * theta);

                float r = radius * (
                    1.0f + lobeStrength * lobe
                );

                glm::vec3 normal(
                    std::sin(theta) * std::cos(phi),
                    std::cos(theta),
                    std::sin(theta) * std::sin(phi)
                );

                vertices[lat][lon] =
                    center + normal * r;

                normals[lat][lon] = normal;
            }
        }

        for (int lat = 0; lat < latitudeSegments; ++lat)
        {
            for (int lon = 0; lon < longitudeSegments; ++lon)
            {
                const auto& a = vertices[lat][lon];
                const auto& b = vertices[lat][lon + 1];
                const auto& c = vertices[lat + 1][lon];
                const auto& d = vertices[lat + 1][lon + 1];

                const auto& na = normals[lat][lon];
                const auto& nb = normals[lat][lon + 1];
                const auto& nc = normals[lat + 1][lon];
                const auto& nd = normals[lat + 1][lon + 1];

                float u0 = static_cast<float>(lon) / longitudeSegments;
                float u1 = static_cast<float>(lon + 1) / longitudeSegments;

                float v0 = static_cast<float>(lat) / latitudeSegments;
                float v1 = static_cast<float>(lat + 1) / latitudeSegments;

                addTriangleSmooth(
                    mesh, a, c, b,
                    na, nc, nb,
                    { u0, v0 }, { u0, v1 }, { u1, v0 }
                );

                addTriangleSmooth(
                    mesh, b, c, d,
                    nb, nc, nd,
                    { u1, v0 }, { u0, v1 }, { u1, v1 }
                );
            }
        }
    }

    // --------------------------------------------------
    // 1. Thin branching cone
    // --------------------------------------------------

    void addBranchingCone(
        MeshData& mesh,
        const glm::vec3& base,
        float height,
        float radius,
        float angle,
        std::mt19937& rng
    )
    {
        glm::vec3 top =
            base + glm::vec3(0.0f, height, 0.0f);

        addOrganicTube(
            mesh,
            base,
            top,
            radius * 0.30f,
            radius * 0.015f,
            radius * 0.20f,
            radius * 0.12f,
            angle,
            0.10f
        );

        int branchCount = randomInt(rng, 5, 9);

        for (int i = 0; i < branchCount; ++i)
        {
            float t = randomFloat(rng, 0.18f, 0.88f);

            glm::vec3 branchStart =
                base + glm::vec3(
                    0.0f,
                    height * t,
                    0.0f
                );

            float branchAngle =
                angle + 2.0f * PI * i / branchCount
                + randomFloat(rng, -0.35f, 0.35f);

            float branchLength =
                height * randomFloat(rng, 0.18f, 0.42f);

            glm::vec3 branchEnd =
                branchStart + glm::vec3(
                    std::cos(branchAngle) * branchLength * 0.8f,
                    branchLength * randomFloat(rng, 0.25f, 0.65f),
                    std::sin(branchAngle) * branchLength * 0.8f
                );

            float branchRadius = radius * randomFloat(rng, 0.10f, 0.18f);

            addOrganicTube(
                mesh,
                branchStart,
                branchEnd,
                branchRadius,
                branchRadius * 0.02f,
                branchLength * 0.15f,
                branchLength * 0.08f,
                branchAngle,
                0.12f
            );
        }
    }

    // --------------------------------------------------
    // 2. Cluster of overlapping organic spheres
    // --------------------------------------------------

    void addSphereCluster(
        MeshData& mesh,
        const glm::vec3& base,
        float radius,
        float height,
        float phase,
        std::mt19937& rng
    )
    {
        int count = randomInt(rng, 5, 9);

        for (int i = 0; i < count; ++i)
        {
            float angle = 2.0f * PI * i / count
                + randomFloat(rng, -0.3f, 0.3f);

            float distance = radius * randomFloat(rng, 0.35f, 0.85f);

            glm::vec3 center =
                base + glm::vec3(
                    std::cos(angle) * distance,
                    randomFloat(rng, 0.25f, 0.85f) * height,
                    std::sin(angle) * distance
                );

            float sphereRadius =
                radius * randomFloat(rng, 0.30f, 0.58f);

            addLobedSphere(
                mesh,
                center,
                sphereRadius,
                phase + i * 1.7f,
                randomFloat(rng, 0.08f, 0.20f)
            );
        }

        // Lower central mass.
        addLobedSphere(
            mesh,
            base + glm::vec3(0.0f, height * 0.35f, 0.0f),
            radius * 0.55f,
            phase,
            0.13f
        );
    }

    // --------------------------------------------------
    // 3. Spiky organic sphere
    // --------------------------------------------------

    void addSpikySphere(
        MeshData& mesh,
        const glm::vec3& base,
        float radius,
        float height,
        float phase,
        std::mt19937& rng
    )
    {
        glm::vec3 center =
            base + glm::vec3(0.0f, height * 0.55f, 0.0f);

        float sphereRadius = radius * 0.75f;

        addLobedSphere(
            mesh,
            center,
            sphereRadius,
            phase,
            0.17f,
            20,
            14
        );

        int spikeCount = randomInt(rng, 13, 20);

        for (int i = 0; i < spikeCount; ++i)
        {
            glm::vec3 dir = randomDirection(rng);

            glm::vec3 start =
                center + dir * sphereRadius * 0.80f;

            float spikeLength =
                radius * randomFloat(rng, 0.25f, 0.60f);

            glm::vec3 end =
                start + dir * spikeLength;

            end.y += randomFloat(rng, -0.12f, 0.25f) * height;

            addOrganicTube(
                mesh,
                start,
                end,
                radius * randomFloat(rng, 0.09f, 0.14f),
                radius * 0.008f,
                spikeLength * 0.10f,
                spikeLength * 0.08f,
                phase + i,
                0.10f
            );
        }
    }

    // --------------------------------------------------
    // 4. Group of organic sea fingers
    // --------------------------------------------------

    void addSeaFingers(
        MeshData& mesh,
        const glm::vec3& base,
        float radius,
        float height,
        float angle,
        std::mt19937& rng
    )
    {
        int fingerCount = randomInt(rng, 4, 8);

        for (int i = 0; i < fingerCount; ++i)
        {
            float a =
                angle + 2.0f * PI * i / fingerCount
                + randomFloat(rng, -0.3f, 0.3f);

            float distance = radius * randomFloat(rng, 0.15f, 0.55f);

            glm::vec3 start =
                base + glm::vec3(
                    std::cos(a) * distance,
                    0.0f,
                    std::sin(a) * distance
                );

            float h = height * randomFloat(rng, 0.55f, 1.20f);

            glm::vec3 end =
                start + glm::vec3(
                    std::cos(a) * radius * randomFloat(rng, 0.25f, 0.75f),
                    h,
                    std::sin(a) * radius * randomFloat(rng, 0.25f, 0.75f)
                );

            float thick = radius * randomFloat(rng, 0.12f, 0.22f);

            addOrganicTube(
                mesh,
                start,
                end,
                thick,
                thick * randomFloat(rng, 0.04f, 0.15f),
                radius * randomFloat(rng, 0.15f, 0.45f),
                radius * randomFloat(rng, 0.10f, 0.35f),
                a,
                0.15f
            );
        }
    }

    // --------------------------------------------------
    // 5. Twisting worm-like bodies
    // --------------------------------------------------

    void addWorms(
        MeshData& mesh,
        const glm::vec3& base,
        float radius,
        float height,
        float phase,
        std::mt19937& rng
    )
    {
        int wormCount = randomInt(rng, 2, 4);

        for (int i = 0; i < wormCount; ++i)
        {
            float angle =
                phase + 2.0f * PI * i / wormCount;

            glm::vec3 start =
                base + glm::vec3(
                    std::cos(angle) * radius * 0.25f,
                    height * randomFloat(rng, 0.05f, 0.20f),
                    std::sin(angle) * radius * 0.25f
                );

            float length = height * randomFloat(rng, 0.65f, 1.10f);

            glm::vec3 end =
                start + glm::vec3(
                    std::cos(angle) * radius * randomFloat(rng, 0.5f, 1.0f),
                    length,
                    std::sin(angle) * radius * randomFloat(rng, 0.5f, 1.0f)
                );

            float thick = radius * randomFloat(rng, 0.15f, 0.25f);

            addOrganicTube(
                mesh,
                start,
                end,
                thick,
                thick * randomFloat(rng, 0.15f, 0.35f),
                radius * randomFloat(rng, 0.35f, 0.85f),
                radius * randomFloat(rng, 0.25f, 0.65f),
                phase + i * 2.1f,
                0.18f
            );
        }
    }

    // --------------------------------------------------
    // 6. Recursive branching coral
    // --------------------------------------------------

    void addCoralBranch(
        MeshData& mesh,
        const glm::vec3& start,
        const glm::vec3& direction,
        float length,
        float radius,
        int depth,
        float phase,
        std::mt19937& rng
    )
    {
        if (depth < 0 || length < 0.12f || radius < 0.015f)
            return;

        glm::vec3 end =
            start + safeNormalize(direction) * length;

        glm::vec3 bendDirection =
            randomDirection(rng);

        addOrganicTube(
            mesh,
            start,
            end,
            radius,
            radius * 0.55f,
            length * 0.12f,
            length * 0.08f,
            phase,
            0.13f
        );

        if (depth == 0)
            return;

        int children = randomInt(rng, 2, 3);

        for (int i = 0; i < children; ++i)
        {
            float t = randomFloat(rng, 0.55f, 0.90f);

            glm::vec3 branchStart =
                glm::mix(start, end, t);

            glm::vec3 newDirection =
                safeNormalize(
                    safeNormalize(direction) * 0.45f
                    + bendDirection * randomFloat(rng, 0.25f, 0.65f)
                    + randomDirection(rng) * 0.35f
                );

            float newLength =
                length * randomFloat(rng, 0.48f, 0.72f);

            addCoralBranch(
                mesh,
                branchStart,
                newDirection,
                newLength,
                radius * randomFloat(rng, 0.55f, 0.72f),
                depth - 1,
                phase + i * 1.4f,
                rng
            );
        }
    }

    void addOrganicCoral(
        MeshData& mesh,
        const glm::vec3& base,
        float radius,
        float height,
        float angle,
        std::mt19937& rng
    )
    {
        glm::vec3 rootDirection(
            0.0f, 1.0f, 0.0f
        );

        glm::vec3 rootEnd =
            base + glm::vec3(0.0f, height * 0.35f, 0.0f);

        addOrganicTube(
            mesh,
            base,
            rootEnd,
            radius * 0.28f,
            radius * 0.20f,
            radius * 0.12f,
            radius * 0.10f,
            angle,
            0.12f
        );

        int mainBranches = randomInt(rng, 3, 5);

        for (int i = 0; i < mainBranches; ++i)
        {
            float a =
                angle + 2.0f * PI * i / mainBranches;

            glm::vec3 direction = safeNormalize(glm::vec3(
                std::cos(a) * randomFloat(rng, 0.45f, 0.90f),
                randomFloat(rng, 0.55f, 1.0f),
                std::sin(a) * randomFloat(rng, 0.45f, 0.90f)
            ));

            addCoralBranch(
                mesh,
                rootEnd,
                direction,
                height * randomFloat(rng, 0.45f, 0.70f),
                radius * randomFloat(rng, 0.16f, 0.23f),
                2,
                angle + i,
                rng
            );
        }
    }

} // namespace


// ==================================================
// Constructor
// ==================================================

Seaweed::Seaweed()
{
    const char* texturePaths[SPECIES_COUNT] =
    {
        "Textures/Seaweed/red_seaweed.png",
        "Textures/Seaweed/pink_seaweed.png",
        "Textures/Seaweed/emerald_seaweed.png",
        "Textures/Seaweed/gold_seaweed.png",
        "Textures/Seaweed/turquoise_seaweed.png",
        "Textures/Seaweed/purple_seaweed.png",
        "Textures/Seaweed/copper_seaweed.png",
        "Textures/Seaweed/gold2_seaweed.png",
        "Textures/Seaweed/green_seaweed.png",
        "Textures/Seaweed/green2_seaweed.png",
        "Textures/Seaweed/pink2_seaweed.png",
        "Textures/Seaweed/red2_seaweed.png"
    };

    for (int i = 0; i < SPECIES_COUNT; ++i)
    {
        loadTexture(
            texturePaths[i],
            seaweedTextures[i]
        );
    }

    generateSeaweed();
}


// ==================================================
// Destructor
// ==================================================

Seaweed::~Seaweed()
{
    for (GLuint texture : seaweedTextures)
    {
        if (texture != 0)
            glDeleteTextures(1, &texture);
    }
}


// ==================================================
// Load Texture
// ==================================================

bool Seaweed::loadTexture(
    const char* path,
    GLuint& textureID
)
{
    int width = 0;
    int height = 0;
    int channels = 0;

    stbi_set_flip_vertically_on_load(true);

    unsigned char* image = stbi_load(
        path,
        &width,
        &height,
        &channels,
        STBI_rgb_alpha
    );

    stbi_set_flip_vertically_on_load(false);

    if (!image)
    {
        std::cerr
            << "Failed to load seaweed texture: "
            << path << std::endl;

        return false;
    }

    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGBA,
        width,
        height,
        0,
        GL_RGBA,
        GL_UNSIGNED_BYTE,
        image
    );

    glGenerateMipmap(GL_TEXTURE_2D);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MIN_FILTER,
        GL_LINEAR_MIPMAP_LINEAR
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MAG_FILTER,
        GL_LINEAR
    );

    stbi_image_free(image);

    std::cout
        << "Loaded seaweed texture: "
        << path << std::endl;

    return true;
}


// ==================================================
// Generate Seaweed
// ==================================================

void Seaweed::generateSeaweed()
{
    std::array<MeshData, SPECIES_COUNT> meshes;

    std::mt19937 rng(2026);

    std::uniform_real_distribution<float> xPosition(
        -42.0f, 42.0f
    );

    std::uniform_real_distribution<float> zPosition(
        -30.0f, 43.0f
    );

    std::uniform_real_distribution<float> angleDistribution(
        0.0f, 2.0f * PI
    );

    std::uniform_real_distribution<float> heightVariation(
        0.75f, 1.30f
    );

    std::uniform_real_distribution<float> widthVariation(
        0.75f, 1.25f
    );

    std::uniform_int_distribution<int> speciesDistribution(
        0, SPECIES_COUNT - 1
    );

    std::uniform_int_distribution<int> sideDistribution(0, 1);
    std::uniform_int_distribution<int> edgeChance(0, 99);

    const float baseHeights[SPECIES_COUNT] =
    {
        2.5f, 2.0f, 2.2f, 2.5f,
        2.4f, 2.6f, 2.3f, 2.1f,
        2.5f, 2.2f, 2.4f, 2.6f
    };

    const float baseWidths[SPECIES_COUNT] =
    {
        0.55f, 0.95f, 0.80f, 0.75f,
        0.85f, 0.70f, 0.60f, 1.00f,
        0.80f, 0.90f, 0.65f, 0.75f
    };

    // --------------------------------------------------
    // Create one organic cluster
    // --------------------------------------------------

    auto addSeaweedCluster =
        [&](float x,
            float z,
            float groundY,
            float depthFactor,
            bool isAbyss)
    {
        int species = speciesDistribution(rng);

        // Two textures for each of the six shape families.
        int shapeType = species % 6;

        float sizeScale = 1.0f;

        if (isAbyss)
        {
            sizeScale = glm::mix(
                ABYSS_NEAR_SIZE,
                ABYSS_DEEP_SIZE,
                depthFactor
            );
        }

        float height =
            baseHeights[species]
            * heightVariation(rng)
            * sizeScale;

        float radius =
            baseWidths[species]
            * widthVariation(rng)
            * sizeScale;

        float angle = angleDistribution(rng);
        float phase = angleDistribution(rng);

        glm::vec3 base(x, groundY, z);

        MeshData& mesh = meshes[species];

        switch (shapeType)
        {
            // 0 and 6: Thin branching cones.
            case 0:
            {
                addBranchingCone(
                    mesh,
                    base,
                    height,
                    radius,
                    angle,
                    rng
                );
                break;
            }

            // 1 and 7: Overlapping organic spheres.
            case 1:
            {
                addSphereCluster(
                    mesh,
                    base,
                    radius,
                    height,
                    phase,
                    rng
                );
                break;
            }

            // 2 and 8: Spiky organic balls.
            case 2:
            {
                addSpikySphere(
                    mesh,
                    base,
                    radius,
                    height,
                    phase,
                    rng
                );
                break;
            }

            // 3 and 9: Sea fingers and tubes.
            case 3:
            {
                addSeaFingers(
                    mesh,
                    base,
                    radius,
                    height,
                    angle,
                    rng
                );
                break;
            }

            // 4 and 10: Curved worm-like bodies.
            case 4:
            {
                addWorms(
                    mesh,
                    base,
                    radius,
                    height,
                    phase,
                    rng
                );
                break;
            }

            // 5 and 11: Branching coral.
            case 5:
            {
                addOrganicCoral(
                    mesh,
                    base,
                    radius,
                    height,
                    angle,
                    rng
                );
                break;
            }
        }
    };


    // --------------------------------------------------
    // 1. Normal terrain seaweed
    // --------------------------------------------------

    for (int cluster = 0;
         cluster < NORMAL_CLUSTER_COUNT;
         ++cluster)
    {
        float x = xPosition(rng);
        float z = zPosition(rng);

        float groundY =
            getSeaweedGroundHeight(x, z) + 0.025f;

        addSeaweedCluster(
            x,
            z,
            groundY,
            0.0f,
            false
        );
    }


    // --------------------------------------------------
    // 2. Seaweed throughout the abyss
    // --------------------------------------------------

    std::uniform_real_distribution<float> abyssZPosition(
        -445.0f, -38.0f
    );

    for (int cluster = 0;
         cluster < ABYSS_CLUSTER_COUNT;
         ++cluster)
    {
        float z = abyssZPosition(rng);

        float depthFactor =
            (-35.0f - z) / 415.0f;

        depthFactor = glm::clamp(
            depthFactor,
            0.0f,
            1.0f
        );

        float width = getAbyssWidth(depthFactor);

        float roughness = std::sin(PI * depthFactor);

        auto getWallX = [&](int side)
        {
            float sideSign =
                (side == 0) ? -1.0f : 1.0f;

            float noise = roughness * (
                1.25f * std::sin(z * 0.105f + side * 1.7f)
                + 0.55f * std::sin(z * 0.27f + side * 2.4f)
                + 0.30f * std::sin(z * 0.51f + side)
            );

            return sideSign * width + noise;
        };

        float leftWall = getWallX(0);
        float rightWall = getWallX(1);

        float margin = std::min(
            ABYSS_EDGE_MARGIN,
            width * 0.25f
        );

        float leftLimit = leftWall + margin;
        float rightLimit = rightWall - margin;

        if (leftLimit >= rightLimit)
            continue;

        float x = 0.0f;

        if (edgeChance(rng) < ABYSS_EDGE_PERCENT)
        {
            int side = sideDistribution(rng);

            float maxEdgeDistance = std::max(
                margin,
                std::min(
                    ABYSS_MAX_EDGE_DISTANCE,
                    width * 0.45f
                )
            );

            std::uniform_real_distribution<float> edgeDistance(
                margin,
                maxEdgeDistance
            );

            float distance = edgeDistance(rng);

            if (side == 0)
                x = leftWall + distance;
            else
                x = rightWall - distance;
        }
        else
        {
            std::uniform_real_distribution<float> floorX(
                leftLimit,
                rightLimit
            );

            x = floorX(rng);
        }

        x = glm::clamp(
            x,
            leftLimit,
            rightLimit
        );

        float groundY =
            getAbyssFloorHeight(x, z) + 0.025f;

        addSeaweedCluster(
            x,
            z,
            groundY,
            depthFactor,
            true
        );
    }


    // --------------------------------------------------
    // 3. Create one model for each texture/species
    // --------------------------------------------------

    for (int i = 0; i < SPECIES_COUNT; ++i)
    {
        if (meshes[i].positions.empty())
            continue;

        seaweedModels[i] =
            std::make_unique<TexturedModel>(
                std::move(meshes[i].positions),
                std::move(meshes[i].uvs),
                std::move(meshes[i].normals)
            );
    }

    std::cout
        << "Organic seaweed generation completed: "
        << NORMAL_CLUSTER_COUNT
        << " normal clusters + "
        << ABYSS_CLUSTER_COUNT
        << " abyss clusters, using "
        << SPECIES_COUNT
        << " texture variations and 6 organic shape families."
        << std::endl;
}


// ==================================================
// Draw Seaweed
// ==================================================

void Seaweed::draw(
    GLuint shaderProgram,
    const glm::mat4& view,
    const glm::mat4& projection,
    const glm::vec3& cameraPosition
)
{
    GLboolean previousCullMode =
        glIsEnabled(GL_CULL_FACE);

    glDisable(GL_CULL_FACE);

    glUseProgram(shaderProgram);

    glm::mat4 model = glm::mat4(1.0f);

    glUniformMatrix4fv(
        glGetUniformLocation(shaderProgram, "model"),
        1,
        GL_FALSE,
        &model[0][0]
    );

    glUniformMatrix4fv(
        glGetUniformLocation(shaderProgram, "view"),
        1,
        GL_FALSE,
        &view[0][0]
    );

    glUniformMatrix4fv(
        glGetUniformLocation(shaderProgram, "perspective"),
        1,
        GL_FALSE,
        &projection[0][0]
    );

    glUniform3fv(
        glGetUniformLocation(shaderProgram, "cameraPos"),
        1,
        &cameraPosition[0]
    );

    glUniform1i(
        glGetUniformLocation(shaderProgram, "tex"),
        0
    );

    glUniform1i(
        glGetUniformLocation(shaderProgram, "useObjectColor"),
        GL_FALSE
    );

    glUniform1i(
        glGetUniformLocation(shaderProgram, "useUnlitTexture"),
        GL_TRUE
    );

    glUniform1i(
        glGetUniformLocation(shaderProgram, "useCliffTint"),
        GL_FALSE
    );

    glUniform1i(
        glGetUniformLocation(shaderProgram, "useEmission"),
        GL_FALSE
    );

    glUniform1i(
        glGetUniformLocation(shaderProgram, "transparent"),
        GL_FALSE
    );

    glUniform1i(
        glGetUniformLocation(shaderProgram, "useAlphaCutout"),
        GL_TRUE
    );

    glUniform1f(
        glGetUniformLocation(shaderProgram, "alphaCutoff"),
        0.5f
    );

    glUniform1i(
        glGetUniformLocation(shaderProgram, "useSeaweedSway"),
        GL_TRUE
    );

    glUniform1f(
        glGetUniformLocation(shaderProgram, "seaweedTime"),
        static_cast<float>(glfwGetTime())
    );

    glActiveTexture(GL_TEXTURE0);

    for (int i = 0; i < SPECIES_COUNT; ++i)
    {
        if (!seaweedModels[i] || seaweedTextures[i] == 0)
            continue;

        glBindTexture(
            GL_TEXTURE_2D,
            seaweedTextures[i]
        );

        seaweedModels[i]->draw();
    }

    glBindTexture(GL_TEXTURE_2D, 0);

    if (previousCullMode)
        glEnable(GL_CULL_FACE);
    else
        glDisable(GL_CULL_FACE);

    glUniform1i(
        glGetUniformLocation(shaderProgram, "useAlphaCutout"),
        GL_FALSE
    );

    glUniform1i(
        glGetUniformLocation(shaderProgram, "useSeaweedSway"),
        GL_FALSE
    );
}

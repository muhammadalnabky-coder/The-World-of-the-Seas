
#include "Rocks.h"

#include <vector>
#include <cmath>
#include <utility>
#include <iostream>
#include <memory>
#include <random>
#include <algorithm>

#include <stb_image.h>

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "Terrain.h"


static constexpr float PI = 3.14159265f;


// Same terrain height formula used by Terrain.cpp
static float getRockGroundHeight(float x, float z)
{
    return
        0.8f * std::sin(0.12f * x) *
        std::cos(0.12f * z)
        +
        0.3f * std::sin(0.25f * z);
}

static float getAbyssRockGroundHeight(float x, float z)
{
    return getAbyssFloorHeight(x, z);
}

static bool isInsideMarineLab(float x, float z, float pad)
{
    auto inRect = [&](float minX, float maxX, float minZ, float maxZ)
    {
        return x >= minX - pad && x <= maxX + pad &&
               z >= minZ - pad && z <= maxZ + pad;
    };

    if (inRect( -8.0f,   8.0f,  -7.0f,   7.0f)) return true; // ControlRoom
    if (inRect( 21.0f,  35.0f,  -7.0f,   7.0f)) return true; // BioDomeBase
    if (inRect( -9.0f,   9.0f, -36.0f, -20.0f)) return true; // SubBay
    if (inRect(-36.0f, -20.0f,  -8.0f,  20.0f)) return true; // LaunchPlatform + deck
    if (inRect(  8.0f,  21.0f,  -3.0f,   3.0f)) return true; // Corridor right
    if (inRect(-20.0f,  -8.0f,  -3.0f,   3.0f)) return true; // Corridor left
    if (inRect( -3.0f,   3.0f, -20.0f,  -7.0f)) return true; // Corridor back

    return false;
}


// Load rock texture
bool Rocks::loadRockTexture(const char* path)
{
    int width = 0;
    int height = 0;
    int channels = 0;

    stbi_set_flip_vertically_on_load(true);

    unsigned char* data = stbi_load(
        path,
        &width,
        &height,
        &channels,
        STBI_rgb_alpha
    );

    stbi_set_flip_vertically_on_load(false);

    if (!data)
    {
        std::cerr
            << "Failed to load rock texture: "
            << path << "\n"
            << "Reason: "
            << stbi_failure_reason() << "\n";

        return false;
    }

    glGenTextures(1, &rockTexture);
    glBindTexture(GL_TEXTURE_2D, rockTexture);

    GLint previousAlignment = 4;
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &previousAlignment);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGBA,
        width,
        height,
        0,
        GL_RGBA,
        GL_UNSIGNED_BYTE,
        data
    );

    glGenerateMipmap(GL_TEXTURE_2D);

    glPixelStorei(GL_UNPACK_ALIGNMENT, previousAlignment);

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

    stbi_image_free(data);
    glBindTexture(GL_TEXTURE_2D, 0);

    std::cout
        << "Rock texture loaded successfully: "
        << path << "\n";

    return true;
}


// Generate rocks
void Rocks::generateRocks()
{
    std::vector<glm::vec3> positions;
    std::vector<glm::vec2> uvs;
    std::vector<glm::vec3> normals;


    // Add triangle with outward-facing flat normal.
    auto addTriangle = [&](
        glm::vec3 a,
        glm::vec3 b,
        glm::vec3 c,
        const glm::vec3& center)
    {
        glm::vec3 normal = glm::cross(b - a, c - a);

        if (glm::length(normal) < 0.0001f)
            return;

        normal = glm::normalize(normal);

        glm::vec3 triangleCenter = (a + b + c) / 3.0f;

        // Ensure the normal points outward.
        if (glm::dot(normal, triangleCenter - center) < 0.0f)
        {
            std::swap(b, c);
            normal = -normal;
        }

        // Texture projection based on face direction.
        glm::vec2 uvA, uvB, uvC;

        if (std::abs(normal.y) >= std::abs(normal.x) &&
            std::abs(normal.y) >= std::abs(normal.z))
        {
            uvA = glm::vec2(a.x, a.z) * 0.5f;
            uvB = glm::vec2(b.x, b.z) * 0.5f;
            uvC = glm::vec2(c.x, c.z) * 0.5f;
        }
        else if (std::abs(normal.x) >= std::abs(normal.z))
        {
            uvA = glm::vec2(a.z, a.y) * 0.5f;
            uvB = glm::vec2(b.z, b.y) * 0.5f;
            uvC = glm::vec2(c.z, c.y) * 0.5f;
        }
        else
        {
            uvA = glm::vec2(a.x, a.y) * 0.5f;
            uvB = glm::vec2(b.x, b.y) * 0.5f;
            uvC = glm::vec2(c.x, c.y) * 0.5f;
        }

        positions.push_back(a);
        positions.push_back(b);
        positions.push_back(c);

        uvs.push_back(uvA);
        uvs.push_back(uvB);
        uvs.push_back(uvC);

        normals.push_back(normal);
        normals.push_back(normal);
        normals.push_back(normal);
    };


    // --------------------------------------------------
    // Create one irregular, independently rotated rock.
    // --------------------------------------------------

    auto addRock = [&](
        float cx,
        float cz,
        float baseY,
        float radius,
        float height,
        const glm::vec3& scale,
        const glm::vec3& rotation,
        float seed)
    {
        const int SEGMENTS = 9;

        // Pivot is near the middle of the rock.
        glm::vec3 pivot(
            cx,
            baseY + height * 0.5f,
            cz
        );

        // Apply scale and rotations before translation.
        glm::mat4 transform(1.0f);

        transform = glm::translate(transform, pivot);

        transform = glm::rotate(
            transform,
            rotation.z,
            glm::vec3(0.0f, 0.0f, 1.0f)
        );

        transform = glm::rotate(
            transform,
            rotation.x,
            glm::vec3(1.0f, 0.0f, 0.0f)
        );

        transform = glm::rotate(
            transform,
            rotation.y,
            glm::vec3(0.0f, 1.0f, 0.0f)
        );

        transform = glm::scale(transform, scale);


        // Transform a local point into world coordinates.
        auto transformPoint = [&](const glm::vec3& p)
        {
            return glm::vec3(
                transform * glm::vec4(p, 1.0f)
            );
        };


        glm::vec3 transformedCenter = pivot;

        glm::vec3 bottomCenter = transformPoint(
            glm::vec3(0.0f, -height * 0.5f, 0.0f)
        );

        glm::vec3 topCenter = transformPoint(
            glm::vec3(
                radius * 0.10f * std::sin(seed),
                height * 0.5f,
                radius * 0.10f * std::cos(seed)
            )
        );


        // Three irregular rings create a less uniform shape.
        std::vector<glm::vec3> lowerRing;
        std::vector<glm::vec3> middleRing;
        std::vector<glm::vec3> upperRing;

        for (int i = 0; i < SEGMENTS; i++)
        {
            float angle = 2.0f * PI * i / SEGMENTS;

            float variation =
                1.0f
                + 0.18f * std::sin(i * 2.3f + seed)
                + 0.08f * std::cos(i * 3.7f + seed * 0.7f);

            float lowerRadius =
                radius * 0.88f * variation;

            float middleRadius =
                radius *
                (
                    0.72f
                    + 0.15f * std::sin(i * 1.9f + seed + 1.0f)
                );

            float upperRadius =
                radius *
                (
                    0.48f
                    + 0.17f * std::cos(i * 2.4f + seed + 2.0f)
                );

            // Each ring has a slightly different center.
            float lowerOffsetX =
                radius * 0.04f * std::sin(seed);

            float middleOffsetX =
                radius * 0.13f * std::sin(seed * 1.3f);

            float upperOffsetX =
                radius * 0.18f * std::cos(seed);

            float middleOffsetZ =
                radius * 0.10f * std::cos(seed * 1.7f);

            float upperOffsetZ =
                radius * 0.15f * std::sin(seed * 0.8f);


            glm::vec3 lowerPoint(
                lowerOffsetX + std::cos(angle) * lowerRadius,
                -height * 0.34f
                    + height * 0.06f * std::sin(i * 2.0f + seed),
                std::sin(angle) * lowerRadius
            );

            glm::vec3 middlePoint(
                middleOffsetX + std::cos(angle) * middleRadius,
                height * 0.02f
                    + height * 0.09f * std::sin(i * 1.6f + seed),
                middleOffsetZ + std::sin(angle) * middleRadius
            );

            glm::vec3 upperPoint(
                upperOffsetX + std::cos(angle) * upperRadius,
                height * 0.34f
                    + height * 0.07f * std::cos(i * 2.1f + seed),
                upperOffsetZ + std::sin(angle) * upperRadius
            );

            lowerRing.push_back(transformPoint(lowerPoint));
            middleRing.push_back(transformPoint(middlePoint));
            upperRing.push_back(transformPoint(upperPoint));
        }


        // Connect all rings.
        for (int i = 0; i < SEGMENTS; i++)
        {
            int next = (i + 1) % SEGMENTS;

            // Bottom.
            addTriangle(
                bottomCenter,
                lowerRing[next],
                lowerRing[i],
                transformedCenter
            );

            // Lower to middle.
            addTriangle(
                lowerRing[i],
                lowerRing[next],
                middleRing[i],
                transformedCenter
            );

            addTriangle(
                lowerRing[next],
                middleRing[next],
                middleRing[i],
                transformedCenter
            );

            // Middle to upper.
            addTriangle(
                middleRing[i],
                middleRing[next],
                upperRing[i],
                transformedCenter
            );

            addTriangle(
                middleRing[next],
                upperRing[next],
                upperRing[i],
                transformedCenter
            );

            addTriangle(
                upperRing[i],
                upperRing[next],
                topCenter,
                transformedCenter
            );
        }
    };


    // --------------------------------------------------
    // Random generators.
    // --------------------------------------------------

    std::mt19937 rng(2026);

    std::uniform_real_distribution<float> xDist(-190.0f, 190.0f);
    std::uniform_real_distribution<float> zDist(-32.0f, 170.0f);

    std::uniform_real_distribution<float> radiusDist(0.75f, 2.0f);
    std::uniform_real_distribution<float> heightFactorDist(0.65f, 1.45f);

    std::uniform_real_distribution<float> scaleDist(0.75f, 1.35f);
    std::uniform_real_distribution<float> angleDist(-0.75f, 0.75f);
    std::uniform_real_distribution<float> yawDist(0.0f, 2.0f * PI);

    std::uniform_real_distribution<float> seedDist(0.0f, 500.0f);
    std::uniform_real_distribution<float> offsetDist(-2.0f, 2.0f);

    std::uniform_int_distribution<int> clusterSizeDist(2, 90);
    std::uniform_int_distribution<int> stackChanceDist(10, 99);


    // --------------------------------------------------
    // Create a rock with random dimensions and rotation.
    // Returns its approximate height.
    // --------------------------------------------------

    auto createClusterRock = [&](
        float x,
        float z,
        float baseY,
        float radius,
        float seed)
    {
        if (isInsideMarineLab(x, z, radius * 1.4f + 1.5f))
            return 0.0f;

        float height = radius * heightFactorDist(rng);

        // Independent dimensions: flat, tall, wide, etc.
        glm::vec3 scale(
            scaleDist(rng),
            scaleDist(rng),
            scaleDist(rng)
        );

        // Randomly tilt the rock around X and Z.
        // Y rotation changes its horizontal orientation.
        glm::vec3 rotation(
            angleDist(rng),
            yawDist(rng),
            angleDist(rng)
        );

        addRock(
            x,
            z,
            baseY,
            radius,
            height,
            scale,
            rotation,
            seed
        );

        return height * scale.y;
    };


    // --------------------------------------------------
    // Place separate clusters with space between clusters.
    // Rocks inside each cluster are allowed to overlap.
    // --------------------------------------------------

    struct ClusterPosition
    {
        float x;
        float z;
    };

    std::vector<ClusterPosition> placedClusters;

    const int CLUSTER_COUNT = 240;
    const int MAX_ATTEMPTS = 600;

    for (int clusterIndex = 0;
         clusterIndex < CLUSTER_COUNT;
         clusterIndex++)
    {
        float clusterX = 0.0f;
        float clusterZ = 0.0f;

        bool clusterPlaced = false;

        // Keep different clusters from becoming one huge pile.
        for (int attempt = 0; attempt < MAX_ATTEMPTS; attempt++)
        {
            float x = xDist(rng);
            float z = zDist(rng);

            if (isInsideMarineLab(x, z, 3.2f))
                continue;

            bool tooClose = false;

            for (const auto& existing : placedClusters)
            {
                float dx = x - existing.x;
                float dz = z - existing.z;

                if (std::sqrt(dx * dx + dz * dz) < 4.8f)
                {
                    tooClose = true;
                    break;
                }
            }

            if (!tooClose)
            {
                clusterX = x;
                clusterZ = z;
                clusterPlaced = true;
                break;
            }
        }

        if (!clusterPlaced)
            continue;

        placedClusters.push_back({ clusterX, clusterZ });


        float groundY =
            getRockGroundHeight(clusterX, clusterZ) - 0.12f;

        // Main rock of the cluster.
        float mainRadius = radiusDist(rng);

        float mainHeight = createClusterRock(
            clusterX,
            clusterZ,
            groundY,
            mainRadius,
            seedDist(rng)
        );


        // Add two or three nearby rocks.
        int clusterSize = clusterSizeDist(rng);

        for (int i = 1; i < clusterSize; i++)
        {
            float angle = yawDist(rng);

            // Nearby rocks deliberately overlap the main rock.
            float distance = mainRadius * 0.65f
                + offsetDist(rng) * 0.25f;

            float x =
                clusterX + std::cos(angle) * distance;

            float z =
                clusterZ + std::sin(angle) * distance;

            float radius = radiusDist(rng) * 0.72f;

            float localGround =
                getRockGroundHeight(x, z) - 0.12f;

            float baseY = localGround;

            // Some side rocks are partially embedded
            // into the main rock to create natural overlap.
            if (i == 1)
            {
                baseY += mainHeight * 0.08f;
            }

            createClusterRock(
                x,
                z,
                baseY,
                radius,
                seedDist(rng)
            );
        }


        // --------------------------------------------------
        // Sometimes build a vertical stack:
        // two or three rocks on top of each other.
        // --------------------------------------------------

        if (stackChanceDist(rng) < 55)
        {
            float stackX = clusterX + offsetDist(rng) * 0.35f;
            float stackZ = clusterZ + offsetDist(rng) * 0.35f;

            float stackBaseY =
                groundY + mainHeight * 0.58f;

            float stackRadius = mainRadius * 0.68f;

            float secondHeight = createClusterRock(
                stackX,
                stackZ,
                stackBaseY,
                stackRadius,
                seedDist(rng)
            );

            // Occasionally add a third rock on the stack.
            if (stackChanceDist(rng) < 45)
            {
                float thirdX = stackX + offsetDist(rng) * 0.25f;
                float thirdZ = stackZ + offsetDist(rng) * 0.25f;

                float thirdBaseY =
                    stackBaseY + secondHeight * 0.58f;

                createClusterRock(
                    thirdX,
                    thirdZ,
                    thirdBaseY,
                    stackRadius * 0.62f,
                    seedDist(rng)
                );
            }
        }
    }


    // --------------------------------------------------
    // Generate rocks inside the abyss.
    // Existing normal-terrain rocks remain unchanged.
    // --------------------------------------------------

    std::uniform_real_distribution<float> abyssZDist(
        -445.0f, -38.0f
    );

    std::uniform_real_distribution<float> abyssSideDist(
        -1.0f, 1.0f
    );

    const int ABYSS_CLUSTER_COUNT = 100;

    for (int i = 0; i < ABYSS_CLUSTER_COUNT; i++)
    {
        // Choose a random depth along the abyss.
        float z = abyssZDist(rng);

        // Convert Z position into the abyss progress value.
        float t = (-35.0f - z) / (-35.0f + 450.0f);

        t = glm::clamp(t, 0.0f, 1.0f);

        // Calculate the approximate abyss width.
        float width = getAbyssWidth(t);

        // Keep enough space for the rock near the walls.
        float safeWidth = width - 1.2f;

        if (safeWidth <= 0.35f)
            continue;

        // Choose a random horizontal position.
        //float x = abyssSideDist(rng) * safeWidth;

        float side = (stackChanceDist(rng) < 50) ? -1.0f : 1.0f;

        float edgeDistance = std::uniform_real_distribution<float>(
            0.5f, 3.5f
        )(rng);

        float x = side * (width - edgeDistance);

        // Match the exact irregular boundaries of Cliff.cpp.
        float roughness = std::sin(PI * t);

        auto getAbyssWallX = [&](int side)
        {
            float sideSign = (side == 0) ? -1.0f : 1.0f;

            float noise = roughness * (
                1.25f * std::sin(z * 0.105f + side * 1.7f)
                + 0.55f * std::sin(z * 0.27f + side * 2.4f)
                + 0.30f * std::sin(z * 0.51f + side)
            );

            return sideSign * width + noise;
        };

        float leftBoundary = getAbyssWallX(0) + 1.0f;
        float rightBoundary = getAbyssWallX(1) - 1.0f;

        if (leftBoundary >= rightBoundary)
            continue;

        x = glm::clamp(x, leftBoundary, rightBoundary);

        // Get the actual floor height at this position.
        float groundY =
            getAbyssRockGroundHeight(x, z) - 0.12f;

        // Use smaller rocks deeper in the abyss.
        float depthFactor = t;

        float radius = radiusDist(rng);

        radius *= glm::mix(1.50f, 7.85f, depthFactor);

        // Main rock.
        float mainHeight = createClusterRock(
            x,
            z,
            groundY,
            radius,
            seedDist(rng)
        );

        // --------------------------------------------------
        // Add rocks attached to the left and right abyss walls.
        // Some parts of the rocks will intersect the walls.
        // --------------------------------------------------

        if (width > 3.0f && stackChanceDist(rng) < 70)
        {
            // Make rocks slightly smaller deeper in the abyss.
            float edgeRadius = radiusDist(rng)
                * glm::mix(1.15f, 0.75f, depthFactor);

            // Actual irregular wall positions.
            float leftWall = getAbyssWallX(0);
            float rightWall = getAbyssWallX(1);

            // Move rock centers slightly inside the abyss.
            // This makes them look embedded in the walls.
            float leftRockX = leftWall + edgeRadius * 0.60f;
            float rightRockX = rightWall - edgeRadius * 0.60f;

            float edgeGroundY = getAbyssRockGroundHeight(x, z) - 0.12f;

            // Left wall rock.
            createClusterRock(
                leftRockX,
                z,
                edgeGroundY,
                edgeRadius,
                seedDist(rng)
            );

            // Sometimes add a rock on the right wall too.
            if (stackChanceDist(rng) < 65)
            {
                createClusterRock(
                    rightRockX,
                    z,
                    edgeGroundY,
                    edgeRadius * 0.85f,
                    seedDist(rng)
                );
            }
        }
        // Add nearby smaller rocks when the abyss is wide enough.
        if (width > 5.0f)
        {
            int sideRockCount = clusterSizeDist(rng) - 1;

            for (int j = 0; j < sideRockCount; j++)
            {
                float angle = yawDist(rng);

                float distance = radius * 0.85f;

                float sideX =
                    x + std::cos(angle) * distance;

                float sideZ =
                    z + std::sin(angle) * distance;

                // Recalculate the local width at the side rock depth.
                float sideT =
                    (-35.0f - sideZ) / 415.0f;

                sideT = glm::clamp(sideT, 0.0f, 1.0f);

                float sideWidth = getAbyssWidth(sideT);

                float sideSafeWidth = sideWidth - 1.0f;

                if (sideSafeWidth <= 0.25f)
                    continue;

                sideX = glm::clamp(
                    sideX,
                    -sideSafeWidth,
                    sideSafeWidth
                );

                float sideGround =
                    getAbyssRockGroundHeight(sideX, sideZ) - 0.12f;

                float sideRadius = radiusDist(rng) * 0.55f;

                createClusterRock(
                    sideX,
                    sideZ,
                    sideGround,
                    sideRadius,
                    seedDist(rng)
                );
            }
        }

        // Occasionally place a smaller rock on top of the main rock.
        if (stackChanceDist(rng) < 30)
        {
            float stackRadius = radius * 0.55f;

            float stackBaseY =
                groundY + mainHeight * 0.58f;

            createClusterRock(
                x + offsetDist(rng) * 0.15f,
                z + offsetDist(rng) * 0.15f,
                stackBaseY,
                stackRadius,
                seedDist(rng)
            );
        }
    }



    // Create one combined mesh for all rocks.
    rockModel = std::make_unique<TexturedModel>(
        std::move(positions),
        std::move(uvs),
        std::move(normals)
    );
}


// Constructor
Rocks::Rocks()
{
    generateRocks();
    loadRockTexture("Textures/rock.png");
}


// Destructor
Rocks::~Rocks()
{
    if (rockTexture != 0)
    {
        glDeleteTextures(1, &rockTexture);
        rockTexture = 0;
    }
}


// Draw all rocks
void Rocks::draw(
    GLuint shaderProgram,
    const glm::mat4& view,
    const glm::mat4& projection,
    const glm::vec3& cameraPosition
)
{
    if (!rockModel || shaderProgram == 0)
        return;

    glUseProgram(shaderProgram);

    glm::mat4 model = glm::mat4(1.0f);

    GLint modelLoc =
        glGetUniformLocation(shaderProgram, "model");

    GLint viewLoc =
        glGetUniformLocation(shaderProgram, "view");

    GLint projectionLoc =
        glGetUniformLocation(shaderProgram, "perspective");

    GLint cameraLoc =
        glGetUniformLocation(shaderProgram, "cameraPos");

    GLint textureLoc =
        glGetUniformLocation(shaderProgram, "tex");

    GLint useColorLoc =
        glGetUniformLocation(shaderProgram, "useObjectColor");

    GLint useTextureLoc =
        glGetUniformLocation(shaderProgram, "useUnlitTexture");


    glUniformMatrix4fv(
        modelLoc,
        1,
        GL_FALSE,
        glm::value_ptr(model)
    );

    glUniformMatrix4fv(
        viewLoc,
        1,
        GL_FALSE,
        glm::value_ptr(view)
    );

    glUniformMatrix4fv(
        projectionLoc,
        1,
        GL_FALSE,
        glm::value_ptr(projection)
    );

    glUniform3fv(
        cameraLoc,
        1,
        glm::value_ptr(cameraPosition)
    );


    if (rockTexture != 0)
    {
        glUniform1i(useColorLoc, GL_FALSE);
        glUniform1i(useTextureLoc, GL_TRUE);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, rockTexture);

        glUniform1i(textureLoc, 0);
    }
    else
    {
        glUniform1i(useColorLoc, GL_TRUE);
        glUniform1i(useTextureLoc, GL_FALSE);

        GLint colorLoc =
            glGetUniformLocation(shaderProgram, "objectColor");

        glUniform4f(
            colorLoc,
            0.20f,
            0.27f,
            0.32f,
            1.0f
        );
    }

    rockModel->draw();

    glBindTexture(GL_TEXTURE_2D, 0);
}


#include "Seaweed.h"

#include <stb_image.h>
#include <GLFW/glfw3.h>

#include <glm/gtc/matrix_transform.hpp>

#include <cmath>
#include <iostream>
#include <random>
#include <vector>

namespace
{
    constexpr float PI = 3.14159265359f;

    // ارتفاع سطح الرمل، مطابق لمعادلة Terrain.
    float getSeaweedGroundHeight(float x, float z)
    {
        return
            0.8f * std::sin(0.12f * x) * std::cos(0.12f * z)
            + 0.3f * std::sin(0.25f * z);
    }

    struct MeshData
    {
        std::vector<glm::vec3> positions;
        std::vector<glm::vec2> uvs;
        std::vector<glm::vec3> normals;
    };

    // إنشاء ورقة عشبية على شكل مستطيل مائل.
    void addLeaf(
        MeshData& mesh,
        const glm::vec3& base,
        float width,
        float height,
        float angle,
        float lean
    )
    {
        glm::vec3 widthDirection(
            std::cos(angle),
            0.0f,
            std::sin(angle)
        );

        glm::vec3 leanDirection(
            std::sin(angle),
            0.0f,
            -std::cos(angle)
        );

        glm::vec3 bottomLeft =
            base - widthDirection * (width * 0.5f);

        glm::vec3 bottomRight =
            base + widthDirection * (width * 0.5f);

        glm::vec3 topCenter =
            base
            + glm::vec3(0.0f, height, 0.0f)
            + leanDirection * lean;

        glm::vec3 topLeft =
            topCenter - widthDirection * (width * 0.5f);

        glm::vec3 topRight =
            topCenter + widthDirection * (width * 0.5f);

        glm::vec3 normal = glm::normalize(
            glm::cross(
                bottomRight - bottomLeft,
                topLeft - bottomLeft
            )
        );

        // المثلث الأول.
        glm::vec3 triangle1[] = {
            bottomLeft,
            bottomRight,
            topLeft
        };

        // المثلث الثاني.
        glm::vec3 triangle2[] = {
            bottomRight,
            topRight,
            topLeft
        };

        const glm::vec2 uvTriangle1[] = {
            {0.0f, 0.0f},
            {1.0f, 0.0f},
            {0.0f, 1.0f}
        };

        const glm::vec2 uvTriangle2[] = {
            {1.0f, 0.0f},
            {1.0f, 1.0f},
            {0.0f, 1.0f}
        };

        for (int i = 0; i < 3; ++i)
        {
            mesh.positions.push_back(triangle1[i]);
            mesh.uvs.push_back(uvTriangle1[i]);
            mesh.normals.push_back(normal);
        }

        for (int i = 0; i < 3; ++i)
        {
            mesh.positions.push_back(triangle2[i]);
            mesh.uvs.push_back(uvTriangle2[i]);
            mesh.normals.push_back(normal);
        }
    }
}

// --------------------------------------------------
// Constructor
// --------------------------------------------------

Seaweed::Seaweed()
{
    loadTexture(
        "Textures/Seaweed/sea_lettuce.png",
        seaweedTextures[0]
    );
// sea_lettuce.png  kelp.png  seaweed4.png branching_algae.png 
    loadTexture(
        "Textures/Seaweed/kelp.png",
        seaweedTextures[1]
    );

    loadTexture(
        "Textures/Seaweed/seaweed4.png",
        seaweedTextures[2]
    );

    loadTexture(
        "Textures/Seaweed/branching_algae.png",
        seaweedTextures[3]
    );

    generateSeaweed();
}

// --------------------------------------------------
// Destructor
// --------------------------------------------------

Seaweed::~Seaweed()
{
    for (GLuint texture : seaweedTextures)
    {
        if (texture != 0)
        {
            glDeleteTextures(1, &texture);
        }
    }
}

// --------------------------------------------------
// Load Texture
// --------------------------------------------------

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

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_S,
        GL_CLAMP_TO_EDGE
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_T,
        GL_CLAMP_TO_EDGE
    );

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

// --------------------------------------------------
// Generate Seaweed
// --------------------------------------------------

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

    std::uniform_real_distribution<float> leanVariation(
        0.05f, 0.35f
    );

    std::uniform_int_distribution<int> leafCountDistribution(
        3, 5
    );

    std::uniform_int_distribution<int> speciesDistribution(
        0, SPECIES_COUNT - 1
    );

    constexpr int CLUSTER_COUNT = 85;

    for (int cluster = 0; cluster < CLUSTER_COUNT; ++cluster)
    {
        float x = xPosition(rng);
        float z = zPosition(rng);

        float groundY =
            getSeaweedGroundHeight(x, z) + 0.025f;

        int species = speciesDistribution(rng);

        int leafCount = leafCountDistribution(rng);

        float baseHeight = 0.0f;
        float baseWidth = 0.0f;

        switch (species)
        {
        case 0:
            // Kelp: أوراق طويلة ورفيعة.
            baseHeight = 2.5f;
            baseWidth = 0.65f;
            break;

        case 1:
            // Sea lettuce: أوراق عريضة.
            baseHeight = 1.45f;
            baseWidth = 1.15f;
            break;

        case 2:
            // Branching algae: أعشاب متفرعة.
            baseHeight = 1.9f;
            baseWidth = 0.85f;
            break;

        case 3:
            // النوع الرابع: أعشاب أطول وأكثر امتداداً.
            baseHeight = 2.9f;
            baseWidth = 0.85f;
            break;
        }

        for (int leaf = 0; leaf < leafCount; ++leaf)
        {
            float angle = angleDistribution(rng);

            float height =
                baseHeight * heightVariation(rng);

            float width =
                baseWidth * widthVariation(rng);

            float lean =
                leanVariation(rng) * height;

            glm::vec3 base(x, groundY, z);

            addLeaf(
                meshes[species],
                base,
                width,
                height,
                angle,
                lean
            );
        }
    }

    // إنشاء نموذج مستقل لكل نوع.
    for (int i = 0; i < SPECIES_COUNT; ++i)
    {
        if (meshes[i].positions.empty())
            continue;

        seaweedModels[i] =
            std::make_unique<TexturedModel>(
                meshes[i].positions,
                meshes[i].uvs,
                meshes[i].normals
            );
    }
}

// --------------------------------------------------
// Draw Seaweed
// --------------------------------------------------

void Seaweed::draw(
    GLuint shaderProgram,
    const glm::mat4& view,
    const glm::mat4& projection,
    const glm::vec3& cameraPosition
)
{
    GLint previousCullMode =
        glIsEnabled(GL_CULL_FACE);

    // عرض الأوراق من الجهتين.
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

    // عرض ألوان الخامة دون تأثير الإضاءة.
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

    // قص أجزاء الصورة الشفافة.
    glUniform1i(
        glGetUniformLocation(shaderProgram, "useAlphaCutout"),
        GL_TRUE
    );

    glUniform1f(
        glGetUniformLocation(shaderProgram, "alphaCutoff"),
        0.5f
    );

    // تفعيل حركة التيار البحري.
    GLint swayLocation =
        glGetUniformLocation(shaderProgram, "useSeaweedSway");

    GLint timeLocation =
        glGetUniformLocation(shaderProgram, "seaweedTime");

    std::cout << "Sway location: " << swayLocation
            << " | Time location: " << timeLocation
            << std::endl;

    glUniform1i(swayLocation, GL_TRUE);

    glUniform1f(
        timeLocation,
        static_cast<float>(glfwGetTime())
    );
    glUniform1f(
        glGetUniformLocation(shaderProgram, "seaweedTime"),
        static_cast<float>(glfwGetTime())
    );

    glActiveTexture(GL_TEXTURE0);

    // رسم الأنواع الأربعة.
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

    // إعادة حالة Face Culling.
    if (previousCullMode)
        glEnable(GL_CULL_FACE);
    else
        glDisable(GL_CULL_FACE);

    // إعادة خصائص Shader حتى لا تؤثر على الأجسام الأخرى.
    glUniform1i(
        glGetUniformLocation(shaderProgram, "useAlphaCutout"),
        GL_FALSE
    );

    glUniform1i(
        glGetUniformLocation(shaderProgram, "useSeaweedSway"),
        GL_FALSE
    );
}

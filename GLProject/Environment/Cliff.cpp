
#include "Cliff.h"

#include <stb_image.h>
#include <glm/gtc/type_ptr.hpp>

#include <vector>
#include <cmath>
#include <iostream>

// ارتفاع الأرض، مطابق لمعادلة Terrain.cpp
static float getCliffGroundHeight(float x, float z)
{
    return 0.8f * std::sin(0.12f * x) * std::cos(0.12f * z)
         + 0.3f * std::sin(0.25f * z);
}

// =====================================================
// Constructor
// =====================================================
Cliff::Cliff()
{
    generateCliff();
    generateSecondCliff();

    if (!loadRockTexture("Textures/rock.jpg"))
    {
        std::cerr << "Failed to load cliff rock texture!"
                  << std::endl;
    }
    else
    {
        std::cout << "Cliff rock texture loaded successfully."
                  << std::endl;
    }
}

// =====================================================
// Destructor
// =====================================================
Cliff::~Cliff()
{
    if (cliffTexture != 0)
        glDeleteTextures(1, &cliffTexture);
}

// =====================================================
// الواجهة العميقة الثانية
// =====================================================
void Cliff::generateSecondCliff()
{
    std::vector<glm::vec3> positions;
    std::vector<glm::vec2> uvs;
    std::vector<glm::vec3> normals;

    const int columns = 100;
    const int rows = 16;

    const float startX = -50.0f;
    const float endX = 50.0f;

    const float cliffZ = -63.0f;
    const float bottomY = -32.0f;

    for (int x = 0; x < columns; x++)
    {
        for (int y = 0; y < rows; y++)
        {
            float u0 = (float)x / columns;
            float u1 = (float)(x + 1) / columns;

            float v0 = (float)y / rows;
            float v1 = (float)(y + 1) / rows;

            auto vertex = [&](float u, float v)
            {
                float worldX = startX + (endX - startX) * u;

                float topY =
                    getCliffGroundHeight(worldX, cliffZ)
                    - 1.0f
                    + 0.25f * std::sin(worldX * 0.4f)
                    + 0.12f * std::sin(worldX * 0.9f);

                float worldY = topY + (bottomY - topY) * v;

                float worldZ =
                    cliffZ
                    + 0.15f * std::sin(worldX * 0.3f + v * 3.0f);

                return glm::vec3(worldX, worldY, worldZ);
            };

            glm::vec3 bl = vertex(u0, v1);
            glm::vec3 br = vertex(u1, v1);
            glm::vec3 tl = vertex(u0, v0);
            glm::vec3 tr = vertex(u1, v0);

            glm::vec3 normal(0.0f, 0.0f, 1.0f);

            auto add = [&](glm::vec3 p, glm::vec2 uv)
            {
                positions.push_back(p);
                uvs.push_back(uv);
                normals.push_back(normal);
            };

            add(bl, glm::vec2(u0 * 5.0f, v1 * 3.0f));
            add(br, glm::vec2(u1 * 5.0f, v1 * 3.0f));
            add(tl, glm::vec2(u0 * 5.0f, v0 * 3.0f));

            add(br, glm::vec2(u1 * 5.0f, v1 * 3.0f));
            add(tr, glm::vec2(u1 * 5.0f, v0 * 3.0f));
            add(tl, glm::vec2(u0 * 5.0f, v0 * 3.0f));
        }
    }

    secondCliffModel = std::make_unique<TexturedModel>(
        positions, uvs, normals
    );
}

// =====================================================
// الواجهة الأمامية الأصلية
// =====================================================
void Cliff::generateCliff()
{
    std::vector<glm::vec3> positions;
    std::vector<glm::vec2> uvs;
    std::vector<glm::vec3> normals;

    const int columns = 100;
    const int rows = 12;

    const float startX = -50.0f;
    const float endX = 50.0f;

    const float cliffZ = -35.0f;
    const float cliffDepth = -0.2f;
    const float bottomY = -20.0f;

    auto getVertex = [&](int column, int row)
    {
        float u = static_cast<float>(column) / columns;
        float v = static_cast<float>(row) / rows;

        float x = startX + (endX - startX) * u;

        float topY = getCliffGroundHeight(x, cliffZ)- 0.15f;

        float y = topY + (bottomY - topY) * v;

        float z =
            cliffZ
            - cliffDepth
            + 0.12f * std::sin(x * 0.35f) * v
            + 0.06f * std::sin(x * 0.7f + v * 4.0f) * v;

        return glm::vec3(x, y, z);
    };

    auto addVertex = [&](const glm::vec3& position,
                         const glm::vec2& uv)
    {
        positions.push_back(position);
        uvs.push_back(uv);

        // اتجاه الواجهة الأمامية الأصلي
        normals.push_back(glm::vec3(0.0f, 0.0f, 1.0f));
    };

    for (int x = 0; x < columns; x++)
    {
        for (int y = 0; y < rows; y++)
        {
            glm::vec3 bottomLeft  = getVertex(x, y + 1);
            glm::vec3 bottomRight = getVertex(x + 1, y + 1);
            glm::vec3 topLeft     = getVertex(x, y);
            glm::vec3 topRight    = getVertex(x + 1, y);

            float u0 = static_cast<float>(x) / columns;
            float u1 = static_cast<float>(x + 1) / columns;

            float v0 = static_cast<float>(y) / rows;
            float v1 = static_cast<float>(y + 1) / rows;

            // المثلث الأول الأصلي دون عكس
            addVertex(bottomLeft,
                      glm::vec2(u0 * 5.0f, v1 * 3.0f));

            addVertex(bottomRight,
                      glm::vec2(u1 * 5.0f, v1 * 3.0f));

            addVertex(topLeft,
                      glm::vec2(u0 * 5.0f, v0 * 3.0f));

            // المثلث الثاني الأصلي دون عكس
            addVertex(bottomRight,
                      glm::vec2(u1 * 5.0f, v1 * 3.0f));

            addVertex(topRight,
                      glm::vec2(u1 * 5.0f, v0 * 3.0f));

            addVertex(topLeft,
                      glm::vec2(u0 * 5.0f, v0 * 3.0f));
        }
    }

    cliffModel = std::make_unique<TexturedModel>(
        positions, uvs, normals
    );
}

// =====================================================
// تحميل خامة الصخور
// =====================================================
bool Cliff::loadRockTexture(const char* path)
{
    stbi_set_flip_vertically_on_load(true);

    int width, height, channels;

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
        std::cerr << "Failed to load cliff texture: "
                  << path << std::endl;
        return false;
    }

    GLint oldAlignment;
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &oldAlignment);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glGenTextures(1, &cliffTexture);
    glBindTexture(GL_TEXTURE_2D, cliffTexture);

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

    glPixelStorei(GL_UNPACK_ALIGNMENT, oldAlignment);

    stbi_image_free(data);

    glBindTexture(GL_TEXTURE_2D, 0);

    return true;
}

// =====================================================
// رسم الجرف
// =====================================================
void Cliff::draw(
    GLuint shaderProgram,
    const glm::mat4& view,
    const glm::mat4& projection,
    const glm::vec3& cameraPosition
)
{
    if (!cliffModel)
        return;

    glUseProgram(shaderProgram);

    glm::mat4 model = glm::mat4(1.0f);

    glUniformMatrix4fv(
        glGetUniformLocation(shaderProgram, "model"),
        1,
        GL_FALSE,
        glm::value_ptr(model)
    );

    glUniformMatrix4fv(
        glGetUniformLocation(shaderProgram, "view"),
        1,
        GL_FALSE,
        glm::value_ptr(view)
    );

    glUniformMatrix4fv(
        glGetUniformLocation(shaderProgram, "perspective"),
        1,
        GL_FALSE,
        glm::value_ptr(projection)
    );

    glUniform3fv(
        glGetUniformLocation(shaderProgram, "cameraPos"),
        1,
        glm::value_ptr(cameraPosition)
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
        glGetUniformLocation(shaderProgram, "useWhiteColor"),
        GL_FALSE
    );

    glUniform1i(
        glGetUniformLocation(shaderProgram, "useUnlitTexture"),
        GL_TRUE
    );

    glUniform1i(
        glGetUniformLocation(shaderProgram, "transparent"),
        GL_FALSE
    );

    glUniform1i(
        glGetUniformLocation(shaderProgram, "useEmission"),
        GL_FALSE
    );

    glUniform1i(
        glGetUniformLocation(shaderProgram, "useCliffTint"),
        GL_TRUE
    );

    glUniform3f(
        glGetUniformLocation(shaderProgram, "cliffTint"),
        0.72f, 0.88f, 0.86f
    );

    glUniform1f(
        glGetUniformLocation(shaderProgram, "cliffBrightness"),
        1.45f
    );

    glUniform4f(
        glGetUniformLocation(shaderProgram, "material_ambient"),
        0.35f, 0.35f, 0.35f, 1.0f
    );

    glUniform4f(
        glGetUniformLocation(shaderProgram, "material_diffuse"),
        0.8f, 0.8f, 0.8f, 1.0f
    );

    glUniform4f(
        glGetUniformLocation(shaderProgram, "material_specular"),
        0.15f, 0.15f, 0.15f, 1.0f
    );

    glUniform1f(
        glGetUniformLocation(shaderProgram, "shininess"),
        16.0f
    );

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, cliffTexture);

    // حفظ حالة OpenGL الحالية
    GLboolean oldCullingState = glIsEnabled(GL_CULL_FACE);

    GLint oldFrontFace;
    glGetIntegerv(GL_FRONT_FACE, &oldFrontFace);

    // السماح برسم الوجه الأمامي والخلفي
    glDisable(GL_CULL_FACE);

    // ترتيب المثلثات الأصلي
    glFrontFace(GL_CCW);

    // الواجهة الأمامية نفسها
    // تظهر من الخارج ومن الداخل
    cliffModel->draw();

    // الواجهة العميقة الثانية
    if (secondCliffModel)
    {
        secondCliffModel->draw();
    }

    // استعادة حالة OpenGL السابقة
    glFrontFace(oldFrontFace);

    if (oldCullingState)
        glEnable(GL_CULL_FACE);
    else
        glDisable(GL_CULL_FACE);

    glUniform1i(
        glGetUniformLocation(shaderProgram, "useUnlitTexture"),
        GL_FALSE
    );

    glUniform1i(
        glGetUniformLocation(shaderProgram, "useCliffTint"),
        GL_FALSE
    );

    glBindTexture(GL_TEXTURE_2D, 0);
}

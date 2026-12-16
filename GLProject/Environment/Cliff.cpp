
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

    if (!loadRockTexture("Textures/rock.png"))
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

    // عدد المقاطع على امتداد الهاوية
    const int columns = 220;

    // عدد التقسيمات الرأسية لكل جدار
    const int rows = 12;

    // بداية الشق عند الحافة الأمامية
    const float startZ = -35.0f;

    // امتداد الجانبين إلى مسافة بعيدة
    const float endZ = -450.0f;

    const float bottomY = -102.0f;

    auto addTriangle =
        [&](const glm::vec3& a,
            const glm::vec2& uvA,
            const glm::vec3& b,
            const glm::vec2& uvB,
            const glm::vec3& c,
            const glm::vec2& uvC,
            const glm::vec3& normal)
    {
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

    // إنشاء الجدارين: الأيسر والأيمن
    for (int side = 0; side < 2; side++)
    {
        const float sideSign = (side == 0) ? -1.0f : 1.0f;

        // اتجاه العمودي نحو داخل الهاوية
        glm::vec3 inwardNormal =
            (side == 0)
            ? glm::vec3(1.0f, 0.0f, 0.0f)
            : glm::vec3(-1.0f, 0.0f, 0.0f);

        for (int i = 0; i < columns; i++)
        {
            float t0 = (float)i / columns;
            float t1 = (float)(i + 1) / columns;

            float z0 = startZ + (endZ - startZ) * t0;
            float z1 = startZ + (endZ - startZ) * t1;

            // تضييق تدريجي للهاوية باتجاه العمق
            float width0 =
                0.7f + 49.3f * std::pow(1.0f - t0, 0.88f);

            float width1 =
                0.7f + 49.3f * std::pow(1.0f - t1, 0.88f);

            // تقليل التعرجات تدريجياً مع ابتعاد الهاوية
            float roughness0 = std::sin(3.14159265f * t0);
            float roughness1 = std::sin(3.14159265f * t1);

            // تعرجات مختلفة لكل جانب
            float noise0 =
                roughness0 *
                (
                    1.25f * std::sin(z0 * 0.105f + side * 1.7f)
                    + 0.55f * std::sin(z0 * 0.27f + side * 2.4f)
                    + 0.30f * std::sin(z0 * 0.51f + side)
                );

            float noise1 =
                roughness1 *
                (
                    1.25f * std::sin(z1 * 0.105f + side * 1.7f)
                    + 0.55f * std::sin(z1 * 0.27f + side * 2.4f)
                    + 0.30f * std::sin(z1 * 0.51f + side)
                );

            float x0 = sideSign * width0 + noise0;
            float x1 = sideSign * width1 + noise1;

            // ارتفاع الحافة يتبع تضاريس الرمل
            float topY0 =
                getCliffGroundHeight(x0, z0)
                - 0.15f
                + 0.12f * std::sin(z0 * 0.18f + side);

            float topY1 =
                getCliffGroundHeight(x1, z1)
                - 0.15f
                + 0.12f * std::sin(z1 * 0.18f + side);

            // إضافة نتوءات صخرية صغيرة على الحافة
            topY0 += roughness0 *
                (
                    0.18f * std::sin(z0 * 0.42f)
                    + 0.10f * std::sin(z0 * 0.83f + side)
                );

            topY1 += roughness1 *
                (
                    0.18f * std::sin(z1 * 0.42f)
                    + 0.10f * std::sin(z1 * 0.83f + side)
                );

            // تقسيم الجدار رأسياً
            for (int row = 0; row < rows; row++)
            {
                float v0 = (float)row / rows;
                float v1 = (float)(row + 1) / rows;

                glm::vec3 nearTop(
                    x0,
                    topY0 + (bottomY - topY0) * v0,
                    z0
                );

                glm::vec3 farTop(
                    x1,
                    topY1 + (bottomY - topY1) * v0,
                    z1
                );

                glm::vec3 nearBottom(
                    x0,
                    topY0 + (bottomY - topY0) * v1,
                    z0
                );

                glm::vec3 farBottom(
                    x1,
                    topY1 + (bottomY - topY1) * v1,
                    z1
                );

                float u0 = t0 * 18.0f;
                float u1 = t1 * 18.0f;

                float texV0 = v0 * 3.0f;
                float texV1 = v1 * 3.0f;

                glm::vec2 uvNearTop(u0, texV0);
                glm::vec2 uvFarTop(u1, texV0);
                glm::vec2 uvNearBottom(u0, texV1);
                glm::vec2 uvFarBottom(u1, texV1);

                if (side == 0)
                {
                    // الجدار الأيسر: وجهه نحو داخل الهاوية
                    addTriangle(
                        farBottom, uvFarBottom,
                        farTop, uvFarTop,
                        nearBottom, uvNearBottom,
                        inwardNormal
                    );

                    addTriangle(
                        farTop, uvFarTop,
                        nearTop, uvNearTop,
                        nearBottom, uvNearBottom,
                        inwardNormal
                    );
                }
                else
                {
                    // الجدار الأيمن: وجهه نحو داخل الهاوية
                    addTriangle(
                        nearBottom, uvNearBottom,
                        farTop, uvFarTop,
                        farBottom, uvFarBottom,
                        inwardNormal
                    );

                    addTriangle(
                        nearBottom, uvNearBottom,
                        nearTop, uvNearTop,
                        farTop, uvFarTop,
                        inwardNormal
                    );
                }
            }
        }
    }

    secondCliffModel = std::make_unique<TexturedModel>(
        positions,
        uvs,
        normals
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

#include "Submarine.h"

#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <cmath>
#include <functional>

namespace
{
    const float TAU = 6.2831853f;

    // مكان الغواصة في العالم
    const glm::vec3 POSITION(-4.0f, 2.2f, 46.0f);
    const float SCALE = 2.0f;      // تكبير لتناسب حجم المختبر

    using Skip = std::function<bool(float x, float angle)>;

    // سطح دوراني: ندوّر خطاً جانبياً (x, نصف القطر) حول المحور X
    std::unique_ptr<TexturedModel> revolve(
        const std::vector<glm::vec2>& profile, int segments, Skip skip = nullptr)
    {
        std::vector<glm::vec3> positions, normals;
        std::vector<glm::vec2> uvs;

        for (size_t i = 0; i + 1 < profile.size(); ++i)
        {
            glm::vec2 a = profile[i], b = profile[i + 1];
            glm::vec2 d = glm::normalize(b - a);
            glm::vec2 n(-d.y, d.x);

            for (int s = 0; s < segments; ++s)
            {
                float t0 = TAU * s / segments, t1 = TAU * (s + 1) / segments;

                if (skip && skip((a.x + b.x) * 0.5f, (t0 + t1) * 0.5f))
                    continue;   // الثقب المتضرر

                auto add = [&](glm::vec2 p, float t)
                {
                    positions.emplace_back(p.x, p.y * std::cos(t), p.y * std::sin(t));
                    normals.emplace_back(n.x, n.y * std::cos(t), n.y * std::sin(t));
                    uvs.emplace_back(p.x * 0.2f, t / TAU * 2.0f);
                };

                add(a, t0); add(b, t1); add(b, t0);
                add(a, t0); add(a, t1); add(b, t1);
            }
        }
        return std::make_unique<TexturedModel>(positions, uvs, normals);
    }

    // مكعب طول ضلعه 1
    std::unique_ptr<TexturedModel> makeBox()
    {
        std::vector<glm::vec3> positions, normals;
        std::vector<glm::vec2> uvs;

        for (int axis = 0; axis < 3; ++axis)
            for (float side : { -1.0f, 1.0f })
            {
                glm::vec3 n(0.0f), u(0.0f), w(0.0f);
                n[axis] = side;
                u[(axis + 1) % 3] = 0.5f * side;
                w[(axis + 2) % 3] = 0.5f;

                for (glm::vec2 c : { glm::vec2(-1, -1), glm::vec2(1, -1), glm::vec2(1, 1),
                                     glm::vec2(-1, -1), glm::vec2(1, 1), glm::vec2(-1, 1) })
                {
                    positions.push_back(n * 0.5f + u * c.x + w * c.y);
                    normals.push_back(n);
                    uvs.push_back((c + 1.0f) * 0.25f);
                }
            }
        return std::make_unique<TexturedModel>(positions, uvs, normals);
    }
}

Submarine::Submarine():b(POSITION.x,POSITION.y,POSITION.z , 4.0F )
{
    generateTextures();
    generateModels();
}

Submarine::~Submarine()
{
    glDeleteTextures(PaintCount, textures);
}

void Submarine::generateTextures()
{
    const glm::vec4 colors[PaintCount] = {
        { 0.36f, 0.50f, 0.47f, 1.0f },  // Steel
        { 0.18f, 0.22f, 0.23f, 1.0f },  // Dark
        { 0.85f, 0.64f, 0.25f, 1.0f },  // Brass
        { 0.70f, 0.16f, 0.10f, 1.0f },  // Red
        { 0.10f, 0.90f, 0.50f, 1.0f },  // Green
        { 0.20f, 0.60f, 1.00f, 1.0f },  // Blue
        { 1.00f, 0.95f, 0.60f, 1.0f },  // Light
        { 0.50f, 0.85f, 1.00f, 0.4f }   // Glass
    };
    const int SIZE = 64;

    glGenTextures(PaintCount, textures);

    for (int paint = 0; paint < PaintCount; ++paint)
    {
        std::vector<unsigned char> pixels;

        for (int y = 0; y < SIZE; ++y)
            for (int x = 0; x < SIZE; ++x)
            {
                glm::vec4 c = colors[paint];

                // بقع الصدأ على المعدن فقط
                float r = std::sin((x / 3) * 12.9898f + (y / 3) * 78.233f) * 43758.5453f;
                if (paint <= Red && r - std::floor(r) > 0.8f)
                    c = glm::vec4(0.45f, 0.22f, 0.10f, 1.0f);

                for (int k = 0; k < 4; ++k)
                    pixels.push_back(static_cast<unsigned char>(c[k] * 255.0f));
            }

        glBindTexture(GL_TEXTURE_2D, textures[paint]);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, SIZE, SIZE, 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    }
    glBindTexture(GL_TEXTURE_2D, 0);
}

void Submarine::generateModels()
{
    // الهيكل: مؤخرة ضيقة ثم أسطوانة ثم مقدمة مستديرة
    std::vector<glm::vec2> profile;
    for (int i = 0; i <= 80; ++i)
    {
        float x = -5.0f + i / 8.0f, r = 1.3f;
        if (x < -2.0f) r = 0.25f + 1.05f * std::sin((x + 5.0f) / 3.0f * TAU / 4.0f);
        if (x >  3.0f) r = 1.3f * std::sqrt(std::fmax(0.0f, 1.0f - std::pow((x - 3.0f) / 2.0f, 2.0f)));
        profile.push_back({ x, r });
    }

    hull = revolve(profile, 64, [](float x, float t)
    {
        float dx = x - 1.0f, dt = (t - 1.45f) * 1.3f;
        float jagged = 0.9f + 0.18f * std::sin(9.0f * std::atan2(dt, dx));
        return std::sqrt(dx * dx + dt * dt) < jagged;
    });

    cylinder = revolve({ {-0.5f, 0}, {-0.5f, 1}, {0.5f, 1}, {0.5f, 0} }, 32);

    std::vector<glm::vec2> ball, donut;
    for (int i = 0; i <= 24; ++i)
    {
        float a = TAU / 2.0f * (1.0f - i / 24.0f);
        ball.push_back({ std::cos(a), std::sin(a) });
    }
    for (int i = 0; i <= 16; ++i)
    {
        float a = -TAU * i / 16.0f;
        donut.push_back({ 0.18f * std::cos(a), 1.0f + 0.18f * std::sin(a) });
    }
    sphere = revolve(ball, 32);
    ring = revolve(donut, 32);
    box = makeBox();
}

void Submarine::draw(
    GLuint shaderProgram,
    const glm::mat4& view,
    const glm::mat4& projection,
    const glm::vec3& cameraPosition)
{
    const glm::vec3 X(1, 0, 0), Y(0, 1, 0), Z(0, 0, 1);

    auto T = [](float x, float y, float z) { return glm::translate(glm::mat4(1), glm::vec3(x, y, z)); };
    auto S = [](float x, float y, float z) { return glm::scale(glm::mat4(1), glm::vec3(x, y, z)); };
    auto R = [](float deg, const glm::vec3& axis) { return glm::rotate(glm::mat4(1), glm::radians(deg), axis); };
    auto location = [&](const char* name) { return glGetUniformLocation(shaderProgram, name); };

    GLboolean wasCulling = glIsEnabled(GL_CULL_FACE);
    glDisable(GL_CULL_FACE);            // لنرى داخل الثقب

    glUseProgram(shaderProgram);
    glUniformMatrix4fv(location("view"), 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(location("perspective"), 1, GL_FALSE, glm::value_ptr(projection));
    glUniform3fv(location("cameraPos"), 1, glm::value_ptr(cameraPosition));

    for (const char* flag : { "useObjectColor", "useWhiteColor", "useUnlitTexture",
                              "useCliffTint", "useAlphaCutout", "useSeaweedSway",
                              "useEmission", "transparent" })
        glUniform1i(location(flag), GL_FALSE);

    glActiveTexture(GL_TEXTURE0);
    glUniform1i(location("tex"), 0);

    // ميلان الغواصة الغارقة
    const glm::mat4 root =
        T(POSITION.x, POSITION.y, POSITION.z) * R(180.0f, Y)   // الثقب نحو داخل المشهد
        * R(-7.0f, Z) * R(6.0f, X) * S(SCALE, SCALE, SCALE);

    auto part = [&](const std::unique_ptr<TexturedModel>& mesh,
                    const glm::mat4& local, Paint paint, float glow = 0.0f)
    {
        const glm::mat4 model = root * local;
        glUniformMatrix4fv(location("model"), 1, GL_FALSE, glm::value_ptr(model));
        glUniform1i(location("useEmission"), GL_TRUE);   // إنارة ذاتية خفيفة لأن جوانبها معتمة
        glUniform3f(location("emissionColor"), 1.0f, 1.0f, 1.0f);
        glUniform1f(location("emissionStrength"), 0.45f + glow);
        glBindTexture(GL_TEXTURE_2D, textures[paint]);
        mesh->draw();
    };

    // الجسم والبرج والمنظار
    part(hull, glm::mat4(1), Steel);
    part(box, T(-0.3f, 1.75f, 0) * S(1.8f, 1.1f, 0.8f), Steel);
    part(cylinder, T(-0.1f, 2.8f, 0) * R(90, Z) * S(1.2f, 0.08f, 0.08f), Dark);
    part(box, T(0.02f, 3.4f, 0) * S(0.32f, 0.16f, 0.16f), Dark);

    // إطارات النوافذ والمصباح
    for (float x : { -1.8f, -0.9f, 2.6f })
        part(ring, T(x, 0.15f, 1.31f) * R(-90, Y) * S(0.3f, 0.3f, 0.3f), Brass);
    part(sphere, T(4.95f, 0, 0) * S(0.2f, 0.2f, 0.2f), Light, 0.8f);

    // الزعانف
    part(box, T(-4.2f, 0, 0) * S(0.7f, 2.4f, 0.1f), Red);
    part(box, T(-4.2f, 0, 0) * S(0.7f, 0.1f, 2.4f), Red);

    // المروحة
    float spin = propellerOn ? static_cast<float>(glfwGetTime()) * 90.0f : 0.0f;
    part(sphere, T(-5.15f, 0, 0) * S(0.3f, 0.25f, 0.25f), Brass);
    for (int i = 0; i < 4; ++i)
        part(box, T(-5.15f, 0, 0) * R(spin + i * 90.0f, X) * T(0, 0.6f, 0)
                  * R(30, Y) * S(0.06f, 0.95f, 0.32f), Brass);

    // التفاصيل الداخلية
    part(box, T(0.5f, -0.75f, 0) * S(4.6f, 0.08f, 2.0f), Dark);
    part(box, T(1.0f, -0.35f, -0.6f) * S(1.4f, 0.7f, 0.4f), Steel);
    part(box, T(0.65f, 0.15f, -0.55f) * S(0.5f, 0.32f, 0.04f), Green, 0.8f);
    part(box, T(1.35f, 0.15f, -0.55f) * S(0.5f, 0.32f, 0.04f), Blue, 0.6f);
    part(box, T(1.0f, -0.45f, 0.15f) * S(0.4f, 0.08f, 0.4f), Red);
    part(box, T(1.0f, -0.20f, 0.33f) * S(0.4f, 0.5f, 0.06f), Red);
    part(cylinder, T(1.0f, -0.6f, 0.15f) * R(90, Z) * S(0.28f, 0.06f, 0.06f), Dark);
    for (float y : { 0.6f, 0.82f })
        part(cylinder, T(0.8f, y, -0.6f) * S(3.6f, 0.07f, 0.07f), Brass);
    part(ring, T(2.0f, 0.6f, -0.45f) * R(-90, Y) * S(0.18f, 0.18f, 0.18f), Red);

    // صفائح ممزقة وحطام
    part(box, T(0.1f, -0.2f, 1.55f) * R(35, Y) * R(20, Z) * S(0.55f, 0.6f, 0.05f), Steel);
    part(box, T(1.9f, 0.7f, 1.3f) * R(-40, X) * R(-25, Z) * S(0.5f, 0.45f, 0.05f), Steel);
    part(box, T(0.6f, -1.45f, 2.1f) * R(25, Y) * R(12, X) * S(0.9f, 0.05f, 0.6f), Steel);

    // الزجاج يُرسم أخيراً لأنه شفاف
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    for (float x : { -1.8f, -0.9f, 2.6f })
        part(sphere, T(x, 0.15f, 1.29f) * S(0.28f, 0.28f, 0.08f), Glass);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    // إعادة الحالة كما كانت
    glUniform1i(location("useEmission"), GL_FALSE);
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindVertexArray(0);
    if (wasCulling)
        glEnable(GL_CULL_FACE);
}


#include "StreetLights.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <vector>
#include <cmath>

using namespace std;
using namespace glm;


// --------------------------------------------------
// Create cylinder geometry
// Cylinder axis is the Y axis
// --------------------------------------------------

void makeCylinderGeometry(
    vector<vec3>& positions,
    vector<vec2>& uvs,
    vector<vec3>& normals
)
{
    const int segments = 24;
    const float radius = 0.5f;
    const float halfHeight = 0.5f;

    const float pi = 3.14159265359f;

    for (int i = 0; i < segments; i++)
    {
        float angle1 =
            2.0f * pi * i / segments;

        float angle2 =
            2.0f * pi * (i + 1) / segments;

        float x1 = cos(angle1) * radius;
        float z1 = sin(angle1) * radius;

        float x2 = cos(angle2) * radius;
        float z2 = sin(angle2) * radius;

        vec3 bottom1(x1, -halfHeight, z1);
        vec3 top1(x1, halfHeight, z1);

        vec3 bottom2(x2, -halfHeight, z2);
        vec3 top2(x2, halfHeight, z2);

        vec3 normal1 = normalize(vec3(x1, 0.0f, z1));
        vec3 normal2 = normalize(vec3(x2, 0.0f, z2));

        // First side triangle
        positions.push_back(bottom1);
        positions.push_back(top1);
        positions.push_back(bottom2);

        normals.push_back(normal1);
        normals.push_back(normal1);
        normals.push_back(normal2);

        uvs.push_back(vec2((float)i / segments, 0.0f));
        uvs.push_back(vec2((float)i / segments, 1.0f));
        uvs.push_back(vec2((float)(i + 1) / segments, 0.0f));

        // Second side triangle
        positions.push_back(bottom2);
        positions.push_back(top1);
        positions.push_back(top2);

        normals.push_back(normal2);
        normals.push_back(normal1);
        normals.push_back(normal2);

        uvs.push_back(vec2((float)(i + 1) / segments, 0.0f));
        uvs.push_back(vec2((float)i / segments, 1.0f));
        uvs.push_back(vec2((float)(i + 1) / segments, 1.0f));

        // Bottom cap
        positions.push_back(vec3(0.0f, -halfHeight, 0.0f));
        positions.push_back(bottom1);
        positions.push_back(bottom2);

        normals.push_back(vec3(0.0f, -1.0f, 0.0f));
        normals.push_back(vec3(0.0f, -1.0f, 0.0f));
        normals.push_back(vec3(0.0f, -1.0f, 0.0f));

        uvs.push_back(vec2(0.5f, 0.5f));
        uvs.push_back(vec2(x1 + 0.5f, z1 + 0.5f));
        uvs.push_back(vec2(x2 + 0.5f, z2 + 0.5f));

        // Top cap
        positions.push_back(vec3(0.0f, halfHeight, 0.0f));
        positions.push_back(vec3(x2, halfHeight, z2));
        positions.push_back(vec3(x1, halfHeight, z1));

        normals.push_back(vec3(0.0f, 1.0f, 0.0f));
        normals.push_back(vec3(0.0f, 1.0f, 0.0f));
        normals.push_back(vec3(0.0f, 1.0f, 0.0f));

        uvs.push_back(vec2(0.5f, 0.5f));
        uvs.push_back(vec2(x2 + 0.5f, z2 + 0.5f));
        uvs.push_back(vec2(x1 + 0.5f, z1 + 0.5f));
    }
}


// --------------------------------------------------
// Create cylinder model
// --------------------------------------------------

TexturedModel createCylinderModel()
{
    vector<vec3> positions;
    vector<vec2> uvs;
    vector<vec3> normals;

    makeCylinderGeometry(
        positions,
        uvs,
        normals
    );

    return TexturedModel(
        positions,
        uvs,
        normals
    );
}


// --------------------------------------------------
// StreetLights constructor
// --------------------------------------------------

StreetLights::StreetLights()
    : cylinderModel(createCylinderModel())
{
}


// --------------------------------------------------
// Draw one textured cylinder
// --------------------------------------------------

void drawTexturedCylinder(
    TexturedModel& cylinder,
    GLint modelLocation,
    GLuint texture,
    vec3 position,
    vec3 scale,
    float rotationZ
)
{
    mat4 modelMatrix = translate(
        mat4(1.0f),
        position
    );

    modelMatrix = rotate(
        modelMatrix,
        radians(rotationZ),
        vec3(0.0f, 0.0f, 1.0f)
    );

    modelMatrix = glm::scale(
        modelMatrix,
        scale
    );

    glUniformMatrix4fv(
        modelLocation,
        1,
        GL_FALSE,
        value_ptr(modelMatrix)
    );

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);

    cylinder.draw();
}


// --------------------------------------------------
// Draw street lights
// --------------------------------------------------

void StreetLights::draw(
    float playerZ,
    GLint modelLocation,
    GLuint metalTexture
)
{
    GLint currentProgram = 0;

    glGetIntegerv(
        GL_CURRENT_PROGRAM,
        &currentProgram
    );

    if (currentProgram == 0 || modelLocation < 0)
        return;

    // Get shader uniform locations

    GLint unlitLocation = glGetUniformLocation(
        static_cast<GLuint>(currentProgram),
        "useUnlitTexture"
    );

    GLint emissionLocation = glGetUniformLocation(
        static_cast<GLuint>(currentProgram),
        "useEmission"
    );

    GLint emissionColorLocation = glGetUniformLocation(
        static_cast<GLuint>(currentProgram),
        "emissionColor"
    );

    GLint emissionStrengthLocation = glGetUniformLocation(
        static_cast<GLuint>(currentProgram),
        "emissionStrength"
    );

    GLint useObjectColorLocation = glGetUniformLocation(
        static_cast<GLuint>(currentProgram),
        "useObjectColor"
    );

    // Use normal lighting for metal

    if (unlitLocation >= 0)
        glUniform1i(unlitLocation, GL_FALSE);

    if (emissionLocation >= 0)
        glUniform1i(emissionLocation, GL_FALSE);

    if (useObjectColorLocation >= 0)
        glUniform1i(useObjectColorLocation, GL_FALSE);


    const float sidewalkY = -0.82f;
    const float lampX = 8.5f;
    const float lampHeight = 5.0f;
    const float spacing = 18.0f;

    float startZ = floor(playerZ / spacing) * spacing;


    for (int i = -2; i < 12; i++)
    {
        float lampZ = startZ + i * spacing;

        for (int side = -1; side <= 1; side += 2)
        {
            float x = side * lampX;

            float armDirection =
                (side == -1) ? 1.0f : -1.0f;


            // --------------------------------------
            // Main vertical metal pole
            // --------------------------------------

            drawTexturedCylinder(
                cylinderModel,
                modelLocation,
                metalTexture,
                vec3(
                    x,
                    sidewalkY + lampHeight / 2.0f,
                    lampZ
                ),
                vec3(0.16f, lampHeight, 0.16f),
                0.0f
            );


            // --------------------------------------
            // Horizontal metal arm
            // --------------------------------------

            drawTexturedCylinder(
                cylinderModel,
                modelLocation,
                metalTexture,
                vec3(
                    x + armDirection * 0.55f,
                    sidewalkY + lampHeight - 0.15f,
                    lampZ
                ),
                vec3(0.14f, 1.1f, 0.14f),
                90.0f
            );


            // --------------------------------------
            // Enable yellow emission for lamp head
            // --------------------------------------

            if (emissionLocation >= 0)
                glUniform1i(emissionLocation, GL_TRUE);

            if (emissionColorLocation >= 0)
            {
                glUniform3f(
                    emissionColorLocation,
                    1.0f,
                    0.65f,
                    0.15f
                );
            }

            if (emissionStrengthLocation >= 0)
                glUniform1f(emissionStrengthLocation, 1.5f);


            // --------------------------------------
            // Yellow glowing cylindrical lamp head
            // --------------------------------------

            drawTexturedCylinder(
                cylinderModel,
                modelLocation,
                metalTexture,
                vec3(
                    x + armDirection * 1.0f,
                    sidewalkY + lampHeight - 0.35f,
                    lampZ
                ),
                vec3(0.28f, 0.65f, 0.28f),
                90.0f
            );


            // --------------------------------------
            // Disable emission after lamp head
            // --------------------------------------

            if (emissionLocation >= 0)
                glUniform1i(emissionLocation, GL_FALSE);
        }
    }


    // --------------------------------------
    // Restore shader settings
    // --------------------------------------

    if (unlitLocation >= 0)
        glUniform1i(unlitLocation, GL_FALSE);

    if (emissionLocation >= 0)
        glUniform1i(emissionLocation, GL_FALSE);

    if (useObjectColorLocation >= 0)
        glUniform1i(useObjectColorLocation, GL_FALSE);
}

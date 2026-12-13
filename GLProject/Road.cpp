
#include "Road.h"

#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <vector>
#include <cmath>

using namespace std;
using namespace glm;


// --------------------------------------------------
// Add one textured quad using two triangles
// --------------------------------------------------

void addQuad(
    vector<vec3>& positions,
    vector<vec2>& uvs,
    vector<vec3>& normals,
    vec3 a,
    vec3 b,
    vec3 c,
    vec3 d,
    vec3 normal,
    float repeatU,
    float repeatV
)
{
    // First triangle
    positions.push_back(a);
    positions.push_back(b);
    positions.push_back(c);

    // Second triangle
    positions.push_back(b);
    positions.push_back(d);
    positions.push_back(c);

    // Texture coordinates
    uvs.push_back(vec2(0.0f, 0.0f));
    uvs.push_back(vec2(repeatU, 0.0f));
    uvs.push_back(vec2(0.0f, repeatV));

    uvs.push_back(vec2(repeatU, 0.0f));
    uvs.push_back(vec2(repeatU, repeatV));
    uvs.push_back(vec2(0.0f, repeatV));

    // Face normals
    for (int i = 0; i < 6; i++)
    {
        normals.push_back(normal);
    }
}


// --------------------------------------------------
// Create sidewalk geometry
// --------------------------------------------------

vector<vec3> makeSidewalkPositions()
{
    vector<vec3> positions;

    const float sidewalkY = -0.82f;

    const float roadEdge = 6.25f;
    const float sidewalkOuterEdge = 17.5f;

    const float frontZ = 5.0f;
    const float backZ = -1000.0f;

    vector<vec2> uvs;
    vector<vec3> normals;

    // Left sidewalk
    addQuad(
        positions, uvs, normals,

        vec3(-sidewalkOuterEdge, sidewalkY, frontZ),
        vec3(-roadEdge, sidewalkY, frontZ),
        vec3(-sidewalkOuterEdge, sidewalkY, backZ),
        vec3(-roadEdge, sidewalkY, backZ),

        vec3(0.0f, 1.0f, 0.0f),

        1.0f,
        26.5f
    );

    // Right sidewalk
    addQuad(
        positions, uvs, normals,

        vec3(roadEdge, sidewalkY, frontZ),
        vec3(sidewalkOuterEdge, sidewalkY, frontZ),
        vec3(roadEdge, sidewalkY, backZ),
        vec3(sidewalkOuterEdge, sidewalkY, backZ),

        vec3(0.0f, 1.0f, 0.0f),

        1.0f,
        26.50f
    );

    return positions;
}


vector<vec2> makeSidewalkUVs()
{
    vector<vec2> uvs;
    vector<vec3> positions;
    vector<vec3> normals;

    const float sidewalkY = -40.82f;

    const float roadEdge = 6.25f;
    const float sidewalkOuterEdge = 40.5f;

    const float frontZ = 5.0f;
    const float backZ = -100.0f;

    addQuad(
        positions, uvs, normals,
        vec3(-sidewalkOuterEdge, sidewalkY, frontZ),
        vec3(-roadEdge, sidewalkY, frontZ),
        vec3(-sidewalkOuterEdge, sidewalkY, backZ),
        vec3(-roadEdge, sidewalkY, backZ),
        vec3(0.0f, 1.0f, 0.0f),
        1.0f, 26.5f
    );

    addQuad(
        positions, uvs, normals,
        vec3(roadEdge, sidewalkY, frontZ),
        vec3(sidewalkOuterEdge, sidewalkY, frontZ),
        vec3(roadEdge, sidewalkY, backZ),
        vec3(sidewalkOuterEdge, sidewalkY, backZ),
        vec3(0.0f, 1.0f, 0.0f),
        1.0f, 26.5f
    );

    return uvs;
}


vector<vec3> makeSidewalkNormals()
{
    return vector<vec3>(12, vec3(0.0f, 1.0f, 0.0f));
}


// --------------------------------------------------
// Create raised curb geometry
// --------------------------------------------------

vector<vec3> makeCurbPositions()
{
    vector<vec3> positions;
    vector<vec2> uvs;
    vector<vec3> normals;

    const float bottomY = -1.0f;
    const float topY = -0.82f;

    const float frontZ = 5.0f;
    const float backZ = -100.0f;

    // Left curb top
    addQuad(
        positions, uvs, normals,

        vec3(-6.25f, topY, frontZ),
        vec3(-6.0f, topY, frontZ),
        vec3(-6.25f, topY, backZ),
        vec3(-6.0f, topY, backZ),

        vec3(0.0f, 1.0f, 0.0f),

        1.0f,
        6.50f
    );

    // Right curb top
    addQuad(
        positions, uvs, normals,

        vec3(6.0f, topY, frontZ),
        vec3(6.25f, topY, frontZ),
        vec3(6.0f, topY, backZ),
        vec3(6.25f, topY, backZ),

        vec3(0.0f, 1.0f, 0.0f),

        1.0f,
        6.50f
    );

    // Left curb face - facing the road
    addQuad(
        positions, uvs, normals,

        vec3(-6.0f, bottomY, frontZ),
        vec3(-6.0f, bottomY, backZ),
        vec3(-6.0f, topY, frontZ),
        vec3(-6.0f, topY, backZ),

        vec3(1.0f, 0.0f, 0.0f),

        6.50f,
        1.0f
    );

    // Right curb face - facing the road
    addQuad(
        positions, uvs, normals,

        vec3(6.0f, bottomY, frontZ),
        vec3(6.0f, topY, frontZ),
        vec3(6.0f, bottomY, backZ),
        vec3(6.0f, topY, backZ),

        vec3(-1.0f, 0.0f, 0.0f),

        1.0f,
        6.50f
    );

    return positions;
}


vector<vec2> makeCurbUVs()
{
    vector<vec2> uvs;
    vector<vec3> positions;
    vector<vec3> normals;

    const float bottomY = -1.0f;
    const float topY = -0.82f;

    const float frontZ = 5.0f;
    const float backZ = -100.0f;

    // Left curb top
    addQuad(
        positions, uvs, normals,
        vec3(-6.25f, topY, frontZ),
        vec3(-6.0f, topY, frontZ),
        vec3(-6.25f, topY, backZ),
        vec3(-6.0f, topY, backZ),
        vec3(0.0f, 1.0f, 0.0f),
        1.0f, 6.50f
    );

    // Right curb top
    addQuad(
        positions, uvs, normals,
        vec3(6.0f, topY, frontZ),
        vec3(6.25f, topY, frontZ),
        vec3(6.0f, topY, backZ),
        vec3(6.25f, topY, backZ),
        vec3(0.0f, 1.0f, 0.0f),
        1.0f, 6.50f
    );

    // Left curb face
    addQuad(
        positions, uvs, normals,
        vec3(-6.0f, bottomY, frontZ),
        vec3(-6.0f, bottomY, backZ),
        vec3(-6.0f, topY, frontZ),
        vec3(-6.0f, topY, backZ),
        vec3(1.0f, 0.0f, 0.0f),
        6.50f, 1.0f
    );

    // Right curb face
    addQuad(
        positions, uvs, normals,
        vec3(6.0f, bottomY, frontZ),
        vec3(6.0f, topY, frontZ),
        vec3(6.0f, bottomY, backZ),
        vec3(6.0f, topY, backZ),
        vec3(-1.0f, 0.0f, 0.0f),
        1.0f, 6.50f
    );

    return uvs;
}


vector<vec3> makeCurbNormals()
{
    vector<vec3> normals;

    // Two top faces
    for (int i = 0; i < 12; i++)
        normals.push_back(vec3(0.0f, 1.0f, 0.0f));

    // Left vertical face
    for (int i = 0; i < 6; i++)
        normals.push_back(vec3(1.0f, 0.0f, 0.0f));

    // Right vertical face
    for (int i = 0; i < 6; i++)
        normals.push_back(vec3(-1.0f, 0.0f, 0.0f));

    return normals;
}


// --------------------------------------------------
// Road constructor
// --------------------------------------------------

Road::Road()

    : roadModel(
        {
            vec3(-6.0f, -1.0f,  5.0f),
            vec3( 6.0f, -1.0f, -100.0f),
            vec3(-6.0f, -1.0f, -100.0f),

            vec3(-6.0f, -1.0f,  5.0f),
            vec3( 6.0f, -1.0f,  5.0f),
            vec3( 6.0f, -1.0f, -100.0f)
        },
        {
            vec2(0.0f,  0.0f),
            vec2(1.0f, 50.0f),
            vec2(0.0f, 50.0f),

            vec2(0.0f,  0.0f),
            vec2(1.0f,  0.0f),
            vec2(1.0f, 50.0f)
        },
        vector<vec3>(6, vec3(0.0f, 1.0f, 0.0f))
    ),

    linesModel(
        {
            // First lane line
            vec3(-2.04f, -0.98f,  0.0f),
            vec3(-1.96f, -0.98f, -5000.0f),
            vec3(-2.04f, -0.98f, -5000.0f),

            vec3(-2.04f, -0.98f,  0.0f),
            vec3(-1.96f, -0.98f,  0.0f),
            vec3(-1.96f, -0.98f, -5000.0f),

            // Second lane line
            vec3(1.96f, -0.98f,  0.0f),
            vec3(2.04f, -0.98f, -100.0f),
            vec3(1.96f, -0.98f, -5000.0f),

            vec3(1.96f, -0.98f,  0.0f),
            vec3(2.04f, -0.98f,  0.0f),
            vec3(2.04f, -0.98f, -5000.0f)
        },
        {
            vec2(0.0f, 0.0f),
            vec2(1.0f, 1.0f),
            vec2(0.0f, 1.0f),

            vec2(0.0f, 0.0f),
            vec2(1.0f, 0.0f),
            vec2(1.0f, 1.0f),

            vec2(0.0f, 0.0f),
            vec2(1.0f, 1.0f),
            vec2(0.0f, 1.0f),

            vec2(0.0f, 0.0f),
            vec2(1.0f, 0.0f),
            vec2(1.0f, 1.0f)
        },
        vector<vec3>(12, vec3(0.0f, 1.0f, 0.0f))
    ),

    sidewalkModel(
        makeSidewalkPositions(),
        makeSidewalkUVs(),
        makeSidewalkNormals()
    ),

    curbModel(
        makeCurbPositions(),
        makeCurbUVs(),
        makeCurbNormals()
    )
{
}


// --------------------------------------------------
// Draw repeating road
// --------------------------------------------------

void Road::drawRoad(float playerZ, GLint modelLocation)
{
    const float roadLength = 105.0f;

    float roadOffset =
        -floor((5.0f - playerZ) / roadLength) * roadLength;

    for (int i = 0; i < 2; i++)
    {
        mat4 modelMatrix = translate(
            mat4(1.0f),
            vec3(0.0f, 0.0f, roadOffset - i * roadLength)
        );

        glUniformMatrix4fv(
            modelLocation,
            1,
            GL_FALSE,
            value_ptr(modelMatrix)
        );

        roadModel.draw();
    }
}


// --------------------------------------------------
// Draw repeating lane lines
// --------------------------------------------------

void Road::drawLines(float playerZ, GLint modelLocation)
{
    const float linesLength = 1000.0f;

    float linesOffset =
        -floor((5.0f - playerZ) / linesLength) * linesLength;

    for (int i = 0; i < 2; i++)
    {
        mat4 modelMatrix = translate(
            mat4(1.0f),
            vec3(0.0f, 0.0f, linesOffset - i * linesLength)
        );

        glUniformMatrix4fv(
            modelLocation,
            1,
            GL_FALSE,
            value_ptr(modelMatrix)
        );

        linesModel.draw();
    }
}


// --------------------------------------------------
// Draw repeating sidewalks
// --------------------------------------------------

void Road::drawSidewalks(float playerZ, GLint modelLocation)
{
    const float segmentLength = 105.0f;

    float offset =
        -floor((5.0f - playerZ) / segmentLength) * segmentLength;

    for (int i = 0; i < 2; i++)
    {
        mat4 modelMatrix = translate(
            mat4(1.0f),
            vec3(0.0f, 0.0f, offset - i * segmentLength)
        );

        glUniformMatrix4fv(
            modelLocation,
            1,
            GL_FALSE,
            value_ptr(modelMatrix)
        );

        sidewalkModel.draw();
    }
}


// --------------------------------------------------
// Draw repeating curbs
// --------------------------------------------------

void Road::drawCurbs(float playerZ, GLint modelLocation)
{
    const float segmentLength = 105.0f;

    float offset =
        -floor((5.0f - playerZ) / segmentLength) * segmentLength;

    for (int i = 0; i < 2; i++)
    {
        mat4 modelMatrix = translate(
            mat4(1.0f),
            vec3(0.0f, 0.0f, offset - i * segmentLength)
        );

        glUniformMatrix4fv(
            modelLocation,
            1,
            GL_FALSE,
            value_ptr(modelMatrix)
        );

        curbModel.draw();
    }
}

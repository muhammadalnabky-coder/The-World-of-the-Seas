#include "Building.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <vector>
#include <cmath>

using namespace std;
using namespace glm;


// --------------------------------------------------
// Create a six-sided building footprint
// --------------------------------------------------

vector<vec2> makeFootprint(float width, float depth)
{
    vector<vec2> points;

    float halfWidth = width / 2.0f;
    float halfDepth = depth / 2.0f;

    points.push_back(vec2(-halfWidth, -halfDepth));
    points.push_back(vec2(0.0f, -halfDepth * 1.2f));
    points.push_back(vec2(halfWidth, -halfDepth));
    points.push_back(vec2(halfWidth, halfDepth));
    points.push_back(vec2(0.0f, halfDepth * 1.2f));
    points.push_back(vec2(-halfWidth, halfDepth));

    return points;
}


// --------------------------------------------------
// Create facade positions
// --------------------------------------------------

vector<vec3> makeFacadePositions(
    float width,
    float depth,
    float height
)
{
    vector<vec3> positions;

    vector<vec2> points = makeFootprint(width, depth);

    for (int i = 0; i < 6; i++)
    {
        int next = (i + 1) % 6;

        vec3 bottomA(
            points[i].x,
            0.0f,
            points[i].y
        );

        vec3 bottomB(
            points[next].x,
            0.0f,
            points[next].y
        );

        vec3 topA(
            points[i].x,
            height,
            points[i].y
        );

        vec3 topB(
            points[next].x,
            height,
            points[next].y
        );

        // First triangle
        positions.push_back(bottomA);
        positions.push_back(bottomB);
        positions.push_back(topA);

        // Second triangle
        positions.push_back(bottomB);
        positions.push_back(topB);
        positions.push_back(topA);
    }

    return positions;
}


// --------------------------------------------------
// Create facade UV coordinates
// --------------------------------------------------

vector<vec2> makeFacadeUVs()
{
    vector<vec2> uvs;

    for (int i = 0; i < 6; i++)
    {
        uvs.push_back(vec2(1.0f, 1.0f));
        uvs.push_back(vec2(0.0f, 1.0f));
        uvs.push_back(vec2(1.0f, 0.0f));

        uvs.push_back(vec2(0.0f, 1.0f));
        uvs.push_back(vec2(0.0f, 0.0f));
        uvs.push_back(vec2(1.0f, 0.0f));
    }

    return uvs;
}


// --------------------------------------------------
// Create facade normals
// --------------------------------------------------

vector<vec3> makeFacadeNormals(float width, float depth)
{
    vector<vec3> normals;

    vector<vec2> points = makeFootprint(width, depth);

    for (int i = 0; i < 6; i++)
    {
        int next = (i + 1) % 6;

        float middleX =
            (points[i].x + points[next].x) / 2.0f;

        float middleZ =
            (points[i].y + points[next].y) / 2.0f;

        vec3 normal = normalize(
            vec3(middleX, 0.0f, middleZ)
        );

        for (int j = 0; j < 6; j++)
        {
            normals.push_back(normal);
        }
    }

    return normals;
}


// --------------------------------------------------
// Create roof positions
// --------------------------------------------------

vector<vec3> makeRoofPositions(float width, float depth, float height)
{
    vector<vec3> positions;

    vector<vec2> points = makeFootprint(width, depth);

    vec3 center(0.0f, height, 0.0f);

    for (int i = 0; i < 6; i++)
    {
        int next = (i + 1) % 6;

        positions.push_back(center);

        positions.push_back(
            vec3(points[i].x, height, points[i].y)
        );

        positions.push_back(
            vec3(points[next].x, height, points[next].y)
        );
    }

    return positions;
}


// --------------------------------------------------
// Create roof UV coordinates
// --------------------------------------------------

vector<vec2> makeRoofUVs(float width, float depth)
{
    vector<vec2> uvs;

    vector<vec2> points = makeFootprint(width, depth);

    for (int i = 0; i < 6; i++)
    {
        int next = (i + 1) % 6;

        uvs.push_back(vec2(0.5f, 0.5f));

        uvs.push_back(vec2(
            points[i].x / width + 0.5f,
            points[i].y / (depth * 2.4f) + 0.5f
        ));

        uvs.push_back(vec2(
            points[next].x / width + 0.5f,
            points[next].y / (depth * 2.4f) + 0.5f
        ));
    }

    return uvs;
}


// --------------------------------------------------
// Create roof normals
// --------------------------------------------------

vector<vec3> makeRoofNormals()
{
    return vector<vec3>(
        18,
        vec3(0.0f, 1.0f, 0.0f)
    );
}


// --------------------------------------------------
// Building constructor
// --------------------------------------------------
Building::Building(
    float width,
    float depth,
    float height,
    GLuint facadeTexture,
    GLuint roofTexture
)
    : facadeModel(
        makeFacadePositions(
            width * 0.75f,
            depth * 0.75f,
            height * 0.75f
        ),
        makeFacadeUVs(),
        makeFacadeNormals(
            width * 0.75f,
            depth * 0.75f
        )
    ),

    roofModel(
        makeRoofPositions(
            width * 0.75f,
            depth * 0.75f,
            height * 0.75f
        ),
        makeRoofUVs(
            width * 0.75f,
            depth * 0.75f
        ),
        makeRoofNormals()
    ),

    facadeTexture(facadeTexture),
    roofTexture(roofTexture)
{
}

// --------------------------------------------------
// Draw building
// --------------------------------------------------

void Building::draw(
    float x,
    float y,
    float z,
    GLint modelLocation
)
{
    mat4 modelMatrix = translate(
        mat4(1.0f),
        vec3(x, y, z)
    );

    glUniformMatrix4fv(
        modelLocation,
        1,
        GL_FALSE,
        value_ptr(modelMatrix)
    );

    // Save culling state
    GLboolean cullingEnabled = glIsEnabled(GL_CULL_FACE);

    // Draw both sides of the geometry
    glDisable(GL_CULL_FACE);

    // Draw facade
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, facadeTexture);

    facadeModel.draw();

    // Draw roof
    glBindTexture(GL_TEXTURE_2D, roofTexture);

    roofModel.draw();

    // Restore culling state
    if (cullingEnabled)
    {
        glEnable(GL_CULL_FACE);
    }
}  
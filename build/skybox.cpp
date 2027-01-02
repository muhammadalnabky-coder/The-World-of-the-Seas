
#include "Skybox.h"

#include <stb_image.h>
#include <iostream>
#include <glm/gtc/type_ptr.hpp>

static const float skyboxVertices[] = {
    // Back face
    -1.0f,  1.0f, -1.0f,
    -1.0f, -1.0f, -1.0f,
     1.0f, -1.0f, -1.0f,
     1.0f, -1.0f, -1.0f,
     1.0f,  1.0f, -1.0f,
    -1.0f,  1.0f, -1.0f,

    // Front face
    -1.0f, -1.0f,  1.0f,
    -1.0f,  1.0f,  1.0f,
     1.0f,  1.0f,  1.0f,
     1.0f,  1.0f,  1.0f,
     1.0f, -1.0f,  1.0f,
    -1.0f, -1.0f,  1.0f,

    // Left face
    -1.0f,  1.0f,  1.0f,
    -1.0f,  1.0f, -1.0f,
    -1.0f, -1.0f, -1.0f,
    -1.0f, -1.0f, -1.0f,
    -1.0f, -1.0f,  1.0f,
    -1.0f,  1.0f,  1.0f,

    // Right face
     1.0f,  1.0f, -1.0f,
     1.0f,  1.0f,  1.0f,
     1.0f, -1.0f,  1.0f,
     1.0f, -1.0f,  1.0f,
     1.0f, -1.0f, -1.0f,
     1.0f,  1.0f, -1.0f,

    // Bottom face
    -1.0f, -1.0f, -1.0f,
     1.0f, -1.0f, -1.0f,
     1.0f, -1.0f,  1.0f,
     1.0f, -1.0f,  1.0f,
    -1.0f, -1.0f,  1.0f,
    -1.0f, -1.0f, -1.0f,

    // Top face
    -1.0f,  1.0f,  1.0f,
     1.0f,  1.0f,  1.0f,
     1.0f,  1.0f, -1.0f,
     1.0f,  1.0f, -1.0f,
    -1.0f,  1.0f, -1.0f,
    -1.0f,  1.0f,  1.0f
};

Skybox::Skybox(
    const std::vector<std::string>& faces,
    GLuint shaderProgram)
{
    VAO = 0;
    VBO = 0;
    cubemapTexture = 0;

    this->shaderProgram = shaderProgram;

    setupCube();
    cubemapTexture = loadCubemap(faces);

    if (cubemapTexture == 0)
    {
        std::cerr << "Skybox: Cubemap loading failed.\n";
    }
}

void Skybox::setupCube()
{
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        sizeof(skyboxVertices),
        skyboxVertices,
        GL_STATIC_DRAW
    );

    glVertexAttribPointer(
        0,
        3,
        GL_FLOAT,
        GL_FALSE,
        3 * sizeof(float),
        nullptr
    );

    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

GLuint Skybox::loadCubemap(
    const std::vector<std::string>& faces)
{
    if (faces.size() != 6)
    {
        std::cerr << "Skybox needs exactly 6 images.\n";
        return 0;
    }

    GLuint textureID = 0;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_CUBE_MAP, textureID);

    // Cubemap images should not be vertically flipped.
    stbi_set_flip_vertically_on_load(false);

    int expectedWidth = 0;
    int expectedHeight = 0;

    for (unsigned int i = 0; i < 6; ++i)
    {
        int width = 0;
        int height = 0;
        int channels = 0;

        // Force every face to RGBA.
        unsigned char* data = stbi_load(
            faces[i].c_str(),
            &width,
            &height,
            &channels,
            STBI_rgb_alpha
        );

        if (!data)
        {
            std::cerr
                << "Failed to load cubemap face: "
                << faces[i] << "\n"
                << "Reason: "
                << stbi_failure_reason() << "\n";

            glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
            glDeleteTextures(1, &textureID);
            return 0;
        }

        if (width != height)
        {
            std::cerr
                << "Cubemap image must be square: "
                << faces[i] << "\n";

            stbi_image_free(data);
            glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
            glDeleteTextures(1, &textureID);
            return 0;
        }

        if (i == 0)
        {
            expectedWidth = width;
            expectedHeight = height;
        }
        else if (width != expectedWidth ||
                 height != expectedHeight)
        {
            std::cerr
                << "Cubemap images must have identical dimensions.\n";

            stbi_image_free(data);
            glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
            glDeleteTextures(1, &textureID);
            return 0;
        }

        glTexImage2D(
            GL_TEXTURE_CUBE_MAP_POSITIVE_X + i,
            0,
            GL_RGBA,
            width,
            height,
            0,
            GL_RGBA,
            GL_UNSIGNED_BYTE,
            data
        );

        std::cout
            << "Loaded cubemap face: "
            << faces[i] << "\n";

        stbi_image_free(data);
    }

    glTexParameteri(
        GL_TEXTURE_CUBE_MAP,
        GL_TEXTURE_MIN_FILTER,
        GL_LINEAR
    );

    glTexParameteri(
        GL_TEXTURE_CUBE_MAP,
        GL_TEXTURE_MAG_FILTER,
        GL_LINEAR
    );

    glTexParameteri(
        GL_TEXTURE_CUBE_MAP,
        GL_TEXTURE_WRAP_S,
        GL_CLAMP_TO_EDGE
    );

    glTexParameteri(
        GL_TEXTURE_CUBE_MAP,
        GL_TEXTURE_WRAP_T,
        GL_CLAMP_TO_EDGE
    );

    glTexParameteri(
        GL_TEXTURE_CUBE_MAP,
        GL_TEXTURE_WRAP_R,
        GL_CLAMP_TO_EDGE
    );

    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);

    std::cout << "Cubemap loaded successfully.\n";

    return textureID;
}

void Skybox::draw(
    const glm::mat4& view,
    const glm::mat4& projection)
{
    if (cubemapTexture == 0 || shaderProgram == 0)
        return;

    // Save previous OpenGL states.
    GLint previousDepthFunc;
    GLboolean previousDepthMask;
    GLboolean cullingEnabled;

    glGetIntegerv(GL_DEPTH_FUNC, &previousDepthFunc);
    glGetBooleanv(GL_DEPTH_WRITEMASK, &previousDepthMask);

    cullingEnabled = glIsEnabled(GL_CULL_FACE);

    // Skybox must be drawn at the far depth.
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_FALSE);

    // We are inside the cube, so disable face culling.
    glDisable(GL_CULL_FACE);

    glUseProgram(shaderProgram);

    // Remove camera translation, keep camera rotation.
    glm::mat4 skyboxView = glm::mat4(glm::mat3(view));

    GLint viewLocation =
        glGetUniformLocation(shaderProgram, "view");

    GLint projectionLocation =
        glGetUniformLocation(shaderProgram, "projection");

    GLint skyboxLocation =
        glGetUniformLocation(shaderProgram, "skybox");

    glUniformMatrix4fv(
        viewLocation,
        1,
        GL_FALSE,
        glm::value_ptr(skyboxView)
    );

    glUniformMatrix4fv(
        projectionLocation,
        1,
        GL_FALSE,
        glm::value_ptr(projection)
    );

    glUniform1i(skyboxLocation, 0);

    glActiveTexture(GL_TEXTURE0);

    glBindTexture(
        GL_TEXTURE_CUBE_MAP,
        cubemapTexture
    );

    glBindVertexArray(VAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);

    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);

    // Restore previous OpenGL states.
    glDepthMask(previousDepthMask);
    glDepthFunc(previousDepthFunc);

    if (cullingEnabled)
        glEnable(GL_CULL_FACE);
    else
        glDisable(GL_CULL_FACE);
}

Skybox::~Skybox()
{
    if (cubemapTexture != 0)
        glDeleteTextures(1, &cubemapTexture);

    if (VBO != 0)
        glDeleteBuffers(1, &VBO);

    if (VAO != 0)
        glDeleteVertexArrays(1, &VAO);
}

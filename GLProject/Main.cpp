#define LECTURE_TITLE "Underwater World"
#define WINDOW_HEIGHT 720
#define WINDOW_WIDTH 1280

#include "libs/glad_loader_docs.h"
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "Skybox.h"
#include "shader_program.h"
#include "Camera.h"

#include "Environment/Terrain.h"
#include "Environment/Rocks.h"
#include "Environment/Cliff.h"
#include "Environment/Seaweed.h"

#include "Environment/Bubbles.h"
#include "Environment/Fish.h"
#include "Environment/Currents.h"

// --------------------------------------------------
// Global camera and mouse state
// --------------------------------------------------

Camera camera;

bool firstMouse = true;

double lastMouseX = WINDOW_WIDTH / 2.0;
double lastMouseY = WINDOW_HEIGHT / 2.0;

// --------------------------------------------------
// Window resize callback
// --------------------------------------------------

void windowResizeCallback(
    GLFWwindow* window,
    int width,
    int height
)
{
    glViewport(0, 0, width, height);
}

// --------------------------------------------------
// Mouse camera control
// --------------------------------------------------

void mouseCallback(
    GLFWwindow* window,
    double xpos,
    double ypos
)
{
    if (firstMouse)
    {
        lastMouseX = xpos;
        lastMouseY = ypos;

        firstMouse = false;
        return;
    }

    float xOffset =
        static_cast<float>(xpos - lastMouseX);

    float yOffset =
        static_cast<float>(lastMouseY - ypos);

    lastMouseX = xpos;
    lastMouseY = ypos;

    camera.rotate(xOffset, yOffset);
}

// --------------------------------------------------
// Keyboard camera control
// --------------------------------------------------

void processInput(
    GLFWwindow* window,
    float deltaTime
)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
    {
        glfwSetWindowShouldClose(window, true);
    }

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        camera.moveForwardDistance(5.0f * deltaTime);

    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        camera.moveForwardDistance(-5.0f * deltaTime);

    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        camera.moveLeft(deltaTime);

    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        camera.moveRight(deltaTime);

    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
        camera.lookUp(deltaTime);

    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
        camera.lookDown(deltaTime);
}

// --------------------------------------------------
// Check actual fragment shader file
// --------------------------------------------------

void checkFragmentShaderFile()
{
    std::cout
        << "\n--- CHECKING ACTUAL SHADER FILE ---\n";

    std::string shaderPath =
        "Shaders/Shader.frag";

    std::cout
        << "Shader absolute path: "
        << std::filesystem::absolute(shaderPath)
        << '\n';

    std::ifstream shaderFile(shaderPath);

    if (!shaderFile.is_open())
    {
        std::cout
            << "ERROR: Cannot open Shader.frag\n";
    }
    else
    {
        std::string line;
        int lineNumber = 0;

        while (std::getline(shaderFile, line))
        {
            ++lineNumber;

            if (
                line.find("useAlphaCutout") != std::string::npos ||
                line.find("alphaCutoff") != std::string::npos
            )
            {
                std::cout
                    << lineNumber << ": "
                    << line << '\n';
            }
        }
    }

    std::cout
        << "--- END CHECK ---\n\n";
}

// --------------------------------------------------
// MAIN
// --------------------------------------------------

int main(int argc, char* argv[])
{
    // Set working directory to executable directory.

    if (argc > 0)
    {
        std::error_code error;

        std::filesystem::path exePath =
            std::filesystem::absolute(
                argv[0],
                error
            ).parent_path();

        if (!error && !exePath.empty())
        {
            std::filesystem::current_path(
                exePath,
                error
            );
        }
    }

    std::cout
        << "Working directory: "
        << std::filesystem::current_path()
        << std::endl;

    checkFragmentShaderFile();

    // --------------------------------------------------
    // Initialize GLFW
    // --------------------------------------------------

    if (!glfwInit())
    {
        std::cerr
            << "Failed to initialize GLFW."
            << std::endl;

        return -1;
    }

    glfwWindowHint(
        GLFW_CONTEXT_VERSION_MAJOR,
        3
    );

    glfwWindowHint(
        GLFW_CONTEXT_VERSION_MINOR,
        3
    );

    glfwWindowHint(
        GLFW_OPENGL_PROFILE,
        GLFW_OPENGL_CORE_PROFILE
    );

    glfwWindowHint(
        GLFW_DEPTH_BITS,
        24
    );

    GLFWwindow* window = glfwCreateWindow(
        WINDOW_WIDTH,
        WINDOW_HEIGHT,
        LECTURE_TITLE,
        nullptr,
        nullptr
    );

    if (!window)
    {
        std::cerr
            << "Failed to create GLFW window."
            << std::endl;

        glfwTerminate();

        return -1;
    }

    glfwMakeContextCurrent(window);

    glfwSetFramebufferSizeCallback(
        window,
        windowResizeCallback
    );

    glfwSetCursorPosCallback(
        window,
        mouseCallback
    );

    glfwSetInputMode(
        window,
        GLFW_CURSOR,
        GLFW_CURSOR_DISABLED
    );

    // --------------------------------------------------
    // Initialize GLAD
    // --------------------------------------------------

    if (!gladLoadGLLoader(
        (GLADloadproc)glfwGetProcAddress
    ))
    {
        std::cerr
            << "Failed to initialize GLAD."
            << std::endl;

        glfwDestroyWindow(window);
        glfwTerminate();

        return -1;
    }

    // --------------------------------------------------
    // OpenGL settings
    // --------------------------------------------------

    int framebufferWidth = WINDOW_WIDTH;
    int framebufferHeight = WINDOW_HEIGHT;

    glfwGetFramebufferSize(
        window,
        &framebufferWidth,
        &framebufferHeight
    );

    glViewport(
        0,
        0,
        framebufferWidth,
        framebufferHeight
    );

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);

    glEnable(GL_CULL_FACE);

    glClearColor(
        0.0f,
        0.0f,
        0.0f,
        1.0f
    );

    // --------------------------------------------------
    // OpenGL objects scope
    // --------------------------------------------------

    {
        // --------------------------------------------------
        // Load Skybox shader
        // --------------------------------------------------

        ShaderProgram skyboxShader(
            "Shaders/skybox.vert",
            "Shaders/skybox.frag"
        );

        // --------------------------------------------------
        // Load Model shader
        // --------------------------------------------------

        ShaderProgram modelShader(
            "Shaders/Shader.vert",
            "Shaders/Shader.frag"
        );

        if (skyboxShader.getError())
        {
            std::cerr
                << "Skybox shader failed to load."
                << std::endl;
        }
        else if (modelShader.getError())
        {
            std::cerr
                << "Model shader failed to load."
                << std::endl;
        }
        else
        {
            // --------------------------------------------------
            // Cubemap images
            // --------------------------------------------------

            std::vector<std::string> skyboxFaces =
            {
                "Textures/Skybox/px (1).png",
                "Textures/Skybox/nx (1).png",
                "Textures/Skybox/py (1).png",
                "Textures/Skybox/ny (1).png",
                "Textures/Skybox/pz (1).png",
                "Textures/Skybox/nz (1).png"
            };

            std::cout
                << "\nChecking skybox images...\n";

            bool allImagesFound = true;

            for (const std::string& face : skyboxFaces)
            {
                if (std::filesystem::exists(face))
                {
                    std::cout
                        << "[FOUND] "
                        << face
                        << std::endl;
                }
                else
                {
                    std::cerr
                        << "[MISSING] "
                        << face
                        << std::endl;

                    allImagesFound = false;
                }
            }

            if (allImagesFound)
            {
                // --------------------------------------------------
                // Create Skybox
                // --------------------------------------------------

                Skybox skybox(
                    skyboxFaces,
                    skyboxShader.getProgram()
                );

                // --------------------------------------------------
                // Create Terrain
                // --------------------------------------------------

                Terrain terrain;

                GLuint modelProgram =
                    modelShader.getProgram();

                // --------------------------------------------------
                // Create new underwater effects
                // --------------------------------------------------

                Currents currents;
                Fish fish;
                Bubbles bubbles;

                // --------------------------------------------------
                // Global lighting setup
                // --------------------------------------------------

                glUseProgram(modelProgram);

                // Directional light

                glUniform4f(
                    glGetUniformLocation(
                        modelProgram,
                        "light1_ambient"
                    ),
                    0.45f, 0.45f, 0.48f, 1.0f
                );

                glUniform4f(
                    glGetUniformLocation(
                        modelProgram,
                        "light1_diffuse"
                    ),
                    0.85f, 0.88f, 0.90f, 1.0f
                );

                glUniform4f(
                    glGetUniformLocation(
                        modelProgram,
                        "light1_specular"
                    ),
                    0.25f, 0.25f, 0.25f, 1.0f
                );

                glUniform3f(
                    glGetUniformLocation(
                        modelProgram,
                        "light1_direction"
                    ),
                    -0.35f, -1.0f, -0.25f
                );

                // Second light near the cliff

                glUniform4f(
                    glGetUniformLocation(
                        modelProgram,
                        "light2_ambient"
                    ),
                    0.30f, 0.38f, 0.42f, 1.0f
                );

                glUniform4f(
                    glGetUniformLocation(
                        modelProgram,
                        "light2_diffuse"
                    ),
                    0.75f, 0.85f, 0.90f, 1.0f
                );

                glUniform4f(
                    glGetUniformLocation(
                        modelProgram,
                        "light2_specular"
                    ),
                    0.20f, 0.25f, 0.28f, 1.0f
                );

                glUniform3f(
                    glGetUniformLocation(
                        modelProgram,
                        "light2_position"
                    ),
                    0.0f, 20.0f, -25.0f
                );

                // Default material values

                glUniform4f(
                    glGetUniformLocation(
                        modelProgram,
                        "material_ambient"
                    ),
                    0.45f, 0.45f, 0.45f, 1.0f
                );

                glUniform4f(
                    glGetUniformLocation(
                        modelProgram,
                        "material_diffuse"
                    ),
                    0.85f, 0.85f, 0.85f, 1.0f
                );

                glUniform4f(
                    glGetUniformLocation(
                        modelProgram,
                        "material_specular"
                    ),
                    0.20f, 0.20f, 0.20f, 1.0f
                );

                glUniform1f(
                    glGetUniformLocation(
                        modelProgram,
                        "shininess"
                    ),
                    24.0f
                );

                // Default shader switches

                glUniform1i(
                    glGetUniformLocation(
                        modelProgram,
                        "useCliffTint"
                    ),
                    GL_FALSE
                );

                glUniform1i(
                    glGetUniformLocation(
                        modelProgram,
                        "useEmission"
                    ),
                    GL_FALSE
                );

                glUniform1i(
                    glGetUniformLocation(
                        modelProgram,
                        "useUnlitTexture"
                    ),
                    GL_FALSE
                );

                glUniform1i(
                    glGetUniformLocation(
                        modelProgram,
                        "useAlphaCutout"
                    ),
                    GL_FALSE
                );

                glUniform1i(
                    glGetUniformLocation(
                        modelProgram,
                        "useSeaweedSway"
                    ),
                    GL_FALSE
                );

                // --------------------------------------------------
                // Create scene objects
                // --------------------------------------------------

                Rocks rocks;
                Cliff cliff;
                Seaweed seaweed;

                // --------------------------------------------------
                // Projection settings
                // --------------------------------------------------

                const float fieldOfView =
                    glm::radians(45.0f);

                const float nearPlane = 0.1f;
                const float farPlane = 600.0f;

                glm::mat4 projectionMatrix(1.0f);

                if (framebufferHeight > 0)
                {
                    projectionMatrix = glm::perspective(
                        fieldOfView,
                        static_cast<float>(framebufferWidth) /
                            static_cast<float>(framebufferHeight),
                        nearPlane,
                        farPlane
                    );
                }

                // --------------------------------------------------
                // Main render loop
                // --------------------------------------------------

                double lastFrameTime = glfwGetTime();

                while (!glfwWindowShouldClose(window))
                {
                    double currentFrameTime =
                        glfwGetTime();

                    float deltaTime =
                        static_cast<float>(
                            currentFrameTime - lastFrameTime
                        );

                    lastFrameTime = currentFrameTime;

                    deltaTime = glm::min(
                        deltaTime,
                        0.05f
                    );

                    glfwPollEvents();

                    processInput(
                        window,
                        deltaTime
                    );

                    camera.updateActionMovement(
                        deltaTime
                    );

                    // Update viewport and projection

                    glfwGetFramebufferSize(
                        window,
                        &framebufferWidth,
                        &framebufferHeight
                    );

                    if (
                        framebufferWidth > 0 &&
                        framebufferHeight > 0
                    )
                    {
                        glViewport(
                            0,
                            0,
                            framebufferWidth,
                            framebufferHeight
                        );

                        projectionMatrix = glm::perspective(
                            fieldOfView,
                            static_cast<float>(framebufferWidth) /
                                static_cast<float>(framebufferHeight),
                            nearPlane,
                            farPlane
                        );
                    }
                    else
                    {
                        glfwWaitEvents();
                        continue;
                    }

                    // Camera view matrix

                    glm::mat4 viewMatrix =
                        camera.getViewMatrix();

                    glm::vec3 cameraPosition =
                        camera.getPosition();

                    // Clear screen

                    glClear(
                        GL_COLOR_BUFFER_BIT |
                        GL_DEPTH_BUFFER_BIT
                    );

                    // --------------------------------------------------
                    // Draw skybox
                    // --------------------------------------------------

                    skybox.draw(
                        viewMatrix,
                        projectionMatrix
                    );

                    // --------------------------------------------------
                    // Draw terrain
                    // --------------------------------------------------

                    terrain.draw(
                        modelProgram,
                        viewMatrix,
                        projectionMatrix,
                        cameraPosition
                    );

                    // --------------------------------------------------
                    // Draw cliff
                    // --------------------------------------------------

                    cliff.draw(
                        modelProgram,
                        viewMatrix,
                        projectionMatrix,
                        cameraPosition
                    );

                    // --------------------------------------------------
                    // Draw rocks
                    // --------------------------------------------------

                    rocks.draw(
                        modelProgram,
                        viewMatrix,
                        projectionMatrix,
                        cameraPosition
                    );

                    // Update
                    fish.update(deltaTime);
                    currents.update(deltaTime);
                    bubbles.update(deltaTime);


                    // --------------------------------------------------
                    // Draw seaweed
                    // --------------------------------------------------

                    seaweed.draw(
                        modelProgram,
                        viewMatrix,
                        projectionMatrix,
                        cameraPosition
                    );

                    // --------------------------------------------------
                    // Draw underwater currents
                    // --------------------------------------------------

                    currents.draw(
                        modelProgram,
                        viewMatrix,
                        projectionMatrix,
                        cameraPosition
                    );

                    // --------------------------------------------------
                    // Draw fish
                    // --------------------------------------------------

                    fish.draw(
                        modelProgram,
                        viewMatrix,
                        projectionMatrix,
                        cameraPosition
                    );

                    // --------------------------------------------------
                    // Draw bubbles
                    // --------------------------------------------------

                    bubbles.draw(
                        modelProgram,
                        viewMatrix,
                        projectionMatrix,
                        cameraPosition
                    );

                    // --------------------------------------------------
                    // End frame
                    // --------------------------------------------------

                    glfwSwapBuffers(window);
                }
            }
            else
            {
                std::cerr
                    << "Cannot start: Skybox images are missing."
                    << std::endl;
            }
        }
    }

    // --------------------------------------------------
    // Shutdown
    // --------------------------------------------------

    glfwDestroyWindow(window);

    glfwTerminate();

    return 0;
}

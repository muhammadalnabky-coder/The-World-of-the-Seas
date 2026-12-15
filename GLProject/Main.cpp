
#define LECTURE_TITLE "Underwater World"
#define WINDOW_HEIGHT 720
#define WINDOW_WIDTH 1280

#include "libs/glad_loader_docs.h"
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#include "Skybox.h"
#include "shader_program.h"
#include "Camera.h"
#include "Environment/Terrain.h"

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

void windowResizeCallback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

// --------------------------------------------------
// Mouse camera control
// --------------------------------------------------

void mouseCallback(GLFWwindow* window, double xpos, double ypos)
{
    if (firstMouse)
    {
        lastMouseX = xpos;
        lastMouseY = ypos;
        firstMouse = false;
        return;
    }

    float xOffset = static_cast<float>(xpos - lastMouseX);
    float yOffset = static_cast<float>(lastMouseY - ypos);

    lastMouseX = xpos;
    lastMouseY = ypos;

    camera.rotate(xOffset, yOffset);
}

// --------------------------------------------------
// Keyboard camera control
// --------------------------------------------------

void processInput(GLFWwindow* window, float deltaTime)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
    {
        glfwSetWindowShouldClose(window, true);
    }

    // Forward / backward
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        camera.moveForwardDistance(5.0f * deltaTime);

    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        camera.moveForwardDistance(-5.0f * deltaTime);

    // Left / right
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        camera.moveLeft(deltaTime);

    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        camera.moveRight(deltaTime);

    // Up / down
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
        camera.moveUp(deltaTime);

    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
        camera.moveDown(deltaTime);
}

// --------------------------------------------------
// MAIN
// --------------------------------------------------

int main(int argc, char* argv[])
{
    // Set working directory to executable directory
    if (argc > 0)
    {
        std::error_code error;

        std::filesystem::path exePath =
            std::filesystem::absolute(argv[0], error).parent_path();

        if (!error && !exePath.empty())
        {
            std::filesystem::current_path(exePath, error);
        }
    }

    std::cout << "Working directory: "
              << std::filesystem::current_path()
              << std::endl;

    // --------------------------------------------------
    // Initialize GLFW
    // --------------------------------------------------

    if (!glfwInit())
    {
        std::cerr << "Failed to initialize GLFW." << std::endl;
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_DEPTH_BITS, 24);

    GLFWwindow* window = glfwCreateWindow(
        WINDOW_WIDTH,
        WINDOW_HEIGHT,
        LECTURE_TITLE,
        nullptr,
        nullptr
    );

    if (!window)
    {
        std::cerr << "Failed to create GLFW window." << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    glfwSetFramebufferSizeCallback(window, windowResizeCallback);
    glfwSetCursorPosCallback(window, mouseCallback);

    // Capture mouse for free camera rotation
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    // --------------------------------------------------
    // Initialize GLAD
    // --------------------------------------------------

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cerr << "Failed to initialize GLAD." << std::endl;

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

    glViewport(0, 0, framebufferWidth, framebufferHeight);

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
    // Create OpenGL objects inside this scope
    // They will be destroyed before the window closes.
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
            std::cerr << "Skybox shader failed to load."
                      << std::endl;
        }
        else if (modelShader.getError())
        {
            std::cerr << "Model shader failed to load."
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

            std::cout << "\nChecking skybox images...\n";

            bool allImagesFound = true;

            for (const std::string& face : skyboxFaces)
            {
                if (std::filesystem::exists(face))
                {
                    std::cout << "[FOUND] "
                              << face << std::endl;
                }
                else
                {
                    std::cerr << "[MISSING] "
                              << face << std::endl;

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
                    double currentFrameTime = glfwGetTime();

                    float deltaTime = static_cast<float>(
                        currentFrameTime - lastFrameTime
                    );

                    lastFrameTime = currentFrameTime;

                    // Prevent large movement jumps
                    deltaTime = glm::min(deltaTime, 0.05f);

                    glfwPollEvents();

                    // Camera input
                    processInput(window, deltaTime);

                    // Update viewport and projection
                    glfwGetFramebufferSize(
                        window,
                        &framebufferWidth,
                        &framebufferHeight
                    );

                    if (framebufferWidth > 0 &&
                        framebufferHeight > 0)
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

                    // Clear screen
                    glClear(
                        GL_COLOR_BUFFER_BIT |
                        GL_DEPTH_BUFFER_BIT
                    );

                    // Draw skybox first
                    skybox.draw(
                        viewMatrix,
                        projectionMatrix
                    );

                    // Draw terrain after skybox
                    terrain.draw(
                        modelProgram,
                        viewMatrix,
                        projectionMatrix,
                        camera.getPosition()
                    );

                    glfwSwapBuffers(window);
                }
            }
            else
            {
                std::cerr << "Cannot start: Skybox images are missing."
                          << std::endl;
            }
        }

        // At this point:
        // Terrain, Skybox, modelShader and skyboxShader
        // are destroyed automatically while OpenGL context is alive.
    }

    // --------------------------------------------------
    // Shutdown
    // --------------------------------------------------

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}

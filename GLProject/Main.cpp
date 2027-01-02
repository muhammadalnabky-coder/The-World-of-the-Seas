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
#include "MarineLab/MarineLab.h"
#include "Objects/Laboratory.h"
#include "Objects/Submarine.h"

Camera camera;

bool firstMouse = true;

double lastMouseX = WINDOW_WIDTH / 2.0;
double lastMouseY = WINDOW_HEIGHT / 2.0;

void windowResizeCallback(
    GLFWwindow* window,
    int width,
    int height
)
{
    glViewport(0, 0, width, height);
}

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

void processInput(
    GLFWwindow* window,
    float deltaTime,
    MarineLab& marineLab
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

    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
        camera.moveUp(deltaTime);

    if (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS)
        camera.moveDown(deltaTime);
    
    if (glfwGetKey(window, GLFW_KEY_B) == GLFW_PRESS)
    {
        camera.printPosition();
    }

    if (glfwGetKey(window, GLFW_KEY_O) == GLFW_PRESS)
    {
        marineLab.openDoors();
    }

    if (glfwGetKey(window, GLFW_KEY_C) == GLFW_PRESS)
    {
        marineLab.closeDoors();
    }
    
}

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

int main(int argc, char* argv[])
{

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

    {

        ShaderProgram skyboxShader(
            "Shaders/skybox.vert",
            "Shaders/skybox.frag"
        );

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

                Skybox skybox(
                    skyboxFaces,
                    skyboxShader.getProgram()
                );

                Terrain terrain;

                GLuint modelProgram =
                    modelShader.getProgram();

                Currents currents;
                Fish fish;
                Bubbles bubbles;

                glUseProgram(modelProgram);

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

                Rocks rocks;
                Cliff cliff;
                Seaweed seaweed;
                Submarine submarine;
                MarineLab marineLab;
                marineLab.build(-1.0f);
                camera.setMarineLab(&marineLab);
                Laboratory laboratory;
                laboratory.build(marineLab);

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
                        deltaTime,
                        marineLab
                    );

                    camera.updateActionMovement(
                        deltaTime
                    );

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

                    glm::mat4 viewMatrix =
                        camera.getViewMatrix();

                    glm::vec3 cameraPosition =
                        camera.getPosition();

                    glClear(
                        GL_COLOR_BUFFER_BIT |
                        GL_DEPTH_BUFFER_BIT
                    );

                    skybox.draw(
                        viewMatrix,
                        projectionMatrix
                    );

                    terrain.draw(
                        modelProgram,
                        viewMatrix,
                        projectionMatrix,
                        cameraPosition
                    );

                    cliff.draw(
                        modelProgram,
                        viewMatrix,
                        projectionMatrix,
                        cameraPosition
                    );

                    rocks.draw(
                        modelProgram,
                        viewMatrix,
                        projectionMatrix,
                        cameraPosition
                    );

                    submarine.draw(
                        modelProgram,
                        viewMatrix,
                        projectionMatrix,
                        cameraPosition
                    );
                    glUseProgram(modelProgram);
                    glUniformMatrix4fv(glGetUniformLocation(modelProgram, "view"), 1, GL_FALSE, &viewMatrix[0][0]);
                    glUniformMatrix4fv(glGetUniformLocation(modelProgram, "perspective"), 1, GL_FALSE, &projectionMatrix[0][0]);
                    marineLab.update(deltaTime);
                    marineLab.draw(modelProgram);
                    laboratory.drawOpaque(modelProgram);

                    fish.update(deltaTime);
                    currents.update(deltaTime);
                    bubbles.update(deltaTime);

                    seaweed.draw(
                        modelProgram,
                        viewMatrix,
                        projectionMatrix,
                        cameraPosition
                    );

                    currents.draw(
                        modelProgram,
                        viewMatrix,
                        projectionMatrix,
                        cameraPosition
                    );

                    fish.draw(
                        modelProgram,
                        viewMatrix,
                        projectionMatrix,
                        cameraPosition
                    );

                    bubbles.draw(
                        modelProgram,
                        viewMatrix,
                        projectionMatrix,
                        cameraPosition
                    );

                    laboratory.drawTransparent(modelProgram);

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

    glfwDestroyWindow(window);

    glfwTerminate();

    return 0;
} 
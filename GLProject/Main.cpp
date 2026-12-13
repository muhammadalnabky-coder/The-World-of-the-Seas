
#define LECTURE_TITLE "Skybox Test"
#define WINDOW_HEIGHT 720
#define WINDOW_WIDTH 1280

#include "libs/glad_loader_docs.h"
#include <GLFW/glfw3.h>

// Dear ImGui
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>

#include <filesystem>
#include <iostream>
#include <vector>
#include <string>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <algorithm>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include "Skybox.h"
#include "shader_program.h"
#include "textured_model.h"
#include "StreetLights.h"
#include "Obstacle.h"
#include "Camera.h"
#include "Road.h"
#include "Coin.h"
#include "City.h"


using namespace std;
using namespace glm;
using namespace Assimp;


// --------------------------------------------------
// Window resize callback
// --------------------------------------------------

void windowResizeCallback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}


// --------------------------------------------------
// Load a 2D texture
// --------------------------------------------------

GLuint generateTexture(const char* imagePath)
{
    int width = 0;
    int height = 0;
    int nrChannels = 0;

    unsigned char* data = stbi_load(
        imagePath,
        &width,
        &height,
        &nrChannels,
        0
    );

    if (!data)
    {
        cerr << "Failed to load texture: "
             << imagePath << endl;
        return 0;
    }

    GLenum format = GL_RGB;

    if (nrChannels == 1)
        format = GL_RED;
    else if (nrChannels == 2)
        format = GL_RG;
    else if (nrChannels == 4)
        format = GL_RGBA;

    GLuint texture = 0;

    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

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

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        format,
        width,
        height,
        0,
        format,
        GL_UNSIGNED_BYTE,
        data
    );

    glGenerateMipmap(GL_TEXTURE_2D);

    stbi_image_free(data);

    glBindTexture(GL_TEXTURE_2D, 0);

    return texture;
}


GLuint generateSidewalkTexture()
{
    const int textureSize = 256;

    vector<unsigned char> pixels(
        textureSize * textureSize * 3
    );

    for (int y = 0; y < textureSize; y++)
    {
        for (int x = 0; x < textureSize; x++)
        {
            // Create alternating rows of paving tiles.
            int tileRow = y / 64;

            int localX =
                (x + (tileRow % 2) * 32) % 64;

            int localY = y % 64;

            // Small lines between concrete tiles.
            bool isGrout =
                (localX < 3 || localY < 3);

            // Deterministic subtle surface variation.
            int noise =
                ((x * 17 + y * 31) % 17) - 8;

            int grayValue;

            if (isGrout)
                grayValue = 100 + noise / 2;
            else
                grayValue = 148 + noise;

            grayValue = std::max(
                0,
                std::min(255, grayValue)
            );

            int index =
                (y * textureSize + x) * 3;

            pixels[index] = (unsigned char)grayValue;
            pixels[index + 1] = (unsigned char)grayValue;
            pixels[index + 2] = (unsigned char)grayValue;
        }
    }

    GLuint texture = 0;

    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_S,
        GL_REPEAT
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_T,
        GL_REPEAT
    );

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

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGB,
        textureSize,
        textureSize,
        0,
        GL_RGB,
        GL_UNSIGNED_BYTE,
        pixels.data()
    );

    glGenerateMipmap(GL_TEXTURE_2D);

    glBindTexture(GL_TEXTURE_2D, 0);

    return texture;
}

Camera camera;

// Mouse camera control
bool firstMouse = true;

double lastMouseX = WINDOW_WIDTH / 2.0;
double lastMouseY = WINDOW_HEIGHT / 2.0;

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

    float xOffset = static_cast<float>(
        xpos - lastMouseX
    );

    float yOffset = static_cast<float>(
        lastMouseY - ypos
    );

    lastMouseX = xpos;
    lastMouseY = ypos;

    camera.rotate(xOffset, yOffset);
}


// --------------------------------------------------
// Load model using Assimp
// --------------------------------------------------

TexturedModel loadModelFromFile(const char* meshPath)
{
    Importer importer;

    const aiScene* scene = importer.ReadFile(
        meshPath,
        aiProcess_Triangulate
    );

    if (!scene || !scene->mMeshes || scene->mNumMeshes == 0)
    {
        cerr << "Failed to load model: "
             << meshPath << endl;

        cerr << importer.GetErrorString() << endl;

        return TexturedModel(
            vector<vec3>(),
            vector<vec2>(),
            vector<vec3>()
        );
    }

    aiMesh* mesh = scene->mMeshes[0];

    vector<vec3> positions;
    vector<vec2> uvs;
    vector<vec3> normals;

    positions.reserve(mesh->mNumFaces * 3);
    uvs.reserve(mesh->mNumFaces * 3);
    normals.reserve(mesh->mNumFaces * 3);

    for (unsigned int i = 0; i < mesh->mNumFaces; ++i)
    {
        const aiFace& face = mesh->mFaces[i];

        for (unsigned int j = 0; j < face.mNumIndices; ++j)
        {
            unsigned int index = face.mIndices[j];

            auto position = mesh->mVertices[index];
            auto normal = mesh->mNormals[index];

            positions.push_back(
                vec3(position.x, position.y, position.z)
            );

            normals.push_back(
                vec3(normal.x, normal.y, normal.z)
            );

            if (mesh->mTextureCoords[0])
            {
                auto uv = mesh->mTextureCoords[0][index];

                uvs.push_back(vec2(uv.x, uv.y));
            }
            else
            {
                uvs.push_back(vec2(0.0f));
            }
        }
    }

    return TexturedModel(positions, uvs, normals);
}


// --------------------------------------------------
// MAIN
// --------------------------------------------------

int main(int argc, char* argv[])
{
    // Set working directory to executable directory.

    if (argc > 0)
    {
        filesystem::path exePath =
            filesystem::canonical(argv[0]).parent_path();

        filesystem::current_path(exePath);
    }

    cout << "Working directory: "
         << filesystem::current_path() << endl;


    // --------------------------------------------------
    // Initialize GLFW
    // --------------------------------------------------

    if (!glfwInit())
    {
        cerr << "Failed to initialize GLFW." << endl;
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
        cerr << "Failed to create GLFW window." << endl;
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

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        cerr << "Failed to initialize GLAD." << endl;

        glfwDestroyWindow(window);
        glfwTerminate();

        return -1;
    }


    // --------------------------------------------------
    // Initialize Dear ImGui
    // --------------------------------------------------

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& imguiIO = ImGui::GetIO();
    imguiIO.IniFilename = nullptr; // Do not create an imgui.ini file.

    ImGui::StyleColorsDark();

    if (!ImGui_ImplGlfw_InitForOpenGL(window, true))
    {
        cerr << "Failed to initialize ImGui GLFW backend." << endl;
        ImGui::DestroyContext();
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    if (!ImGui_ImplOpenGL3_Init("#version 330 core"))
    {
        cerr << "Failed to initialize ImGui OpenGL3 backend." << endl;
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }


    // --------------------------------------------------
    // OpenGL settings
    // --------------------------------------------------

    glViewport(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glEnable(GL_CULL_FACE);

    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);


    // --------------------------------------------------
    // OpenGL resources
    // --------------------------------------------------

    {


        // --------------------------------------------------
        // Load obstacle textures
        // --------------------------------------------------

        GLuint barrierTexture =
            generateTexture("Textures/barrier.png");

        GLuint crateTexture =
            generateTexture("Textures/crate.png");

        GLuint coneTexture =
            generateTexture("Textures/cone.png");

        if (barrierTexture == 0 ||
            crateTexture == 0 ||
            coneTexture == 0)
        {
            cerr << "Failed to load one or more obstacle textures!" << endl;
            return -1;
        }

        cout << "All obstacle textures loaded successfully!" << endl;


        GLuint metalTexture =
            generateTexture("Textures/metal.png");


        if (metalTexture == 0)
        {
            cerr << "Failed to load street light textures!" << endl;
            return -1;
        }


        // --------------------------------------------------
        // Load coin texture
        // --------------------------------------------------

        GLuint coinTexture =
            generateTexture("Textures/coin.png");

        if (coinTexture == 0)
        {
            cerr << "Failed to load coin texture!" << endl;
            return -1;
        }

        cout << "Coin texture loaded successfully!" << endl;


        // --------------------------------------------------
        // Normal shader
        // --------------------------------------------------

        ShaderProgram shaderProgram(
            "shaders/shader.vert",
            "shaders/shader.frag"
        );

        if (shaderProgram.getError())
        {
            cerr << "Normal shader failed." << endl;
            return -1;
        }

        GLuint warmWindowsTexture =
            generateTexture("Textures/Buildings/building_warm_windows.png");

        GLuint blueGlassTexture =
            generateTexture("Textures/Buildings/building_blue_glass_lit.png");

        GLuint darkConcreteTexture =
            generateTexture("Textures/Buildings/building_dark_concrete_lit.png");

        GLuint brickTexture =
            generateTexture("Textures/Buildings/building_brick_lit.png");

        GLuint roofTexture =
            generateTexture("Textures/Buildings/building_roof.png");

            
        if (warmWindowsTexture == 0 ||
            blueGlassTexture == 0 ||
            darkConcreteTexture == 0 ||
            brickTexture == 0 ||
            roofTexture == 0)
        {
            cerr << "Failed to load one or more building textures!" << endl;
            return -1;
        }

        cout << "All building textures loaded successfully!" << endl;


        // --------------------------------------------------
        // Skybox shader
        // --------------------------------------------------

        ShaderProgram skyboxShader(
            "Shaders/skybox.vert",
            "Shaders/skybox.frag"
        );

        if (skyboxShader.getError())
        {
            cerr << "Skybox shader failed." << endl;
            return -1;
        }


        // --------------------------------------------------
        // Cubemap images
        // --------------------------------------------------

        vector<string> skyboxFaces =
        {
            "Textures/Skybox/posx1.jpg",
            "Textures/Skybox/negx1.jpg",
            "Textures/Skybox/posy1.jpg",
            "Textures/Skybox/negy1.jpg",
            "Textures/Skybox/posz1.jpg",
            "Textures/Skybox/negz1.jpg"
        };


        cout << "\nChecking skybox images...\n";

        bool allImagesFound = true;

        for (const string& face : skyboxFaces)
        {
            if (filesystem::exists(face))
            {
                cout << "[FOUND] " << face << endl;
            }
            else
            {
                cout << "[MISSING] " << face << endl;
                allImagesFound = false;
            }
        }

        if (!allImagesFound)
        {
            cerr << "\nSome skybox images are missing.\n";
            return -1;
        }


        // --------------------------------------------------
        // Create Skybox
        // --------------------------------------------------

        Skybox skybox(
            skyboxFaces,
            skyboxShader.getProgram()
        );


        // --------------------------------------------------
        // Road texture
        // --------------------------------------------------

        GLuint roadTexture =
            generateTexture("Textures/road.png");

        if (roadTexture == 0)
        {
            cerr << "Road texture was not loaded!" << endl;
            return -1;
        }

        cout << "Road texture loaded successfully!" << endl;


        // --------------------------------------------------
        // Create Road
        // --------------------------------------------------

        Road road;

        City city(
            warmWindowsTexture,
            blueGlassTexture,
            darkConcreteTexture,
            brickTexture,
            roofTexture
        );

        StreetLights streetLights;

       
         //GLuint sidewalkTexture = generateSidewalkTexture();
        GLuint sidewalkTexture =
            generateTexture("Textures/sidewalk3.png");

            
        if (sidewalkTexture == 0)
        {
            cerr << "Sidewalk texture was not created!" << endl;
            return -1;
        }

        cout << "Sidewalk texture created successfully!" << endl;


        // --------------------------------------------------
        // Random initialization
        // --------------------------------------------------

        srand(static_cast<unsigned int>(time(nullptr)));


        // --------------------------------------------------
        // Create obstacle
        // --------------------------------------------------

        Obstacle obstacle(
            glm::vec3(0.0f, 0.75f, -15.0f),
            glm::vec3(3.2f, 2.5f, 2.0f)
        );


        // --------------------------------------------------
        // Create three coins
        // --------------------------------------------------

        Coin coins[3] =
        {
            Coin(glm::vec3(0.0f, 0.7f, -20.0f)),
            Coin(glm::vec3(0.0f, 0.7f, -24.0f)),
            Coin(glm::vec3(0.0f, 0.7f, -28.0f))
        };

        int coinScore = 0;

        int coinLane = 1;


        // --------------------------------------------------
        // Spawn a new group of coins
        // --------------------------------------------------

        auto spawnCoinGroup = [&]()
        {
            // Get current obstacle position.

            glm::vec3 obstaclePosition =
                obstacle.getPosition();

            // Identify obstacle lane:
            // 0 = Left
            // 1 = Middle
            // 2 = Right

            int obstacleLane;

            if (obstaclePosition.x < -2.0f)
                obstacleLane = 0;
            else if (obstaclePosition.x < 2.0f)
                obstacleLane = 1;
            else
                obstacleLane = 2;


            // Choose a lane different from obstacle lane.

            vector<int> availableLanes;

            for (int lane = 0; lane < 3; lane++)
            {
                if (lane != obstacleLane)
                {
                    availableLanes.push_back(lane);
                }
            }

            coinLane =
                availableLanes[rand() % availableLanes.size()];


            // Convert lane number to X position.

            float coinX =
                (coinLane - 1) * 4.0f;


            // Place coins ahead of player.

            glm::vec3 playerPosition =
                camera.getPosition();

            float firstZ =
                playerPosition.z - 20.0f;


            // Place three coins one after another.

            for (int i = 0; i < 3; i++)
            {
                coins[i].setPosition(
                    glm::vec3(
                        coinX,
                        0.7f,
                        firstZ - (i * 4.0f)
                    )
                );
            }

            cout << "New coin group spawned in lane: "
                 << coinLane << endl;
        };


        // Spawn the first group.

        spawnCoinGroup();


        // --------------------------------------------------
        // Normal shader uniform locations
        // --------------------------------------------------

        GLuint normalProgram =
            shaderProgram.getProgram();

        GLuint modelMatrixLocation =
            glGetUniformLocation(normalProgram, "model");

        GLuint viewMatrixLocation =
            glGetUniformLocation(normalProgram, "view");

        GLuint perspectiveMatrixLocation =
            glGetUniformLocation(normalProgram, "perspective");

        GLuint transparencyLocation =
            glGetUniformLocation(normalProgram, "transparent");

        GLuint whiteColorLocation =
            glGetUniformLocation(normalProgram, "useWhiteColor");

        GLuint textureLocation =
            glGetUniformLocation(normalProgram, "tex");


        // --------------------------------------------------
        // Camera
        // --------------------------------------------------

        mat4 viewMatrix =
            camera.getViewMatrix();


        // --------------------------------------------------
        // Projection
        // --------------------------------------------------

        float fieldOfView =
            radians(45.0f);

        float aspectRatio =
            (float)WINDOW_WIDTH / (float)WINDOW_HEIGHT;

        float nearPlane = 0.1f;
        float farPlane = 600.0f;

        mat4 perspectiveMatrix = perspective(
            fieldOfView,
            aspectRatio,
            nearPlane,
            farPlane
        );


        // --------------------------------------------------
        // Set normal shader uniforms
        // --------------------------------------------------

        glUseProgram(normalProgram);

        glUniform1i(textureLocation, 0);
        glUniform1i(transparencyLocation, 0);
        glUniform1i(whiteColorLocation, 0);

        glUniformMatrix4fv(
            viewMatrixLocation,
            1,
            GL_FALSE,
            value_ptr(viewMatrix)
        );

        glUniformMatrix4fv(
            perspectiveMatrixLocation,
            1,
            GL_FALSE,
            value_ptr(perspectiveMatrix)
        );


        // --------------------------------------------------
        // Main loop
        // --------------------------------------------------

        float angle = 0.0f;

        bool aKeyWasPressed = false;
        bool dKeyWasPressed = false;

        bool spaceKeyWasPressed = false;
        bool ctrlKeyWasPressed = false;

        double lastFrameTime = glfwGetTime();


        // --------------------------------------------------
        // Player Speed Settings
        // --------------------------------------------------

        // Initial player speed
        float initialSpeed = 3.0f;

        // Maximum player speed
        float maximumSpeed = 25.0f;

        // How quickly the player accelerates
        float accelerationRate = 0.8f;

        // Speed variation intensity
        float speedVariation = 0.3f;

        // Time when the game starts
    
        double gameStartTime = glfwGetTime();



        while (!glfwWindowShouldClose(window))
        {
            if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            {
                glfwSetWindowShouldClose(window, true);
            }


            double currentFrameTime = glfwGetTime();

            double deltaTime =
                currentFrameTime - lastFrameTime;

            lastFrameTime = currentFrameTime;

            // Start a new ImGui frame. The HUD is drawn after the 3D scene.
            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplGlfw_NewFrame();
            ImGui::NewFrame();

            // --------------------------------------------------
            // Automatic Player Movement
            // --------------------------------------------------

            float elapsedTime =
                (float)(currentFrameTime - gameStartTime);

            // Calculate the increasing base speed
            float baseSpeed =
                initialSpeed + accelerationRate * elapsedTime;

            // Add smooth speed variation
            float velocity =
                baseSpeed * (1.0f + speedVariation * sin(elapsedTime));

            // Limit the maximum speed
            velocity =std::min(velocity, maximumSpeed);

            // Calculate movement distance
            float movementDistance =
                velocity * (float)deltaTime;

            // Move player forward automatically
            camera.moveForwardDistance(movementDistance);

            // --------------------------------
            // Lane switching
            // --------------------------------

            bool aPressed =
                glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS;

            bool dPressed =
                glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS;


            if (aPressed && !aKeyWasPressed)
            {
                camera.switchLaneLeft();
            }

            if (dPressed && !dKeyWasPressed)
            {
                camera.switchLaneRight();
            }

            aKeyWasPressed = aPressed;
            dKeyWasPressed = dPressed;

            camera.updateLaneMovement((float)deltaTime);

            // --------------------------------
            // Jump and Slide Controls
            // --------------------------------

            bool spacePressed =
                glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;

            bool ctrlPressed =
                glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS;

            // Start jump only when SPACE is pressed for the first time
            if (spacePressed && !spaceKeyWasPressed)
            {
                camera.startJump();
            }

            // Start slide only when CTRL is pressed for the first time
            if (ctrlPressed && !ctrlKeyWasPressed)
            {
                camera.startSlide();
            }

            // Remember previous key states
            spaceKeyWasPressed = spacePressed;
            ctrlKeyWasPressed = ctrlPressed;

            // Update jump and slide animation
            camera.updateActionMovement((float)deltaTime);


            // --------------------------------
            // Get player position
            // --------------------------------

            glm::vec3 playerPosition =
                camera.getPosition();


            // --------------------------------
            // Update coins and check collection
            // --------------------------------

            for (int i = 0; i < 3; i++)
            {
                if (coins[i].update(playerPosition))
                {
                    coinScore++;

                    cout << "Coins collected: "
                         << coinScore << endl;
                }
            }


            // --------------------------------
            // Check if all coins disappeared
            // --------------------------------

            bool groupFinished = true;

            for (int i = 0; i < 3; i++)
            {
                if (coins[i].isActive())
                {
                    groupFinished = false;
                    break;
                }
            }

            if (groupFinished)
            {
                spawnCoinGroup();
            }


            // --------------------------------
            // Obstacle respawn system
            // ----------------------------------------------------------------

            glm::vec3 obstaclePosition = obstacle.getPosition();

            if (playerPosition.z < obstaclePosition.z - 0.5f)
            {
                int currentLane;

                if (obstaclePosition.x < -2.0f)
                    currentLane = 0;
                else if (obstaclePosition.x < 2.0f)
                    currentLane = 1;
                else
                    currentLane = 2;

                // Choose a different lane.
                int nextLane = (currentLane + 1 + (rand() % 2)) % 3;

                float nextX = (nextLane - 1) * 4.0f;

                float nextDistance = 25.0f + (rand() % 16);

                float nextZ = playerPosition.z - nextDistance;

                obstacle.setPosition(
                    glm::vec3(nextX, -0.25f, nextZ)
                );

                // Choose one of four obstacle types.
                int nextType = rand() % 4;

                obstacle.setType(nextType);

                switch (nextType)
                {
                    case 0:
                        cout << "New obstacle: Barrier" << endl;
                        break;

                    case 1:
                        cout << "New obstacle: Crate" << endl;
                        break;

                    case 2:
                        cout << "New obstacle: Cone" << endl;
                        break;

                    case 3:
                        cout << "New obstacle: Overhead Barrier (SLIDE)" << endl;
                        break;
                }
            }


            // --------------------------------
            // Update camera view matrix
            // --------------------------------

            viewMatrix =
                camera.getViewMatrix();


            // --------------------------------
            // Clear buffers
            // --------------------------------

            glClear(
                GL_COLOR_BUFFER_BIT |
                GL_DEPTH_BUFFER_BIT
            );


            // --------------------------------------------------
            // 1. Draw Skybox
            // --------------------------------------------------

            skybox.draw(
                viewMatrix,
                perspectiveMatrix
            );


            // --------------------------------------------------
            // 2. Switch back to normal shader
            // --------------------------------------------------

            glUseProgram(normalProgram);

            glUniformMatrix4fv(
                viewMatrixLocation,
                1,
                GL_FALSE,
                value_ptr(viewMatrix)
            );


            
            // --------------------------------------------------
            // 3. Draw repeating Road
            // --------------------------------------------------

            glUniform1i(transparencyLocation, 0);
            glUniform1i(whiteColorLocation, 0);

            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, roadTexture);

            road.drawRoad(
                playerPosition.z,
                modelMatrixLocation
            );


            // --------------------------------------------------
            // Draw sidewalks and raised curbs
            // --------------------------------------------------

            glUniform1i(whiteColorLocation, 0);

            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, sidewalkTexture);

            // Draw both sidewalks
            road.drawSidewalks(
                playerPosition.z,
                modelMatrixLocation
            );

            // Draw the raised stone edges
            road.drawCurbs(
                playerPosition.z,
                modelMatrixLocation
            );

            // --------------------------------------------------
            // Draw repeating city buildings
            // --------------------------------------------------

            city.draw(
                playerPosition.z,
                modelMatrixLocation
            );

            // --------------------------------------------------
            // Draw street lights
            // --------------------------------------------------

            streetLights.draw(
                playerPosition.z,
                modelMatrixLocation,
                metalTexture
            );

            // Restore road texture for the next frame
            glBindTexture(GL_TEXTURE_2D, roadTexture);



            // --------------------------------------------------
            // 4. Draw repeating white lane lines
            // --------------------------------------------------

            glUniform1i(whiteColorLocation, 1);

            road.drawLines(
                playerPosition.z,
                modelMatrixLocation
            );

            glUniform1i(whiteColorLocation, 0);

            // --------------------------------------------------
            // 5. Draw obstacle
            // --------------------------------------------------

            glUniform1i(whiteColorLocation, 0);

            GLuint currentObstacleTexture = 0;

            switch (obstacle.getType())
            {
                case 0:
                    currentObstacleTexture = barrierTexture;
                    break;

                case 1:
                    currentObstacleTexture = crateTexture;
                    break;

                case 2:
                    currentObstacleTexture = coneTexture;
                    break;

                case 3:
                    // Reuse barrier texture for overhead obstacle.
                    currentObstacleTexture = barrierTexture;
                    break;

                default:
                    currentObstacleTexture = barrierTexture;
                    break;
            }

            glActiveTexture(GL_TEXTURE0);

            glBindTexture(
                GL_TEXTURE_2D,
                currentObstacleTexture
            );

            obstacle.draw(modelMatrixLocation);


            // --------------------------------------------------
            // 6. Draw coins using coin texture
            // --------------------------------------------------

            glUniform1i(whiteColorLocation, 0);
            glUniform1i(transparencyLocation, 0);

            // Bind coin texture
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, coinTexture);

            // Get the unlit texture uniform location
            GLint unlitTextureLocation =
                glGetUniformLocation(normalProgram, "useUnlitTexture");

            // Disable lighting for coins
            glUniform1i(unlitTextureLocation, GL_TRUE);

            // Coins are two-sided disks
            glDisable(GL_CULL_FACE);

            // Draw all three coins
            for (int i = 0; i < 3; i++)
            {
                coins[i].draw(
                    modelMatrixLocation,
                    (float)currentFrameTime
                );
            }

            // Restore face culling
            glEnable(GL_CULL_FACE);

            // Restore normal lighting for other objects
            glUniform1i(unlitTextureLocation, GL_FALSE);

            // --------------------------------------------------
            // Draw coin counter (2D HUD) using Dear ImGui
            // --------------------------------------------------

            ImGuiWindowFlags coinHudFlags =
                ImGuiWindowFlags_NoDecoration |
                ImGuiWindowFlags_AlwaysAutoResize |
                ImGuiWindowFlags_NoSavedSettings |
                ImGuiWindowFlags_NoFocusOnAppearing |
                ImGuiWindowFlags_NoNav;

            // Keep the counter near the upper-left corner of the window.
            ImGui::SetNextWindowPos(ImVec2(20.0f, 20.0f), ImGuiCond_Always);
            ImGui::SetNextWindowBgAlpha(0.80f);

            if (ImGui::Begin("Coin Counter", nullptr, coinHudFlags))
            {
                ImGui::TextUnformatted("COINS");
                ImGui::SameLine(0.0f, 12.0f);
                ImGui::TextColored(
                    ImVec4(1.0f, 0.82f, 0.20f, 1.0f),
                    "%d",
                    coinScore
                );
            }
            ImGui::End();

            // Render the ImGui draw data over the 3D scene.
            ImGui::Render();
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());


            // --------------------------------------------------
            // Display frame
            // --------------------------------------------------

            glfwSwapBuffers(window);
            glfwPollEvents();
        }


        // --------------------------------------------------
        // Shutdown Dear ImGui while the OpenGL context is still active
        // --------------------------------------------------

        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();


        // --------------------------------------------------
        // Release manually created textures
        // --------------------------------------------------

        if (roadTexture != 0)
            glDeleteTextures(1, &roadTexture);

        if (sidewalkTexture != 0)
            glDeleteTextures(1, &sidewalkTexture);

        if (coinTexture != 0)
            glDeleteTextures(1, &coinTexture);

        if (barrierTexture != 0)
            glDeleteTextures(1, &barrierTexture);

        if (crateTexture != 0)
            glDeleteTextures(1, &crateTexture);

        if (coneTexture != 0)
            glDeleteTextures(1, &coneTexture);

        if (metalTexture != 0)
            glDeleteTextures(1, &metalTexture);


    } // OpenGL objects are destroyed before GLFW termination.


    // --------------------------------------------------
    // Terminate GLFW
    // --------------------------------------------------

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
    }
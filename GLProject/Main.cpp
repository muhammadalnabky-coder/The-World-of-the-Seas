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
#include"houses.h"
#include "Cylinder.h"
#include "rocket.h"
// --------------------------------------------------
// Global camera and mouse state
// --------------------------------------------------

Camera camera;

bool firstMouse = true;

double lastMouseX = WINDOW_WIDTH / 2.0;
double lastMouseY = WINDOW_HEIGHT / 2.0;
bool launche = false;
vector <bsphere> bs_walls ; 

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



void draw_house(GLuint sh , glm::vec3 pos , glm::vec3 scale){
Box base_wall(pos , scale , glm::vec4(0.0f,0.0f,0.0f,1.0f));
Box same_wall(glm::vec3(pos.x , pos.y , pos.z + 20 ) , scale , glm::vec4(0.0f,0.0f,0.0f,1.0f));
Box left(glm::vec3(pos.x - (scale.x/2) , pos.y , pos.z  + 10.0f) , glm::vec3( 20.0f, 4.0f, 0.8f) , glm::vec4(0.0f,0.0f,0.0f,1.0f));


Box right(glm::vec3(pos.x + 5.0f , pos.y , pos.z + 10.0f ) , glm::vec3(20.0f, 4.0f, 0.8f) , glm::vec4(0.0f,0.0f,0.0f,1.0f));
Box right_1(glm::vec3(right.getpos().x , right.getpos().y , pos.z + 4.5f), glm::vec3(9.0f, 4.0f, 0.8f) , glm::vec4(0.0f,0.0f,0.0f,1.0f));
Box right_2(glm::vec3(right.getpos().x , right.getpos().y , pos.z + 11.0f + 4.5f), glm::vec3(9.0f, 4.0f, 0.8f) , glm::vec4(0.0f,0.0f,0.0f,1.0f));
right_1.rotate(glm::vec3(0.0f,90.0f,0.0f));
right_2.rotate(glm::vec3(0.0f,90.0f,0.0f));
Box door(glm::vec3(right_1.getpos().x, right_2.getpos().y , pos.z + 5.5f + 4.5f), glm::vec3(2.0f, 4.0f, 0.3f) );
GLuint tex =  door.loadTexture("./Textures/R.jpg");
door.setTexture(tex);

door.rotate(glm::vec3(0.0f,90.0f,0.0f));
right.rotate(glm::vec3(0.0f,90.0f,0.0f));
left.rotate(glm::vec3(0.0f,90.0f,0.0f));
base_wall.draw(sh);
same_wall.draw(sh);
left.draw(sh);
right_1.draw(sh);
right_2.draw(sh);
door.draw(sh);
Box body (glm::vec3(0.5f,2.5f,- 10.0f) ,glm::vec3(1.2f,1.0f , 0.4f) );
// GLuint tex2 =  body.loadTexture("./Textures/body.jpg");
// body.setTexture(tex2);

body.draw(sh);


}

void draw_spongeboob(GLuint sh ){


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

// --------------------------------------------------
// Keyboard camera control
// --------------------------------------------------

bool checkcoll(Rocks &rocks , rocket &rocket){

for (bsphere bb : rocks.b)
{
    if(camera.b.iscoll(camera.b , bb )){
        return true ;
    }
}
if (camera.b.iscoll(camera.b , rocket.bsphe)){return true ;}
return false;
}


void processInput(
    GLFWwindow* window,
    float deltaTime,
    Rocks &rocks,
    rocket &rocket
)
{
    glm::vec3 prevpo = camera.getPosition();
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
               

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS){
        camera.moveForwardDistance(5.0f * deltaTime);
          if(checkcoll(rocks, rocket)) {camera.setPosition(prevpo);}
    }
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS){
        camera.moveForwardDistance(-5.0f * deltaTime);
         if(checkcoll(rocks, rocket)) {camera.setPosition(prevpo);}

    }
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS){
        camera.moveLeft(deltaTime);
          if(checkcoll(rocks, rocket)) {camera.setPosition(prevpo);}

    }
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS){
        camera.moveRight(deltaTime);
          if(checkcoll(rocks, rocket)) {camera.setPosition(prevpo);}


    }
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
        camera.lookUp(deltaTime);

    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
        camera.lookDown(deltaTime);
        
  if (glfwGetKey(window, GLFW_KEY_P) == GLFW_PRESS)
        cout<<" x = "<<prevpo.x << " y = "<<prevpo.y << "z = "<<prevpo.z<<endl;

if (glfwGetKey(window, (GLFW_KEY_K)) == GLFW_PRESS  && !launche){
       rocket.angel+=0.5f ;
       cout<< "angel "<<rocket.angel;
        rocket.update();  
                }

               
             if (glfwGetKey(window, GLFW_KEY_J ) == GLFW_PRESS && ! launche){
       rocket.angel+=-0.5f ;
       cout<< "angel "<<rocket.angel;
        rocket.update();  
                }

              if (glfwGetKey(window, GLFW_KEY_L) == GLFW_PRESS){
                       launche =true ;
                } 
                
                 if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS){
                       launche =false;
                       rocket.reset();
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

                rocket rocket(glm::vec3(42.481f , 1.71011f , 15.4833f)) ; 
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
glEnable(GL_BLEND);
 glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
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
                        rocks,
                        rocket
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
                       rocket.draw(modelProgram);
                     
                     if(launche &&  rocket.body.position.y > 0.5){rocket.launche(deltaTime);}
                     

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
          // draw_house(modelProgram , glm::vec3(-10.0f , 1.5f , 10.0f), glm::vec3(10.0f , 4.0f,0.8f));
           houses h(glm::vec3(-10.0f , 1.5f , 10.0f),glm::vec3(10.0f , 4.0f,0.8f),10.0f);
           h.draw(modelProgram,true );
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

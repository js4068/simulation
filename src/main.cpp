#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "stb_image.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "shader_s.h"
#include "compute_shader.h"
#include "camera.h"

#include <iostream>
#include <random>

// Forward declaration
void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void processInput(GLFWwindow *window);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);

// Settings
// Should ideally be const but I can't be bothered
/*const */unsigned int SCR_WIDTH = 1920;
/*const */unsigned int SCR_HEIGHT = 1080;

// Delta time
float deltaTime = 0.0f; // Time between current frame and last frame
float lastFrame = 0.0f; // Time of last frame
int fCounter = 0; // Frame counter

// Camera & Mouse
Camera camera(glm::vec3(0.0f, 0.0f, 3.0f));
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;

float uMix = 0.5;

// Pause & unpause
bool paused = true;

// Restart
bool restart = false;

int main()
{
    // Initialise GLFW
    glfwInit();
    glfwWindowHint (GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint (GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint (GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // Create a GLFW window
    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "LearnOpenGL", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSwapInterval(0);
    // glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);


    // Initialise GLAD to load all OpenGL function pointers
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialise GLAD" << std::endl;
        return -1;
    }

    
    ComputeShader computeShader("shaders/light/light_ca.comp");
    Shader displayShader("shaders/light/display.vert", "shaders/light/display.frag");
    
    float scale = 1.0f;
    const unsigned int TEXTURE_WIDTH = (unsigned int)(SCR_WIDTH / scale), TEXTURE_HEIGHT = (unsigned int)(SCR_HEIGHT / scale);

    // Seed with a gaussian * sine wave
    std::vector<float> seedData(TEXTURE_WIDTH * TEXTURE_HEIGHT * 4, 0.0f);
    float minDimension = std::min(TEXTURE_WIDTH, TEXTURE_HEIGHT);
    float radius = 0.1f * minDimension;
    float sigma = radius / 3.0f; // faded to ~0 at radius
    float wavelength = radius * 2.0f / 40.0f;   // tune to taste
    glm::vec2 center = { TEXTURE_WIDTH / 2.0f, TEXTURE_HEIGHT / 2.0f };

    for (int y = 0; y < TEXTURE_HEIGHT; y++) {
        for (int x = 0; x < TEXTURE_WIDTH; x++) {
            int idx = (y * TEXTURE_WIDTH + x) * 4;
            float dx = x - center.x;
            float dy = y - center.y;

            float gaussian  = std::exp(-(dx*dx + dy*dy) / (2.0f * sigma*sigma));
            float cosine    = std::cos(2.0f * glm::pi<float>() * dx / wavelength);
            float sine      = std::sin(2.0f * glm::pi<float>() * dx / wavelength);
            float amplitude = 20.0f; // tune to taste

            // Squircle
            // float newShape = (std::pow(dx, 4.0f) + std::pow(dy, 4.0f) < radius * radius * 3000.0f) ? 1.0f : 0.0f;

            // Rectangle
            // float rectangle = dx < (radius * 0.15f) && dx > (-radius * 0.15f) && dy < radius && dy > -radius ? 1.0f : 0.0f;

            // float mass = (glm::sqrt((TEXTURE_WIDTH - pos.x) * (TEXTURE_WIDTH - pos.x) + (TEXTURE_HEIGHT - pos.y) * (TEXTURE_HEIGHT - pos.y)) <= minDimension * 0.2) ? 2.0f : 1.0f;
            // float mass = x > 0.75f * TEXTURE_WIDTH ? 5.8564f : 1.0f;
            // Set mass to 2.0 in a circle centred on the right edge with radius 0.2 * minDimension, otherwise 1.0
            float mass = (glm::sqrt((TEXTURE_WIDTH * 0.75f - x) * (TEXTURE_WIDTH * 0.75f - x) + (TEXTURE_HEIGHT * 0.4f - y) * (TEXTURE_HEIGHT * 0.4f - y)) <= minDimension * 0.2f) ? 2.0f : 1.0f;

            seedData[idx + 0] = cosine * gaussian * amplitude; // height
            // seedData[idx + 0] = rectangle * cosine * amplitude; // height
            seedData[idx + 1] = sine * gaussian * amplitude;            // velocity
            seedData[idx + 2] = mass;            // mass
            seedData[idx + 3] = 0.0f;

            // PREFACE: The answer to the following question is not that velocity is not used to calculate height in the compute shader
        }
    }

    // --- Two textures for ping-pong ---
    GLuint textures[2];
    glGenTextures(2, textures);
    for (int i = 0; i < 2; i++) {
        glBindTexture(GL_TEXTURE_2D, textures[i]);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        // r8: one float channel, 0.0 = dead, 1.0 = alive
        // Cells will display as red — use GL_RGBA8 + imageStore(rgba) if you want greyscale
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, TEXTURE_WIDTH, TEXTURE_HEIGHT,
                     0, GL_RGBA, GL_FLOAT, i == 0 ? seedData.data() : nullptr);
    }
    int readIdx = 0, writeIdx = 1;

    // --- Dummy VAO for rendering fullscreen triangle ---
    GLuint dummyVAO;
    glGenVertexArrays(1, &dummyVAO);
    glClear(GL_COLOR_BUFFER_BIT);
    displayShader.use();
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textures[writeIdx]);
    displayShader.setInt("tex", 0);
    glBindVertexArray(dummyVAO); // add this
    glDrawArrays(GL_TRIANGLES, 0, 3);


    // Render loop
    while (!glfwWindowShouldClose(window))
    {
        // Timing
        float currentFrame = glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;
        if (fCounter > 500)
        {
            std::cout << "FPS: " << 1 / deltaTime << std::endl;
            fCounter = 0;
        }
        else fCounter++;

        // Input
        processInput(window);
        

        if (restart)
        {
            glBindTexture(GL_TEXTURE_2D, textures[0]);
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, TEXTURE_WIDTH, TEXTURE_HEIGHT,
                            GL_RGBA, GL_FLOAT, seedData.data());
            glBindTexture(GL_TEXTURE_2D, textures[1]);
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, TEXTURE_WIDTH, TEXTURE_HEIGHT,
                            GL_RGBA, GL_FLOAT, nullptr); // clear write texture

            readIdx = 0;
            writeIdx = 1;
            paused = true;
            restart = false;
        }


        if (!paused)
        {
            computeShader.use();
            glBindImageTexture(0, textures[readIdx],  0, GL_FALSE, 0, GL_READ_ONLY,  GL_RGBA32F);
            glBindImageTexture(1, textures[writeIdx], 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);
            glDispatchCompute((TEXTURE_WIDTH + 15) / 16, (TEXTURE_HEIGHT + 15) / 16, 1);
            glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT);
            std::swap(readIdx, writeIdx);
        }

        
        glClear(GL_COLOR_BUFFER_BIT);
        displayShader.use();
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, textures[readIdx]);
        displayShader.setVec2("resolution", glm::vec2(SCR_WIDTH, SCR_HEIGHT));
        displayShader.setInt("tex", 0);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        glfwSwapBuffers(window);
        glfwPollEvents();


        
    }

    // Clean up all resources and properly exit the application
    glfwTerminate();
    return 0;
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
    camera.ProcessMouseScroll(static_cast<float>(yoffset));
}

void mouse_callback(GLFWwindow* window, double xposIn, double yposIn)
{
    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);

    if (firstMouse)
    {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos; // reversed: y ranges bottom to top
    lastX = xpos;
    lastY = ypos;

    camera.ProcessMouseMovement(xoffset, yoffset);
}

// Process all input: query GLFW whether relevant keys are pressed/released this frame and react accordingly
void processInput(GLFWwindow *window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) glfwSetWindowShouldClose(window, true);
    // if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) uMix += 0.001;
    // if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) uMix -= 0.001;
    // const float cameraSpeed = 2.5f * deltaTime; // adjust accordingly
    // if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
    //     camera.ProcessKeyboard(FORWARD, deltaTime);
    // if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
    //     camera.ProcessKeyboard(BACKWARD, deltaTime);
    // if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
    //     camera.ProcessKeyboard(LEFT, deltaTime);
    // if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
    //     camera.ProcessKeyboard(RIGHT, deltaTime);
    // if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
    //     camera.ProcessKeyboard(UP, deltaTime);
    // if (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS)
    //     camera.ProcessKeyboard(DOWN, deltaTime);
    
    
    static bool spaceWasPressed = false;
    bool spaceIsPressed = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
    if (spaceIsPressed && !spaceWasPressed) paused = !paused;
    spaceWasPressed = spaceIsPressed;

    static bool rWasPressed = false;
    bool rIsPressed = glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS;
    if (rIsPressed && !rWasPressed) restart = true;
    rWasPressed = rIsPressed;
}

// GLFW: whenever the window size changed (by OS or user resize) this callback function executes
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    SCR_WIDTH = width;
    SCR_HEIGHT = height;
    glViewport(0, 0, width, height);
}
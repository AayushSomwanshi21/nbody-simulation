#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <vector>
#include <random>
#include <algorithm>
#include "nbody.cuh"
#include <cuda_gl_interop.h>
#include "camera.h"

extern "C"
{
    __declspec(dllexport) unsigned long NvOptimusEnablement = 0x00000001;
}

const char *vertexShaderSrc = R"(
    #version 430 core
    layout(location = 0) in vec3 aPos;

    uniform mat4 uView;
    uniform mat4 uProjection;
    void main() {
        gl_Position = uProjection * uView * vec4(aPos, 1.0);
        gl_PointSize = 8.0;
    }
)";

const char *fragmentShaderSrc = R"(
    #version 430 core
    out vec4 FragColor;

    void main() {

        vec2 coord = gl_PointCoord - vec2(0.5);
        float dist  = length(coord);

        if(dist > 0.5){
            discard;
        }

        float alpha = 1 - smoothstep(0.0, 0.5, dist);
        vec3 glowColor = vec3(0.9, 0.95, 1.0) * alpha;    
        FragColor = vec4(glowColor, alpha);
    }
)";

GLuint compileShader(const char *src, GLenum type)
{

    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);

    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        char log[512];
        glGetShaderInfoLog(shader, 512, nullptr, log);
        std::cerr << "Shader compile error: " << log << std::endl;
    }
    return shader;
}

Camera camera;
bool dragging = false, panning = false;
double lastMouseX = 0.0, lastMouseY = 0.0;

void mouseButtonCallback(GLFWwindow *window, int button, int action, int mods)
{

    if (button == GLFW_MOUSE_BUTTON_LEFT)
    {
        dragging = (action == GLFW_PRESS);
        glfwGetCursorPos(window, &lastMouseX, &lastMouseY);
    }

    if (button == GLFW_MOUSE_BUTTON_RIGHT)
    {
        panning = (action == GLFW_PRESS);
        glfwGetCursorPos(window, &lastMouseX, &lastMouseY);
    }
}

void cursorPosCallback(GLFWwindow *window, double x, double y)
{

    float dx = static_cast<float>(x - lastMouseX);
    float dy = static_cast<float>(y - lastMouseY);

    if (dragging)
    {
        camera.processMouseDrag(dx, dy);
    }

    if (panning)
    {
        camera.processPan(dx, dy);
    }

    lastMouseX = x;
    lastMouseY = y;
}

void scrollCallback(GLFWwindow *window, double xOffset, double yOffset)
{

    camera.processScroll(static_cast<float>(yOffset));
}

int main()
{

    if (!glfwInit())
    {
        std::cerr << "Falied to initialize GLFW" << std::endl;
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow *window = glfwCreateWindow(800, 600, "N Body Simulation", nullptr, nullptr);

    if (!window)
    {
        std::cerr << "Failed to create GLFW Window" << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cerr << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetCursorPosCallback(window, cursorPosCallback);
    glfwSetScrollCallback(window, scrollCallback);

    glEnable(GL_PROGRAM_POINT_SIZE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);

    std::vector<float> vertices;

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<double> dis(-1.0, 1.0);
    int numVertices = 500;
    for (int i = 0; i < numVertices; i++)
    {
        float x = static_cast<float>(dis(gen));
        float y = static_cast<float>(dis(gen));
        vertices.push_back(x);
        vertices.push_back(y);
        vertices.push_back(0.0f);
    }

    GLuint vbo, vao;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_DYNAMIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(0);

    glBindVertexArray(0);
    cudaGraphicsResource *cudaVboResource = registerVBO(vbo);
    initSimulation(numVertices);

    GLuint vertexShader = compileShader(vertexShaderSrc, GL_VERTEX_SHADER);
    GLuint fragmentShader = compileShader(fragmentShaderSrc, GL_FRAGMENT_SHADER);

    GLuint shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    while (!glfwWindowShouldClose(window))
    {
        glfwPollEvents();

        runKernelInterop(cudaVboResource, numVertices);
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(shaderProgram);

        glm::mat4 view = camera.getViewMatrix();
        glm::mat4 projection = camera.getProjectionMatrix(800.0f / 600.0f);

        GLint viewLoc = glGetUniformLocation(shaderProgram, "uView");
        GLint projLoc = glGetUniformLocation(shaderProgram, "uProjection");
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, &view[0][0]);
        glUniformMatrix4fv(projLoc, 1, GL_FALSE, &projection[0][0]);

        glBindVertexArray(vao);
        glDrawArrays(GL_POINTS, 0, numVertices);

        glfwSwapBuffers(window);
    }

    unregisterVBO(cudaVboResource);
    glfwTerminate();
    return 0;
}
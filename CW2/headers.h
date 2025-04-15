



#include "camera.h"
#include "error.h"
#include "file.h"
#include "shader.h"
#include "shadow.h"
#include "casteljau.h"
#include "texture.h"
#include "Utility.h"

//#include "Util.h"


#define DEG2RAD(n)	n*(M_PI/180)


//light direction variable here
glm::vec3 lightDirection = glm::vec3(0.1f, -0.81f, -0.61f);
//glm::vec3 lightPos = glm::vec3(2.f, 6.f, 7.f);

glm::vec3 lightPos = glm::vec3(2.f, 6.f, 7.f);
//glm::vec3 lightPos = glm::vec3(1000.f, -1000.f, 10000.0f);


#define NUM_BUFFERS 5
#define NUM_VAOS 5
GLuint Buffers[NUM_BUFFERS];
GLuint VAOs[NUM_VAOS];

#define WIDTH 1024
#define HEIGHT 768
#define SH_MAP_WIDTH 2048
#define SH_MAP_HEIGHT 2048

#define NEAR_POINT .1f
#define FAR_POINT 10000.f


SCamera Camera;
GLFWwindow* window;
glm::mat4 view;
glm::mat4 projection;
glm::mat4 lightProjection;
glm::mat4 lightView;
glm::mat4 projectedLightSpaceMatrix;

Light Sun;


void SizeCallback(GLFWwindow* window, int w, int h)
{
    glViewport(0, 0, w, h);
}



void processKeyboard(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    float x_offset = 0.f;
    float y_offset = 0.f;
    bool cam_changed = false;

    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) {
        lightDirection = Camera.Front; // you can also update lightPos here if you want
        Sun.dir = Camera.Front; // you can also update lightPos here if you want
        std::cout << "Camera Front Direction ";
        std::cout << Camera.Front.x << "," << Camera.Front.y << "," << Camera.Front.z << std::endl;
        std::cout << "Camera Position ";
        std::cout << Camera.Position.x << "," << Camera.Position.y << "," << Camera.Position.z << std::endl;
    }


    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
    {
        lightDirection = Camera.Front;
        lightPos = Camera.Position;
    }

    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
    {
        x_offset = 0.01f;
        y_offset = 0.f;
        cam_changed = true;
    }

    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
    {
        x_offset = -0.01f;
        y_offset = 0.f;
        cam_changed = true;
    }

    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
    {
        x_offset = 0.f;
        y_offset = 0.01f;
        cam_changed = true;
    }

    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
    {
        x_offset = 0.f;
        y_offset = -0.01f;
        cam_changed = true;
    }

    if (glfwGetKey(window, GLFW_KEY_X) == GLFW_PRESS)
    {
        Sun.updateLightPos(glm::vec3(1, 0, 0));

        std::cout << Sun.pos.x << "," << Sun.pos.y << "," << Sun.pos.z << std::endl;
    }

    if (glfwGetKey(window, GLFW_KEY_Y) == GLFW_PRESS)
    {
        Sun.updateLightPos(glm::vec3(0, 1, 0));
        std::cout << Sun.pos.x << "," << Sun.pos.y << "," << Sun.pos.z << std::endl;
    }

    if (glfwGetKey(window, GLFW_KEY_Z) == GLFW_PRESS)
    {
        Sun.updateLightPos(glm::vec3(0, 0, 1));
        std::cout << Sun.pos.x << "," << Sun.pos.y << "," << Sun.pos.z << std::endl;
    }

    // Handle camera zoom in (R key)
    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS)
    {
        cam_dist -= 0.1f; // Move camera closer
        if (cam_dist < 0.1f) cam_dist = 0.1f; // Prevent getting too close
        cam_changed = true;
    }

    // Handle camera zoom out (F key)
    if (glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS)
    {
        cam_dist += 0.1f; // Move camera farther
        if (cam_dist < 0.1f) cam_dist = 0.1f; // Prevent getting too close
        cam_changed = true;
        //std::cout << cam_dist << std::endl;
    }


    if (cam_changed)
    {
        MoveAndOrientCamera(Camera, glm::vec3(0.f, 0.f, 0.f), cam_dist, x_offset, y_offset);
        //updateCameraPosition(glm::vec3(x_offset, y_offset, cam_dist), Camera);
    }
}

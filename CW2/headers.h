



#include "camera.h"
#include "error.h"
#include "file.h"
#include "shader.h"
#include "shadow.h"
#include "casteljau.h"
#include "texture.h"
#include "Utility.h"



#define DEG2RAD(n)	n*(M_PI/180)


//light direction variable here
//glm::vec3 lightDirection = glm::vec3(0.1f, -0.81f, -0.61f);
//glm::vec3 lightPos = glm::vec3(2.f, 6.f, 7.f);

//glm::vec3 lightPos = glm::vec3(2.f, 6.f, 7.f);
//glm::vec3 lightPos = glm::vec3(1000.f, -1000.f, 10000.0f);



#define WIDTH 1024
#define HEIGHT 768
#define SH_MAP_WIDTH 1024
#define SH_MAP_HEIGHT 1024

#define NEAR_POINT .1f
#define FAR_POINT 10000.f
#define KEYBOARD_SPEED 0.1f 
#define CAMERA_SPEED 1.f
#define PERSPECTIVE_ANGLE 90.f
constexpr float CUBE_MAP_FAR_PLANE = 2000.f;
constexpr float CUBE_MAP_NEAR_PLANE = 1.f;


SCamera Camera;
GLFWwindow* window;
glm::mat4 view;
glm::mat4 projection;
//glm::mat4 lightProjection;
//glm::mat4 lightView;
//glm::mat4 projectedLightSpaceMatrix;

bool initialMouse = true;
float lastX = (float)WIDTH / 2.0;
float lastY = (float)HEIGHT / 2.0;

//Light Sun;
Light BulbLight;
Light MoonLight;

void SizeCallback(GLFWwindow* window, int w, int h)
{
    glViewport(0, 0, w, h);
}


void mouseClickCallback(GLFWwindow* window, int button, int action, int mods)
{
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        double xpos, ypos;
        glfwGetCursorPos(window, &xpos, &ypos); // Get screen-space position

        // Convert to Normalized Device Coordinates (NDC)
        float ndcX = (2.0f * xpos) / WIDTH - 1.0f;
        float ndcY = 1.0f - (2.0f * ypos) / HEIGHT; // Y is flipped

        // NDC depth (assuming Z = -1 for near plane)
        glm::vec4 ndcPos = glm::vec4(ndcX, ndcY, -1.0, 1.0);

        // Convert to View-Space by applying inverse projection
        glm::vec4 viewPos = glm::inverse(projection) * ndcPos;
        viewPos /= viewPos.w; // Perspective divide

        std::cout << "View-Space Click Position: X = " << viewPos.x
            << ", Y = " << viewPos.y
            << ", Z = " << viewPos.z << std::endl;
    }
}


void mouseCallBack(GLFWwindow* window, double xIn, double yIn)
{

    float xpos = static_cast<float>(xIn);
    float ypos = static_cast<float>(yIn);
    if (initialMouse)
    {
        lastX = xpos;
        lastY = ypos;
        initialMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos; // reversed since y-coordinates go from bottom to top

    lastX = xpos;
    lastY = ypos;

    mouse = true;
    MoveAndOrientCamera(Camera, glm::vec3(0.f), cam_dist, xoffset, yoffset);
    mouse = false;
}

void setupMouseClickProcessing(GLFWwindow* window)
{
    glfwSetMouseButtonCallback(window, mouseClickCallback);
}

void processKeyboard(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    float x_offset = 0.f;
    float y_offset = 0.f;
    bool cam_changed = false;

    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) {
        //lightDirection = Camera.Front; // you can also update lightPos here if you want
        /*Sun.dir = Camera.Front; // you can also update lightPos here if you want
        std::cout << "Camera Front Direction ";
        std::cout << Camera.Front.x << "," << Camera.Front.y << "," << Camera.Front.z << std::endl;
        std::cout << "Camera Position ";
        std::cout << Camera.Position.x << "," << Camera.Position.y << "," << Camera.Position.z << std::endl;*/
    }


    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
    {
        //Sun.dir = Camera.Front;
        //Sun.pos = Camera.Position;
    }

    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
    {
        x_offset = KEYBOARD_SPEED;
        y_offset = 0.f;
        cam_changed = true;
    }

    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
    {
        x_offset = -KEYBOARD_SPEED;
        y_offset = 0.f;
        cam_changed = true;
    }

    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
    {
        x_offset = 0.f;
        y_offset = KEYBOARD_SPEED;
        cam_changed = true;
    }

    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
    {
        x_offset = 0.f;
        y_offset = -KEYBOARD_SPEED;
        cam_changed = true;
    }

    if (glfwGetKey(window, GLFW_KEY_X) == GLFW_PRESS)
    {
        //Sun.updateLightPos(glm::vec3(1, 0, 0));

        //std::cout << Sun.pos.x << "," << Sun.pos.y << "," << Sun.pos.z << std::endl;
    }

    if (glfwGetKey(window, GLFW_KEY_Y) == GLFW_PRESS)
    {
        //Sun.updateLightPos(glm::vec3(0, 1, 0));
        //std::cout << Sun.pos.x << "," << Sun.pos.y << "," << Sun.pos.z << std::endl;
    }

    if (glfwGetKey(window, GLFW_KEY_Z) == GLFW_PRESS)
    {
        //Sun.updateLightPos(glm::vec3(0, 0, 1));
        //std::cout << Sun.pos.x << "," << Sun.pos.y << "," << Sun.pos.z << std::endl;
    }

    // Handle camera zoom in (R key)
    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS)
    {
        cam_dist -= CAMERA_SPEED; // Move camera closer
        if (cam_dist < CAMERA_SPEED) cam_dist = CAMERA_SPEED; // Prevent getting too close
        cam_changed = true;
    }

    // Handle camera zoom out (F key)
    if (glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS)
    {
        cam_dist += CAMERA_SPEED; // Move camera farther
        if (cam_dist < CAMERA_SPEED) cam_dist = CAMERA_SPEED; // Prevent getting too close
        cam_changed = true;
        //std::cout << cam_dist << std::endl;
    }


    if (cam_changed)
    {
        MoveAndOrientCamera(Camera, glm::vec3(0.f, 0.f, 0.f), cam_dist, x_offset, y_offset);
        //updateCameraPosition(glm::vec3(x_offset, y_offset, cam_dist), Camera);
    }
}


glm::mat4 getViewMatrices(SCamera& in)
{
    return glm::lookAt(in.Position, in.Position + in.Front, in.Up);
}

glm::mat4 getProjectionMatrix(SCamera& in)
{
    return glm::perspective(glm::radians(PERSPECTIVE_ANGLE), (float)WIDTH / (float)HEIGHT, NEAR_POINT, FAR_POINT);

}

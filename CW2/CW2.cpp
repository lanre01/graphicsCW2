#define _USE_MATH_DEFINES 
#include <iostream>

#include <GL/gl3w.h>
#include "PerlinNoise.hpp"
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>
#include <cstdlib>
#include <array>  
#include <iostream>

#include "headers.h"





void renderWithShadow(unsigned int program, ShadowStruct shadow,
    glm::mat4 projectedLightSpaceMatrix)
{
    glViewport(0, 0, WIDTH, HEIGHT);

    static const GLfloat bgd[] = { .8f, .8f, .8f, 1.f };
    glClearBufferfv(GL_COLOR, 0, bgd);
    glClear(GL_DEPTH_BUFFER_BIT);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    glUseProgram(program);

    glBindTexture(GL_TEXTURE_2D, shadow.Texture);

    glUniformMatrix4fv(glGetUniformLocation(program, "projectedLightSpaceMatrix"), 1, GL_FALSE,
        glm::value_ptr(projectedLightSpaceMatrix));
    glUniform3f(glGetUniformLocation(program, "lightDirection"), lightDirection.x, lightDirection.y, lightDirection.z);
    glUniform3f(glGetUniformLocation(program, "lightColor"), 0.f, 0.f, 1.f);
    glUniform3f(glGetUniformLocation(program, "camPos"), Camera.Position.x, Camera.Position.y, Camera.Position.z);
    glUniform3f(glGetUniformLocation(program, "lightPos"), lightPos.x, lightPos.y, lightPos.z);


    glm::mat4 view = glm::mat4(1.f);
    view = glm::lookAt(Camera.Position, Camera.Position + Camera.Front, Camera.Up);
    glUniformMatrix4fv(glGetUniformLocation(program, "view"), 1, GL_FALSE, glm::value_ptr(view));

    glm::mat4 projection = glm::mat4(1.f);
    projection = glm::perspective(glm::radians(45.f), (float)WIDTH / (float)HEIGHT, .01f, 100.f);
    glUniformMatrix4fv(glGetUniformLocation(program, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

    //drawFloorAndCubes(program);
}







// Load the different obj files and utilites

#include "house1.h"
#include "desert.h"
#include "sphere.h"
#include "moon.h"
#include "terrain.h"
#include "land.h"
#include "perlin.h"
#include "SunTest.h"

PTerrain* p = nullptr;
House* house = nullptr;
ShadowStruct shadow ;
GLuint shadow_program;

void drawObjects()
{
    p->renderShadow();
    house->renderShadow();
}


void generateDepthMap(unsigned int shadowShaderProgram, ShadowStruct
    shadow, glm::mat4& projectedLightSpaceMatrix)
{
    glViewport(0, 0, SH_MAP_WIDTH, SH_MAP_HEIGHT);
    glBindFramebuffer(GL_FRAMEBUFFER, shadow.FBO);
    glClear(GL_DEPTH_BUFFER_BIT);
    glUseProgram(shadowShaderProgram);
    glUniformMatrix4fv(glGetUniformLocation(shadowShaderProgram, "projectedLightSpaceMatrix"),
        1, GL_FALSE, glm::value_ptr(projectedLightSpaceMatrix));
    drawObjects();
    glBindFramebuffer(GL_FRAMEBUFFER, shadow.FBO);

}






int main() {
    glfwInit();

    glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GL_TRUE);
    glfwWindowHint(GLFW_SAMPLES, 64);

    window = glfwCreateWindow(WIDTH, HEIGHT, "Lighting", NULL, NULL);
    glfwMakeContextCurrent(window);
    glfwSetWindowSizeCallback(window, SizeCallback);

    gl3wInit();

    glEnable(GL_DEBUG_OUTPUT);
    glDebugMessageCallback(DebugCallback, 0);

    InitCamera(Camera);
    cam_dist = 604.f;// 5.f;
    MoveAndOrientCamera(Camera, glm::vec3(0, 0, 0), cam_dist, 0.f, 0.f);


    shadow = setup_shadowmap(SH_MAP_WIDTH, SH_MAP_HEIGHT);

    shadow_program = CompileShader("shadow.vert", "shadow.frag");

    // Inside main() initialization
    Sun.init(
        glm::vec3(0.0f, -500.0f, -5000.0f), // Position: Behind terrain (adjust as needed)
        glm::vec3(0.0f, 1.f, -1.f),                   // Direction (unused for positional light)
        glm::vec3(1.0f, 0.0f, 0.0f)        // Warm sunlight color
    );
    //-2163, -160, -911
    

    glCreateBuffers(NUM_BUFFERS, Buffers);
    glGenVertexArrays(NUM_VAOS, VAOs);

    //Moon moon = Moon(0);

    p = new PTerrain(1);
    house = new House(3);

    house->init();
    //moon.init();
    //land.init();
    p->init();

   
    

    while (!glfwWindowShouldClose(window))
    {
        static const GLfloat bgd[] = { 0.02f, 0.02f, 0.05f, 1.0f };
        //static const GLfloat bgd[] = { 0.8f, 0.8f, 0.8f, 1.0f };
        glClearBufferfv(GL_COLOR, 0, bgd);
        glClear(GL_DEPTH_BUFFER_BIT);
        //glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

        view = glm::lookAt(Camera.Position, Camera.Position + Camera.Front, Camera.Up);
        projection = glm::perspective(glm::radians(90.f), (float)WIDTH / (float)HEIGHT, NEAR_POINT, FAR_POINT);

        // In main loop
        lightProjection = glm::ortho(-150.0f, 150.0f,  // Left/Right
            -150.0f, 150.0f,  // Bottom/Top
            -500.0f, 500.0f); // Near/Far
        lightView = glm::lookAt(Sun.pos, Sun.pos + Sun.dir,
            glm::vec3(0.0f, 1.0f, 0.0f));
        projectedLightSpaceMatrix = lightProjection * lightView;
        
        generateDepthMap(shadow_program, shadow, projectedLightSpaceMatrix);
        saveShadowMapToBitmap(shadow.Texture, SH_MAP_WIDTH, SH_MAP_HEIGHT);
        break;

        glBindVertexArray(0);
        
        //house->renderLoop();
        //moon.renderLoop();
        //p->renderLoop();

        glfwSwapBuffers(window);
        glfwPollEvents();
        processKeyboard(window);
        
    }

    //renderHouse1();
    //renderSphere();
    return 0;
}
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
#include <unordered_map>;

#include "headers.h"


void generateDepthMap(unsigned int shadowShaderProgram, ShadowStruct
    shadow, glm::mat4 projectedLightSpaceMatrix);

//#include "house1.h"
#include "desert.h"
#include "sphere.h"
//#include "moon.h"
//#include "terrain.h"
#include "land.h"
#include "perlin.h"
#include "SunTest.h"
#include "Objects.h"




std::vector<Objects> objs;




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
    //cam_dist = 604.f;// 5.f;
    MoveAndOrientCamera(Camera, glm::vec3(0, 0, 0), cam_dist, 0.f, 0.f);

    Sun.init(
        glm::vec3(1000.f, 800.f, -10000.f),
        glm::vec3(0.1f, -0.81f, -0.61f),
        glm::vec3(1.0f, 1.0f, 1.0f)
    );

    glm::mat4 view;
    glm::mat4 projection;

    House h = House(view, projection, Camera, Sun);
    Terrain t = Terrain(view, projection, Camera, Sun);
    Moon m = Moon(view, projection, Camera, Sun);
    Tree tree = Tree(view, projection, Camera, Sun);


    objs.push_back(h);
    objs.push_back(t);
    objs.push_back(m);
    objs.push_back(tree);

    GLuint shadow_program = CompileShader("shadow.vert", "shadow.frag");
    
    ShadowStruct shadow = setup_shadowmap(SH_MAP_WIDTH, SH_MAP_HEIGHT);
    
    /*for (auto& obj : objs)
        obj.setShadowTexture(shadow.Texture);


    for (Objects &obj : objs)
        obj.init();
    */
    
    h.setShadowTexture(shadow.Texture);
    t.setShadowTexture(shadow.Texture);
    m.setShadowTexture(shadow.Texture);
    tree.setShadowTexture(shadow.Texture);

    h.init();
    t.init();
    m.init();
    tree.init();

    

    glEnable(GL_DEPTH_TEST);
   

    



    while (!glfwWindowShouldClose(window))
    {
        static const GLfloat bgd[] = { 0.02f, 0.02f, 0.05f, 1.0f };
        //static const GLfloat bgd[] = { 0.8f, 0.8f, 0.8f, 1.0f };
        glClearBufferfv(GL_COLOR, 0, bgd);
        glClear(GL_DEPTH_BUFFER_BIT);
        view = glm::lookAt(Camera.Position, Camera.Position + Camera.Front, Camera.Up);
        projection = glm::perspective(glm::radians(90.f), (float)WIDTH / (float)HEIGHT, NEAR_POINT, FAR_POINT);


        glm::mat4 lightProjection = glm::ortho(-1000.0f, 1000.0f, -1000.0f, 1000.0f,
            NEAR_POINT, FAR_POINT);
        glm::mat4 lightView = glm::lookAt(lightPos, lightPos + lightDirection,
            glm::vec3(0.0f, 1.0f, 0.0f));
        glm::mat4 projectedLightSpaceMatrix = lightProjection * lightView;
        
        generateDepthMap(shadow_program, shadow, projectedLightSpaceMatrix);

        //saveShadowMapToBitmap(shadow.Texture, SH_MAP_WIDTH, SH_MAP_HEIGHT);

        glViewport(0, 0, WIDTH, HEIGHT);
        glClearBufferfv(GL_COLOR, 0, bgd);
        glClear(GL_DEPTH_BUFFER_BIT);


        h.renderloop(projectedLightSpaceMatrix);
        t.renderloop(projectedLightSpaceMatrix);
        m.renderloop(projectedLightSpaceMatrix);
        tree.renderloop(projectedLightSpaceMatrix);

        glfwSwapBuffers(window);
        glfwPollEvents();
        processKeyboard(window);
        
    }

    
    return 0;
}

void generateDepthMap(unsigned int shadowShaderProgram, ShadowStruct
    shadow, glm::mat4 projectedLightSpaceMatrix)
{
    glViewport(0, 0, SH_MAP_WIDTH, SH_MAP_HEIGHT);
    glBindFramebuffer(GL_FRAMEBUFFER, shadow.FBO);
    glClear(GL_DEPTH_BUFFER_BIT);
    glUseProgram(shadowShaderProgram);
    glUniformMatrix4fv(glGetUniformLocation(shadowShaderProgram, "projectedLightSpaceMatrix"),
        1, GL_FALSE, glm::value_ptr(projectedLightSpaceMatrix));
    

    for (int i =0; i < objs.size() ; i++)
    {
        objs[i].renderDepthMap(projectedLightSpaceMatrix, shadowShaderProgram);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

}





void generateThickTerrain(int gridSize, float noiseScale,
    float baseY,                // <-- The "floor" for thickness
    std::vector<Vertex>& vertices,
    std::vector<unsigned int>& indices)
{
    siv::PerlinNoise perlin(42); // seed

    vertices.clear();
    indices.clear();

    // We will create 2 layers of vertices:
    //   top layer: y = (noise-based height)
    //   bottom layer: y = baseY

    // Each layer has (gridSize+1)*(gridSize+1) vertices
    // The top layer is stored in the first half of 'vertices',
    // and the bottom layer in the second half.

    const int numVertsPerLayer = (gridSize + 1) * (gridSize + 1);

    // Reserve space to avoid repeated allocations
    vertices.reserve(numVertsPerLayer * 2);

    // --- 1) Generate TOP layer (Perlin-based heights) ---
    for (int z = 0; z <= gridSize; ++z) {
        for (int x = 0; x <= gridSize; ++x) {
            float xf = static_cast<float>(x) / gridSize;
            float zf = static_cast<float>(z) / gridSize;

            float height = perlin.noise2D(xf * noiseScale, zf * noiseScale) * 10.0f;

            Vertex vTop;
            vTop.position = glm::vec4((xf - 0.5f) * gridSize,  // X
                height,                  // Y from Perlin
                (zf - 0.5f) * gridSize,  // Z
                1.0f);
            vTop.normal = glm::vec3(0, 1, 0);     // a simple guess for normal
            vTop.color = glm::vec3(0.0f);        // black or any color
            vTop.texCoord = glm::vec2(xf, zf);

            vertices.push_back(vTop);
        }
    }

    // --- 2) Generate BOTTOM layer (constant height = baseY) ---
    // We'll copy the same x,z but fix y = baseY
    for (int z = 0; z <= gridSize; ++z) {
        for (int x = 0; x <= gridSize; ++x) {
            float xf = static_cast<float>(x) / gridSize;
            float zf = static_cast<float>(z) / gridSize;

            Vertex vBottom;
            vBottom.position = glm::vec4((xf - 0.5f) * gridSize,  // X
                baseY,                   // Y is the user-defined baseline
                (zf - 0.5f) * gridSize,  // Z
                1.0f);
            vBottom.normal = glm::vec3(0, -1, 0);  // normal facing downward for the bottom
            vBottom.color = glm::vec3(0.0f);
            vBottom.texCoord = glm::vec2(xf, zf);

            vertices.push_back(vBottom);
        }
    }

    // Indices: We build three sets of faces:
    //   a) top faces
    //   b) bottom faces (in reverse winding)
    //   c) side faces

    // Helper lambda to convert (x,z) to top-layer index
    auto topIndex = [&](int x, int z) {
        return z * (gridSize + 1) + x;
        };
    // bottom-layer index is offset by numVertsPerLayer
    auto bottomIndex = [&](int x, int z) {
        return numVertsPerLayer + z * (gridSize + 1) + x;
        };

    // --- a) Indices for TOP faces ---
    //   same as your original approach, but referencing topIndex
    for (int z = 0; z < gridSize; ++z) {
        for (int x = 0; x < gridSize; ++x) {
            int i0 = topIndex(x, z);
            int i1 = topIndex(x + 1, z);
            int i2 = topIndex(x, z + 1);
            int i3 = topIndex(x + 1, z + 1);

            // top face triangles
            indices.push_back(i0);
            indices.push_back(i2);
            indices.push_back(i1);

            indices.push_back(i1);
            indices.push_back(i2);
            indices.push_back(i3);
        }
    }

    // --- b) Indices for BOTTOM faces ---
    //   similar approach, but in reversed winding so the normal is downward
    for (int z = 0; z < gridSize; ++z) {
        for (int x = 0; x < gridSize; ++x) {
            int i0 = bottomIndex(x, z);
            int i1 = bottomIndex(x + 1, z);
            int i2 = bottomIndex(x, z + 1);
            int i3 = bottomIndex(x + 1, z + 1);

            // reverse winding for bottom
            indices.push_back(i0);
            indices.push_back(i1);
            indices.push_back(i2);

            indices.push_back(i1);
            indices.push_back(i3);
            indices.push_back(i2);
        }
    }

    // --- c) Indices for SIDE faces ---
    // For each cell edge (x,z)->(x+1,z) or (x,z+1), connect top to bottom
    // We'll create 4 triangles per cell: left edge, right edge, front edge, back edge
    // Or simpler: we can just iterate over vertical “strips” in x and z directions

    // c1) "Vertical" quads between top & bottom along the x direction
    for (int z = 0; z <= gridSize - 1; ++z) {
        for (int x = 0; x < gridSize; ++x) {
            // top-left, bottom-left, top-right, bottom-right
            int tl = topIndex(x, z);
            int bl = bottomIndex(x, z);
            int tr = topIndex(x, z + 1);
            int br = bottomIndex(x, z + 1);

            // two triangles
            // tri1: tl->bl->tr
            indices.push_back(tl);
            indices.push_back(bl);
            indices.push_back(tr);
            // tri2: tr->bl->br
            indices.push_back(tr);
            indices.push_back(bl);
            indices.push_back(br);
        }
    }

    // c2) "Vertical" quads between top & bottom along the z direction
    for (int z = 0; z < gridSize; ++z) {
        for (int x = 0; x <= gridSize - 1; ++x) {
            // top-front, bottom-front, top-back, bottom-back
            int tf = topIndex(x, z);
            int bf = bottomIndex(x, z);
            int tb = topIndex(x + 1, z);
            int bb = bottomIndex(x + 1, z);

            // two triangles
            // tri1: tf->bf->tb
            indices.push_back(tf);
            indices.push_back(bf);
            indices.push_back(tb);
            // tri2: tb->bf->bb
            indices.push_back(tb);
            indices.push_back(bf);
            indices.push_back(bb);
        }
    }
}

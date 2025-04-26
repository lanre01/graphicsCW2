#define _USE_MATH_DEFINES 
#define _CRT_SECURE_NO_WARNINGS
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
#include <unordered_map>

#include "headers.h"


void generateDepthMap(unsigned int shadowShaderProgram, ShadowStruct
    shadow, glm::mat4 projectedLightSpaceMatrix);
void generateCubeMap(unsigned int cubeProgram, ShadowStruct shadow,
    std::vector<glm::mat4>& shadowTransforms);


#include "desert.h"
#include "sphere.h"
#include "land.h"
#include "perlin.h"
#include "SunTest.h"
#include "Objects.h"




std::vector<std::unique_ptr<Objects>> objs;

std::vector<glm::vec3> getFrustumCornersWorldSpace(const glm::mat4& proj, const glm::mat4& view) {
    const auto inv = glm::inverse(proj * view);
    std::vector<glm::vec3> frustumCorners;
    for (unsigned int x = 0; x < 2; ++x)
        for (unsigned int y = 0; y < 2; ++y)
            for (unsigned int z = 0; z < 2; ++z)
            {
                glm::vec4 pt = glm::vec4(
                    2.0f * x - 1.0f,
                    2.0f * y - 1.0f,
                    2.0f * z - 1.0f,
                    1.0f);
                glm::vec4 corner = inv * pt;
                corner /= corner.w;
                frustumCorners.push_back(glm::vec3(corner));
            }
    return frustumCorners;
}



int main() {
    glfwInit();

    glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GL_TRUE);


    glfwWindowHint(GLFW_SAMPLES, 64);

    window = glfwCreateWindow(WIDTH, HEIGHT, "Lighting", NULL, NULL);
    glfwMakeContextCurrent(window);
    glfwSetWindowSizeCallback(window, SizeCallback);
    glfwSetCursorPosCallback(window, mouseCallBack);
    gl3wInit();

    glEnable(GL_DEBUG_OUTPUT);
    glDebugMessageCallback(DebugCallback, 0);
    glEnable(GL_FRAMEBUFFER_SRGB); // look more into gamma correction
    
    setupMouseClickProcessing(window);

    InitCamera(Camera);
    MoveAndOrientCamera(Camera, glm::vec3(0, 0, 0), cam_dist, 0.f, 0.f);

    /*Sun.init(
        glm::vec3(2.f, 6.f, 7.f),
        glm::vec3(0.1f, -0.81f, 0.61f),
        glm::vec3(1.00f, 1.0f, 1.0f) //glm::vec3(0.0f, .0f, .0f)
    );*/
    std::vector<std::string> cubeFaces =
    {
        "skybox/cubemap_0.jpg",
        "skybox/cubemap_1.jpg",
        "skybox/cubemap_2.jpg",
        "skybox/cubemap_3.jpg",
        "skybox/cubemap_4.jpg",
        "skybox/cubemap_5.jpg"
    };

    GLuint skyboxTexture = setUpCubemap(cubeFaces);

    

    MoonLight.init(glm::vec3(25.0f, 1036.0f, 2319.0f), glm::vec3(1.f, -1.f, 0.f), glm::vec3(1));
    BulbLight.init(glm::vec3(512.0f, 538.0f, -126.f), glm::vec3(0), glm::vec3(1.0, 0.85, 0.3));
    //glm::vec3(1.0, 0.85, 0.3)
    //objs.push_back(std::make_unique<Terrain>(view, projection, Camera, MoonLight));
    

    SkyBox skybox = SkyBox(view, projection, Camera, &MoonLight);
    skybox.setSkyBoxMap(skyboxTexture);
    skybox.init();

    objs.push_back(std::make_unique<House>(view, projection, Camera, &MoonLight));
    objs.push_back(std::make_unique<Moon>(view, projection, Camera, &MoonLight));
    objs.push_back(std::make_unique<Tree>(view, projection, Camera, &MoonLight));
    objs.push_back(std::make_unique<Bulb>(view, projection, Camera, &MoonLight));
    //objs.push_back(std::make_unique<GlassShield>(view, projection, Camera, &MoonLight));
    objs.push_back(std::make_unique<Floor>(view, projection, Camera, &MoonLight));
    

    GLuint shadow_program = CompileShader("shadow.vert", "shadow.frag");
    
    ShadowStruct shadow = setup_shadowmap(SH_MAP_WIDTH, SH_MAP_HEIGHT);
    
    GLuint cubeShadowProgram = CompileShader("pointShadow.vert", "pointShadow.frag", "pointShadow.geo");
    ShadowStruct cubeShadow = setup_cubeMap(SH_MAP_WIDTH, SH_MAP_HEIGHT);

    
    for (const auto& obj : objs)
    {
        obj->setShadowTexture(shadow.Texture, cubeShadow.Texture);
        obj->init();
    }


    glEnable(GL_DEPTH_TEST);
    float aspect = (float)SH_MAP_WIDTH/ (float)SH_MAP_HEIGHT;
    float near_bulb = 1.f;
    float far_bulb = 1000.0f;
    glm::mat4 cubeShadowProjection = glm::perspective(glm::radians(90.0f), aspect, CUBE_MAP_NEAR_PLANE, CUBE_MAP_FAR_PLANE);
    std::vector<glm::mat4> shadowTransforms;
    shadowTransforms.push_back(cubeShadowProjection * glm::lookAt(BulbLight.pos, BulbLight.pos + glm::vec3(1.0, 0.0, 0.0),
        glm::vec3(0.0, -1.0, 0.0)));
    shadowTransforms.push_back(cubeShadowProjection * glm::lookAt(BulbLight.pos, BulbLight.pos + glm::vec3(-1.0, 0.0, 0.0),
        glm::vec3(0.0, -1.0, 0.0)));
    shadowTransforms.push_back(cubeShadowProjection * glm::lookAt(BulbLight.pos, BulbLight.pos + glm::vec3(0.0, 1.0, 0.0),
        glm::vec3(0.0, 0.0, 1.0)));
    shadowTransforms.push_back(cubeShadowProjection * glm::lookAt(BulbLight.pos, BulbLight.pos + glm::vec3(0.0, -1.0, 0.0),
        glm::vec3(0.0, 0.0, -1.0)));
    shadowTransforms.push_back(cubeShadowProjection * glm::lookAt(BulbLight.pos, BulbLight.pos + glm::vec3(0.0, 0.0, 1.0),
        glm::vec3(0.0, -1.0, 0.0)));
    shadowTransforms.push_back(cubeShadowProjection * glm::lookAt(BulbLight.pos, BulbLight.pos + glm::vec3(0.0, 0.0, -1.0),
        glm::vec3(0.0, -1.0, 0.0)));

    int i = 0;
    while (!glfwWindowShouldClose(window))
    {
        const float near_plane = 1.0f, far_plane = 70.5f;
        const float length = 1000.f;
        static const GLfloat bgd[] = { 0.02f, 0.02f, 0.05f, 1.0f };
        //static const GLfloat bgd[] = { 0.8f, 0.8f, 0.8f, 1.0f };
        glClearBufferfv(GL_COLOR, 0, bgd);
        glClear(GL_DEPTH_BUFFER_BIT);
        view = glm::lookAt(Camera.Position, Camera.Position + Camera.Front, Camera.Up);
        projection = glm::perspective(glm::radians(90.f), (float)WIDTH / (float)HEIGHT, NEAR_POINT, FAR_POINT);

        // 2. Compute light view matrix
        //printObject(MoonLight.dir); glm::vec3(0.0f, 0.0f, 0.0f)
        //glm::mat4 lightView = glm::lookAt(MoonLight.pos, MoonLight.pos + MoonLight.dir, glm::vec3(0.0f, 1.0f, 0.0f));
        glm::vec3 moonPosition = MoonLight.pos;
        moonPosition.z = -Camera.Position.z;
        moonPosition.y = Camera.Position.y;
        glm::mat4 lightView = glm::lookAt(MoonLight.pos, MoonLight.pos + MoonLight.dir, glm::vec3(0.0f, 1.0f, 0.0f));

        glm::mat4 lightProjection;
        float orthoHalfSize = 1000.0f; 
        lightProjection = glm::ortho(
            -orthoHalfSize, orthoHalfSize,
            -orthoHalfSize, orthoHalfSize,
            2000.f, 10000.0f 
        );

        
        glm::mat4 projectedLightSpaceMatrix = lightProjection * lightView;

        generateCubeMap(cubeShadowProgram, cubeShadow, shadowTransforms);
        //saveShadowCubeMapToBitmaps(cubeShadow.Texture, SH_MAP_WIDTH, SH_MAP_HEIGHT);

        generateDepthMap(shadow_program, shadow, projectedLightSpaceMatrix);

        //if(rand() % 1000 == 0)
            //saveShadowMapToBitmap(shadow.Texture, SH_MAP_WIDTH, SH_MAP_HEIGHT, i);

        glViewport(0, 0, WIDTH, HEIGHT);
        glClearBufferfv(GL_COLOR, 0, bgd);
        glClear(GL_DEPTH_BUFFER_BIT);

        

        for (const auto& obj : objs)
        {
            obj->renderloop(projectedLightSpaceMatrix);
        }

        skybox.renderloop(projectedLightSpaceMatrix);

        glfwSwapBuffers(window);
        glfwPollEvents();
        processKeyboard(window);
        
        i++;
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
    
    for (const auto& obj : objs)
    {
        obj->renderDepthMap(projectedLightSpaceMatrix, shadowShaderProgram);
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);

}

void generateCubeMap(unsigned int cubeProgram, ShadowStruct shadow, std::vector<glm::mat4>& shadowTransforms)
{
    glViewport(0, 0, SH_MAP_WIDTH, SH_MAP_HEIGHT);
    glBindFramebuffer(GL_FRAMEBUFFER, shadow.FBO);
    glClear(GL_DEPTH_BUFFER_BIT);
    glUseProgram(cubeProgram);
    glBindTexture(GL_TEXTURE_CUBE_MAP, shadow.Texture);
    glUniform3fv(glGetUniformLocation(cubeProgram, "lightPos"),
        1, glm::value_ptr(BulbLight.pos));
    glUniform1f(glGetUniformLocation(cubeProgram, "far_plane"), CUBE_MAP_FAR_PLANE);
    for (int i = 0; i < 6; ++i) {
        glUniformMatrix4fv(glGetUniformLocation(cubeProgram,
            ("shadowMatrices[" + std::to_string(i) + "]").c_str()),
            1, GL_FALSE, glm::value_ptr(shadowTransforms[i]));
    }


    for (const auto& obj : objs)
    {
        obj->renderCubeMap(cubeProgram);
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

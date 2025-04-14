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
#include "Objects.h"


void generateTerrain(int gridSize, float noiseScale,
    std::vector<Vertex>& vertices,
    std::vector<unsigned int>& indices);

void generateDepthMap(unsigned int shadowShaderProgram, ShadowStruct
    shadow, glm::mat4 projectedLightSpaceMatrix);

void renderWithShadow(unsigned int houseProgram, unsigned int terrainProgram,
    ShadowStruct shadow, unsigned int houseTexture, unsigned int terrainTexture,
    glm::mat4 projectedLightSpaceMatrix);
void self_study82(std::vector<Vertex>& gl_vertices);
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

std::vector<Vertex> terrainVertices;
std::vector<unsigned int> indices;
std::vector<Vertex> houseVertices;
std::vector<Vertex> landVertices;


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

    Sun.init(
        glm::vec3(0.0f, -500.0f, -5000.0f),
        glm::vec3(0.0f, 1.f, -1.f),
        glm::vec3(.0f, .0f, 1.0f)
    );

    

    shadow_program = CompileShader("shadow.vert", "shadow.frag");
    GLuint terrainProgram = CompileShader("terrain.vert", "terrain.frag");
    GLuint terrainTexture = setup_texture("Textures/ground_texture.jpg");
    GLuint houseProgram = CompileShader("terrain.vert", "terrain.frag");
    GLuint houseTexture = setup_texture("objs/single-room-building/textures/room.jpeg");

    GLuint landProgram = CompileShader("terrain.vert", "terrain.frag");
    GLuint landTexture = setup_texture("objs/rocky-terrain/textures/rocky_texture.png");
    
    generateTerrain(128, 4.0f, terrainVertices, indices);
    self_study8(houseVertices);
    self_study82(landVertices);



    glCreateBuffers(NUM_BUFFERS, Buffers);
    glGenVertexArrays(NUM_VAOS, VAOs);

    //Terrain
    /*glNamedBufferStorage(Buffers[1], terrainVertices.size() * sizeof(Vertex), terrainVertices.data(), 0);
    glBindBuffer(GL_ARRAY_BUFFER, Buffers[1]);
    glBindVertexArray(VAOs[1]);

    glNamedBufferStorage(Buffers[2], indices.size() * sizeof(unsigned int), indices.data(), 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, Buffers[2]);

    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0); // position
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(4 * sizeof(float))); // color
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(7 * sizeof(float))); // normal
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(10 * sizeof(float))); // texCoord
    glEnableVertexAttribArray(3);*/


    // house
    glNamedBufferStorage(Buffers[0], houseVertices.size() * sizeof(Vertex), houseVertices.data(), 0);
    glBindVertexArray(VAOs[0]);
    glBindBuffer(GL_ARRAY_BUFFER, Buffers[0]);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(4 * sizeof(float)));//color
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(7 * sizeof(float)));//normal
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(10 * sizeof(float)));//texture
    glEnableVertexAttribArray(3);


    //land
    glNamedBufferStorage(Buffers[3], landVertices.size() * sizeof(Vertex), landVertices.data(), 0);

    glBindVertexArray(VAOs[3]);
    glBindBuffer(GL_ARRAY_BUFFER, Buffers[3]);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(4 * sizeof(float)));//color
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(7 * sizeof(float)));//normal
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(10 * sizeof(float)));//texture
    glEnableVertexAttribArray(3);

    glBindVertexArray(0);


    glEnable(GL_DEPTH_TEST);
   

    shadow = setup_shadowmap(SH_MAP_WIDTH, SH_MAP_HEIGHT);
    

    while (!glfwWindowShouldClose(window))
    {
        //float near_plane = 1.0f, far_plane = 70.5f;
        glm::mat4 lightProjection = glm::ortho(-1000.0f, 1000.0f, -1000.0f, 1000.0f,
            NEAR_POINT, FAR_POINT);
        glm::mat4 lightView = glm::lookAt(lightPos, lightPos + lightDirection,
            glm::vec3(0.0f, 1.0f, 0.0f));
        glm::mat4 projectedLightSpaceMatrix = lightProjection * lightView;
        
        generateDepthMap(shadow_program, shadow, projectedLightSpaceMatrix);
        //saveShadowMapToBitmap(shadow.Texture, SH_MAP_HEIGHT, SH_MAP_HEIGHT);
        //break;
        renderWithShadow(houseProgram, landProgram, shadow, houseTexture, landTexture, projectedLightSpaceMatrix);
        
        glfwSwapBuffers(window);
        glfwPollEvents();
        processKeyboard(window);
        
    }

    
    return 0;
}

void renderWithShadow(unsigned int houseProgram, unsigned int landProgram, 
    ShadowStruct shadow, unsigned int houseTexture, unsigned int landTexture,
    glm::mat4 projectedLightSpaceMatrix)
{
    glViewport(0, 0, WIDTH, HEIGHT);

    static const GLfloat bgd[] = { 0.8f, 0.8f, 0.8f, 1.0f };
    glClearBufferfv(GL_COLOR, 0, bgd);
    glClear(GL_DEPTH_BUFFER_BIT);
    //glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);


    glm::mat4 view = glm::lookAt(Camera.Position, Camera.Position + Camera.Front, Camera.Up);
    glm::mat4 projection = glm::perspective(glm::radians(45.0f), float(WIDTH) / HEIGHT, NEAR_POINT, FAR_POINT);

    glm::mat4 model;
    //land
    model = glm::mat4(1.0f);
    model = glm::translate(glm::mat4(1.0f), glm::vec3(0.f, -10.f, -1.f));
    model = glm::rotate(model, glm::radians(81.8993f), glm::vec3(1.0f, 0.0f, 0.0f));
    //model = glm::rotate(model, glm::radians(rotateY), glm::vec3(0.0f, 1.0f, 0.0f));
    //model = glm::rotate(model, glm::radians(rotateZ), glm::vec3(0.0f, 0.0f, 1.0f));
    model = glm::scale(model, glm::vec3(2000.f, 2000.f, 2000.f));
    glUseProgram(landProgram);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, shadow.Texture);
    glUniform1i(glGetUniformLocation(landProgram, "shadowMap"), 1);


    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, landTexture);
    glUniform1i(glGetUniformLocation(landProgram, "diffuseTexture"), 0);

    glUniformMatrix4fv(glGetUniformLocation(landProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix4fv(glGetUniformLocation(landProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(landProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
    glBindVertexArray(VAOs[3]);
    glDrawArrays(GL_TRIANGLES, 0, landVertices.size());

    // Terrain
    /*model = glm::translate(glm::mat4(1.0f), glm::vec3(0.f, -10.f, -1.f));
    model = glm::scale(model, glm::vec3(20.f, 1.f, 20.f));
    glUseProgram(terrainProgram);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, shadow.Texture);
    glUniform1i(glGetUniformLocation(terrainProgram, "shadowMap"), 1);


    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, terrainTexture);
    glUniform1i(glGetUniformLocation(terrainProgram, "diffuseTexture"), 0);

    glUniformMatrix4fv(glGetUniformLocation(terrainProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix4fv(glGetUniformLocation(terrainProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(terrainProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

    glUniform3fv(glGetUniformLocation(terrainProgram, "lightPos"), 1, glm::value_ptr(lightPos));
    glUniform3fv(glGetUniformLocation(terrainProgram, "camPos"), 1, glm::value_ptr(Camera.Position));
    glUniform3fv(glGetUniformLocation(terrainProgram, "lightDirection"), 1, glm::value_ptr(lightDirection));
    glUniform3fv(glGetUniformLocation(terrainProgram, "lightColor"), 1, glm::value_ptr(Sun.col));
    glBindVertexArray(VAOs[1]);
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices.size()), GL_UNSIGNED_INT, 0);*/

    //House

    glUseProgram(houseProgram);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, shadow.Texture);
    glUniform1i(glGetUniformLocation(houseProgram, "shadowMap"), 1);

    
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, houseTexture);
    glUniform1i(glGetUniformLocation(houseProgram, "diffuseTexture"), 0);

    glUniform3fv(glGetUniformLocation(houseProgram, "lightPos"), 1, glm::value_ptr(lightPos));
    glUniform3fv(glGetUniformLocation(houseProgram, "camPos"), 1, glm::value_ptr(Camera.Position));
    glUniform3fv(glGetUniformLocation(houseProgram, "lightDirection"), 1, glm::value_ptr(lightDirection));
    glUniform3fv(glGetUniformLocation(houseProgram, "lightColor"), 1, glm::value_ptr(Sun.col));
    model = glm::mat4(1.f);
    model = glm::translate(model, glm::vec3(68.0f, 25.0f, -44.0f));
    glUniformMatrix4fv(glGetUniformLocation(houseProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix4fv(glGetUniformLocation(houseProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(houseProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

    glUseProgram(houseProgram);
    glBindVertexArray(VAOs[0]);
    glDrawArrays(GL_TRIANGLES, 0, houseVertices.size());
    glBindVertexArray(0);
}

void drawTerrainAndHouse1(GLuint shaderProgram)
{
    glm::mat4 model;
    //model = glm::translate(glm::mat4(1.0f), glm::vec3(0.f, -10.f, -1.f));
    /*model = glm::scale(model, glm::vec3(20.f, 2.f, 20.f));
    glBindVertexArray(VAOs[1]);
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
    //glDrawArrays(GL_TRIANGLES, 0, houseVertices.size());
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices.size()), GL_UNSIGNED_INT, 0);*/


    //land
    model = glm::mat4(1.0f);
    model = glm::translate(glm::mat4(1.0f), glm::vec3(0.f, -10.f, -1.f));
    model = glm::rotate(model, glm::radians(81.8993f), glm::vec3(1.0f, 0.0f, 0.0f));
    model = glm::scale(model, glm::vec3(2000.f, 0.5f, 2000.f));
    glBindVertexArray(VAOs[3]);
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
    glDrawArrays(GL_TRIANGLES, 0, landVertices.size());


    model = glm::mat4(1.f);
    model = glm::translate(model, glm::vec3(68.0f, 25.0f, -44.0f));
    //model = glm::scale(model, glm::vec3(5));
    glBindVertexArray(VAOs[0]);
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
    glDrawArrays(GL_TRIANGLES, 0, houseVertices.size());

    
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
    drawTerrainAndHouse1(shadowShaderProgram);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

}



void generateTerrain(int gridSize, float noiseScale,
    std::vector<Vertex>& vertices,
    std::vector<unsigned int>& indices)
{

    siv::PerlinNoise perlin(42); // seed

    vertices.clear();
    indices.clear();

    for (int z = 0; z <= gridSize; ++z) {
        for (int x = 0; x <= gridSize; ++x) {
            float xf = static_cast<float>(x) / gridSize;
            float zf = static_cast<float>(z) / gridSize;

            float height = perlin.noise2D(xf * noiseScale, zf * noiseScale) * 10.0f;

            Vertex v;
            v.position = glm::vec4((xf - 0.5f) * gridSize, height, (zf - 0.5f) * gridSize, 1.0f);
            v.normal = glm::vec3(0, 1, 0);
            v.color = glm::vec3(0.f, 0.f, 0.f);
            v.texCoord = glm::vec2(xf, zf);

            vertices.push_back(v);
        }
    }

    for (int z = 0; z < gridSize; ++z) {
        for (int x = 0; x < gridSize; ++x) {
            int i0 = z * (gridSize + 1) + x;
            int i1 = i0 + 1;
            int i2 = i0 + (gridSize + 1);
            int i3 = i2 + 1;

            // First triangle
            indices.push_back(i0);
            indices.push_back(i2);
            indices.push_back(i1);

            // Second triangle
            indices.push_back(i1);
            indices.push_back(i2);
            indices.push_back(i3);
        }
    }
}

void self_study82(std::vector<Vertex>& gl_vertices)
{
    // trying to load a file
    const std::string MODEL_PATH = "objs/rocky-terrain/source/rocky_terrain.obj";
    //const std::string MODEL_PATH = "objs/sandy-terrain/source/sandy_terrain.obj";

    std::vector<Triangle> tris;
    obj_parse(MODEL_PATH.c_str(), &tris);

    for (const auto& tri : tris)
    {
        gl_vertices.push_back(tri.v1);
        gl_vertices.push_back(tri.v2);
        gl_vertices.push_back(tri.v3);
    }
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

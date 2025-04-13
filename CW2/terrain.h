#include "point.h"


// Evaluates a grid of Bezier curves to create a heightmap surface
void CreateBezierTerrain(
    const std::vector<std::vector<point>>& controlGrid, // Rows of control points for Bezier curves
    int resolutionX,
    int resolutionZ,
    std::vector<Vertex>& out_vertices,
    std::vector<unsigned int>& out_indices)
{
    out_vertices.clear();
    out_indices.clear();

    int num_rows = controlGrid.size();
    if (num_rows == 0) return;

    int num_ctrl_pts = controlGrid[0].size(); // Assume all rows have same number

    // Evaluate Z-wise rows of Bezier curves
    std::vector<std::vector<point>> surface;
    for (int i = 0; i < num_rows; ++i)
    {
        auto curve = EvaluateBezierCurve(controlGrid[i], resolutionX);
        surface.push_back(curve);
    }

    // Transpose into columns and evaluate across Z for smoother height blending
    for (int z = 0; z <= resolutionZ; ++z)
    {
        float tZ = static_cast<float>(z) / resolutionZ;

        for (int x = 0; x <= resolutionX; ++x)
        {
            // Build a column of control points at this X from each row
            std::vector<point> column;
            for (int i = 0; i < num_rows; ++i)
            {
                column.push_back(surface[i][x]);
            }

            // Evaluate the vertical Bezier curve at this X using Z-wise blend
            point p = evaluate(tZ, std::list<point>(column.begin(), column.end()));

            Vertex v;
            v.position = glm::vec4(p.x, p.y, p.z, 1.0f);
            v.color = glm::vec3(0.3f, 0.2f + 0.2f * p.y, 0.1f); // earthy gradient
            v.texCoord = glm::vec2((float)x / resolutionX, (float)z / resolutionZ);
            v.normal = glm::vec3(0.0f, 1.0f, 0.0f); // placeholder, update later

            out_vertices.push_back(v);
        }
    }

    // Generate indices
    for (int z = 0; z < resolutionZ; ++z)
    {
        for (int x = 0; x < resolutionX; ++x)
        {
            int i0 = z * (resolutionX + 1) + x;
            int i1 = i0 + 1;
            int i2 = i0 + resolutionX + 1;
            int i3 = i2 + 1;

            out_indices.push_back(i0);
            out_indices.push_back(i2);
            out_indices.push_back(i1);

            out_indices.push_back(i1);
            out_indices.push_back(i2);
            out_indices.push_back(i3);
        }
    }
}


class Terrain {
public:
    int vertexCount;
    std::vector<Vertex> vertices;
    GLuint program;
    GLuint texture;
    int VAOId;
    std::vector<unsigned int> indices;

    Terrain(int bufferId)
    {
        VAOId = bufferId;
    }

    void renderloop() 
    {
        //glm::mat4 model = glm::translate(glm::mat4(1.f), glm::vec3(0.f, 0.f, -1.f));
        glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(0.f, -5.f, -64.f));
        model = glm::scale(model, glm::vec3(10.f, 1.f, 10.f));

        

        glUseProgram(program);
        glBindTexture(GL_TEXTURE_2D, texture);

        glUniformMatrix4fv(glGetUniformLocation(program, "model"), 1, GL_FALSE, glm::value_ptr(model));
        glUniformMatrix4fv(glGetUniformLocation(program, "view"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(program, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

        glUniform3fv(glGetUniformLocation(program, "lightPos"), 1, glm::value_ptr(lightPos));
        glUniform3fv(glGetUniformLocation(program, "viewPos"), 1, glm::value_ptr(Camera.Position));

        //glUseProgram(program);
        glBindVertexArray(VAOs[VAOId]);
        //glDrawArrays(GL_TRIANGLES, 0, indices.size());
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices.size()), GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);
    
    }
    void init() 
    {
        program = CompileShader("terrain.vert", "terrain.frag");
        texture = setup_texture("Textures/dry-cracked-ground-texture.jpg");

        std::vector<std::vector<point>> ctrlGrid;

        // Build 5 Z-row profiles with 4 control points each
        /*for (int z = 0; z < 5; ++z)
        {
            std::vector<point> row;
            row.push_back(point(-1.f, 0.0f, z * 0.5f));
            row.push_back(point(-0.5f, 0.2f * sin(z), z * 0.5f));
            row.push_back(point(0.5f, 0.1f * cos(z), z * 0.5f));
            row.push_back(point(1.0f, 0.0f, z * 0.5f));
            ctrlGrid.push_back(row);
        }*/

        float terrainWidth = 128.0f; // To match Perlin world scale
        float xSpacing = terrainWidth / 4.0f; // Spread across 4 segments

        for (int z = 0; z < 5; ++z)
        {
            std::vector<point> row;
            float zVal = z * (terrainWidth / 4.0f); // 4 rows => 4 segments
            row.push_back(point(-terrainWidth / 2.0f, 0.0f, zVal));
            row.push_back(point(-xSpacing, 0.2f * sin(z), zVal));
            row.push_back(point(xSpacing, 0.1f * cos(z), zVal));
            row.push_back(point(terrainWidth / 2.0f, 0.0f, zVal));
            ctrlGrid.push_back(row);
        }
        
        CreateBezierTerrain(ctrlGrid, 128, 128, vertices, indices);


        GLuint indexBuffer;
        glCreateBuffers(VAOId + 1, &indexBuffer);

        glNamedBufferStorage(Buffers[VAOId], vertices.size() * sizeof(Vertex), vertices.data(), 0);
        glBindVertexArray(VAOs[VAOId]);
        glBindBuffer(GL_ARRAY_BUFFER, Buffers[VAOId]);

        glNamedBufferStorage(indexBuffer, indices.size() * sizeof(unsigned int), indices.data(), 0);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBuffer);

        glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);//position
        glEnableVertexAttribArray(0);

        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(4 * sizeof(float)));//color
        glEnableVertexAttribArray(1);

        glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(7 * sizeof(float)));//normal
        glEnableVertexAttribArray(2);

        glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(10 * sizeof(float)));//texture
        glEnableVertexAttribArray(3);

        glBindVertexArray(0);

        glEnable(GL_DEPTH_TEST);
    }
};
#pragma once




/*class PTerrain {
public:
    GLuint program;
    GLuint texture;
    int vertexCount;
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    int VAOId;

    PTerrain(int bufferId) : VAOId(bufferId) {}

    void init() {
        program = CompileShader("terrain.vert", "terrain.frag");
        texture = setup_texture("Textures/ground_texture.jpg");


        generateTerrain(128, 4.0f, vertices, indices); // gridSize, noise scale

        vertexCount = static_cast<int>(indices.size());

        glNamedBufferStorage(Buffers[VAOId], vertices.size() * sizeof(Vertex), vertices.data(), 0);
        glBindBuffer(GL_ARRAY_BUFFER, Buffers[VAOId]);
        glBindVertexArray(VAOs[VAOId]);

        glNamedBufferStorage(Buffers[VAOId+1], indices.size() * sizeof(unsigned int), indices.data(), 0);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, Buffers[VAOId+1]);


        glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0); // position
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(4 * sizeof(float))); // color
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(7 * sizeof(float))); // normal
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(10 * sizeof(float))); // texCoord
        glEnableVertexAttribArray(3);

        glBindVertexArray(0);
        glEnable(GL_DEPTH_TEST);
    }

    void renderLoop() {
        glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(0.f, -10.f, -1.f));
        //model = glm::scale(model, glm::vec3(1000.f, 1.f, 5000.f));
        model = glm::scale(model, glm::vec3(20.f, 1.f, 20.f));

        glUseProgram(program);
        glBindTexture(GL_TEXTURE_2D, texture);

        glUniformMatrix4fv(glGetUniformLocation(program, "model"), 1, GL_FALSE, glm::value_ptr(model));
        glUniformMatrix4fv(glGetUniformLocation(program, "view"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(program, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

        //glUniform3fv(glGetUniformLocation(program, "lightPos"), 1, glm::value_ptr(lightPos));
        //glUniform3fv(glGetUniformLocation(program, "viewPos"), 1, glm::value_ptr(Camera.Position));

        glUniform3fv(glGetUniformLocation(program, "lightPos"), 1, glm::value_ptr(lightPos));
        glUniform3fv(glGetUniformLocation(program, "camPos"), 1, glm::value_ptr(Camera.Position));
        glUniform3fv(glGetUniformLocation(program, "lightDirection"), 1, glm::value_ptr(lightDirection));
        //glUniform3fv(glGetUniformLocation(program, "lightColor"), 1, glm::value_ptr(Sun.col));

        glBindVertexArray(VAOs[VAOId]);
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices.size()), GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);
    }

    void renderShadow()
    {
        glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(0.f, -10.f, -1.f));
        //model = glm::scale(model, glm::vec3(1000.f, 1.f, 5000.f));
        model = glm::scale(model, glm::vec3(20.f, 1.f, 20.f));
        glBindVertexArray(VAOs[VAOId]);
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices.size()), GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);
    }

private:
    void generateTerrain(int gridSize, float noiseScale, 
        std::vector<Vertex> vertices, 
        std::vector<unsigned int> indices) 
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
};*/

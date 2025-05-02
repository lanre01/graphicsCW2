#pragma once


//extern glm::vec3 lightPos;

float* CreateCircle(int num_segments, float radius)
{
	float* vertices = (float*)malloc(sizeof(float) * num_segments * 9);

	float offset = 360.f / num_segments;
	float angle = 0;

	for (int i = 0; i < num_segments; i++)
	{
		vertices[9 * i] = 0.f;
		vertices[9 * i + 1] = 0.f;
		vertices[9 * i + 2] = 0.f;

		vertices[9 * i + 3] = radius * sin(DEG2RAD(angle));
		vertices[9 * i + 4] = radius * cos(DEG2RAD(angle));
		vertices[9 * i + 5] = 0.f;

		vertices[9 * i + 6] = radius * sin(DEG2RAD(angle) + DEG2RAD(offset));
		vertices[9 * i + 7] = radius * cos(DEG2RAD(angle) + DEG2RAD(offset));
		vertices[9 * i + 8] = 0.f;

		angle += offset;
	}

	return vertices;
}


// i need to add depth when i want to create something
//64, 32, 1.0f,
void CreateSphere(int num_segments, int num_rings, float radius, 
    int& out_vertex_count, std::vector<Vertex>& triangles)
{
    int triangle_count = num_segments * num_rings * 2;
    out_vertex_count = triangle_count * 3;

    float dTheta = M_PI / num_rings;
    float dPhi = 2.0f * M_PI / num_segments;

    int index = 0;

    for (int i = 0; i < num_rings; ++i)
    {
        float theta1 = i * dTheta;
        float theta2 = (i + 1) * dTheta;

        for (int j = 0; j < num_segments; ++j)
        {
            float phi1 = j * dPhi;
            float phi2 = (j + 1) * dPhi;

            //uv coordinates

            float u1 = phi1 / (2.0f * M_PI);
            float v1 = theta1 / M_PI;

            float u2 = phi1 / (2.0f * M_PI);
            float v2 = theta2 / M_PI;

            float u3 = phi2 / (2.0f * M_PI);
            float v3 = theta2 / M_PI;

            float u4 = phi2 / (2.0f * M_PI);
            float v4 = theta1 / M_PI;



            Triangle tri1, tri2;

            // First triangle
            tri1.v1.position = glm::vec4(radius * sin(theta1) * cos(phi1), radius * cos(theta1),
                radius * sin(theta1) * sin(phi1), 1.f);
            tri1.v1.texCoord = glm::vec2(u1, v1);; 
            tri1.v1.normal = glm::normalize(tri1.v1.position);
            tri1.v1.color = glm::vec3(0.f);

            tri1.v2.position = glm::vec4(radius * sin(theta2) * cos(phi1), radius * cos(theta2),
                radius * sin(theta2) * sin(phi1), 1.f);
            tri1.v2.texCoord = tri1.v2.texCoord = glm::vec2(u2, v2); 
            tri1.v2.normal = glm::normalize(tri1.v2.position);
            tri1.v2.color = glm::vec3(0.f);

            tri1.v3.position = glm::vec4(radius * sin(theta2) * cos(phi2), radius * cos(theta2),
                radius * sin(theta2) * sin(phi2), 1.f);
            tri1.v3.texCoord = tri1.v3.texCoord = glm::vec2(u3, v3); 
            tri1.v3.normal = glm::normalize(tri1.v3.position);
            tri1.v3.color = glm::vec3(0.f);
            
            
            
            // Second triangle

            tri2.v1.position = glm::vec4(radius * sin(theta1) * cos(phi1), radius * cos(theta1),
                radius * sin(theta1) * sin(phi1), 1.f);
            tri2.v1.texCoord = glm::vec2(u1, v1); 
            tri2.v1.normal = glm::normalize(tri2.v1.position);
            tri2.v1.color = glm::vec3(0.f);

            tri2.v2.position = glm::vec4(radius * sin(theta2) * cos(phi2), radius * cos(theta2),
                radius * sin(theta2) * sin(phi2), 1.f);
            tri2.v2.texCoord = glm::vec2(u3, v3); 
            tri2.v2.normal = glm::normalize(tri2.v2.position);
            tri2.v2.color = glm::vec3(0.f);

            tri2.v3.position = glm::vec4(radius * sin(theta1) * cos(phi2), radius * cos(theta1),
                radius * sin(theta1) * sin(phi2), 1.f);
            tri2.v3.texCoord = glm::vec2(u4, v4); 
            tri2.v3.normal = glm::normalize(tri2.v3.position);
            tri2.v3.color = glm::vec3(0.f);

            triangles.push_back(tri1.v1);
            triangles.push_back(tri1.v2);
            triangles.push_back(tri1.v3);
            triangles.push_back(tri2.v1);
            triangles.push_back(tri2.v2);
            triangles.push_back(tri2.v3);
        }
    }


}




/*void renderSphere()
{
    GLuint program = CompileShader("moon.vert", "moon.frag");
    GLuint texture = setup_texture("Textures/moon_texture.jpg");

    int vertexCount;
    std::vector<Vertex> vertices;
    CreateSphere(64, 32, 1.0f, vertexCount, vertices); // adjustable resolution

    

    std::cout << vertexCount << std::endl;

    

    glCreateBuffers(NUM_BUFFERS, Buffers);
    glNamedBufferStorage(Buffers[0], vertices.size() * sizeof(Vertex), vertices.data(), 0);

    glGenVertexArrays(NUM_VAOS, VAOs);


    glBindVertexArray(VAOs[0]);
    glBindBuffer(GL_ARRAY_BUFFER, Buffers[0]);

    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);//position
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(4 * sizeof(float)));//color
    glEnableVertexAttribArray(1);

    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(7 * sizeof(float)));//normal
    glEnableVertexAttribArray(2);

    glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(10 * sizeof(float)));//texture
    glEnableVertexAttribArray(3);

    //glBindVertexArray(0);

    glEnable(GL_DEPTH_TEST);


    while (!glfwWindowShouldClose(window))
    {
        static const GLfloat bgd[] = { .8f, .8f, .8f, 1.f };
        glClearBufferfv(GL_COLOR, 0, bgd);
        glClear(GL_DEPTH_BUFFER_BIT);
        //glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);


        //glm::mat4 model = glm::translate(glm::mat4(1.f), glm::vec3(0.1f, -2.5f, -6.f));
        glm::mat4 model = glm::translate(glm::mat4(1.f), glm::vec3(0.f, 0.f, -1.f));
        model = glm::scale(model, glm::vec3(0.5f)); // to scale the objects

        glUseProgram(program);
        glBindTexture(GL_TEXTURE_2D, texture);
       
        glUniformMatrix4fv(glGetUniformLocation(program, "model"), 1, GL_FALSE, glm::value_ptr(model));
        glUniformMatrix4fv(glGetUniformLocation(program, "view"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(program, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

        glUniform3fv(glGetUniformLocation(program, "lightPos"), 1, glm::value_ptr(lightPos));
        glUniform3fv(glGetUniformLocation(program, "viewPos"), 1, glm::value_ptr(Camera.Position));

        glUseProgram(program);
        glBindVertexArray(VAOs[0]);
        glDrawArrays(GL_TRIANGLES, 0, vertexCount);
        glBindVertexArray(0);

        glfwSwapBuffers(window);
        glfwPollEvents();
        processKeyboard(window);
        //break;
    }


    glfwDestroyWindow(window);
    glfwTerminate();
}

*/




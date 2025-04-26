
/*class SunPos {
public:

    GLuint program;
    int vertexCount;
    std::vector<float> sunVertices;
    int VAOId;
    float x, y, z;


    SunPos(int bufferId)
    {
        VAOId = bufferId;
        x = 1.0f, y = 1.0f, z = 1.0f;
    }

    void init()
    {
        
        
        sunVertices.push_back(Sun.pos.x);
        sunVertices.push_back(Sun.pos.y);
        sunVertices.push_back(Sun.pos.z);
        sunVertices.push_back(Sun.pos.x + Sun.dir.x);
        sunVertices.push_back(Sun.pos.y + Sun.dir.y);
        sunVertices.push_back(Sun.pos.z + Sun.dir.z);


        program = CompileShader("temp.vert", "temp.frag");

        glNamedBufferStorage(Buffers[4], sunVertices.size() * sizeof(float), sunVertices.data(), 0);
        glBindVertexArray(VAOs[4]);
        glBindBuffer(GL_ARRAY_BUFFER, Buffers[4]);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(float) * 3, (void*)0);
        glEnableVertexAttribArray(0);
        glEnable(GL_DEPTH_TEST);
    }


    void renderLoop()
    {
        

        
        glm::mat4 model = glm::translate(glm::mat4(1.f), glm::vec3(x,y,z));
        glm::mat4 trans = projection * view * model;
        glUseProgram(program);
        glUniformMatrix4fv(glGetUniformLocation(program, "trans"), 1, GL_FALSE, glm::value_ptr(trans));
        glBindVertexArray(VAOs[4]);
        glDrawArrays(GL_LINE_STRIP, 0, sunVertices.size());
        //this->processKeyboard();
    }



    void processKeyboard()
    {
        if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
        {
            x += 1.f;

        }

        if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
        {
            x -= 1.f;
        }

        if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
        {
            y += 1.f;
        }

        if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
        {
            y -= 1.f;
        }

        if (glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS)
        {
            z += 1.f;
        }
        if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS)
        {
            z -= 1.f;
        }

        
        std::cout << x << "," << y << "," << z << std::endl;
    }

};*/
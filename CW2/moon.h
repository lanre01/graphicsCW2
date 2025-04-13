#include "sphere.h"
  

class Moon {
public:

    GLuint program;
    GLuint texture;
    int vertexCount;
    std::vector<Vertex> vertices;
    int VAOId;
    float x, y, z, scale, rotate;
    float orbitRadius = 4000.f;       // distance from Earth
    float orbitSpeed = 0.01f;         // how fast it orbits
    float orbitAngle = 0.0f;          // current angle in radians

    glm::vec3 earthPos = glm::vec3(0.f, 1036.f, -2319.0f); // Earth's fixed position

    Moon(int bufferId)
    {
        VAOId = bufferId;
        x = 25.0f, y = 1036.0f, z = 2319.0f, scale = 100.f, rotate = 0;
    }

    void init()
    { 
        program = CompileShader("moon.vert", "moon.frag");
        texture = setup_texture("Textures/moon_texture.jpg");

        CreateSphere(64, 32, 1.0f, vertexCount, vertices);

        std::cout << vertexCount;


        glNamedBufferStorage(Buffers[VAOId], vertices.size() * sizeof(Vertex), vertices.data(), 0);

        


        glBindVertexArray(VAOs[VAOId]);
        glBindBuffer(GL_ARRAY_BUFFER, Buffers[VAOId]);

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


    void renderLoop() 
    {
        //rotateMoon();

        //glm::mat4 model = glm::translate(glm::mat4(1.f), glm::vec3(0.f, 0.f, -1.f));
        glm::mat4 model = glm::translate(glm::mat4(1.f), glm::vec3(x, y, z));

        model = glm::scale(model, glm::vec3(scale)); 
        model = glm::rotate(model, glm::radians(rotate), glm::vec3(0.f, 1.f, 0.f));

        

        glUseProgram(program);
        glBindTexture(GL_TEXTURE_2D, texture);

        glUniformMatrix4fv(glGetUniformLocation(program, "model"), 1, GL_FALSE, glm::value_ptr(model));
        glUniformMatrix4fv(glGetUniformLocation(program, "view"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(program, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

        glUniform3fv(glGetUniformLocation(program, "lightPos"), 1, glm::value_ptr(lightPos));
        glUniform3fv(glGetUniformLocation(program, "camPos"), 1, glm::value_ptr(Camera.Position));
        glUniform3fv(glGetUniformLocation(program, "lightDirection"), 1, glm::value_ptr(lightDirection));
        glUniform3fv(glGetUniformLocation(program, "lightColor"), 1, glm::value_ptr(Sun.col));

        glUseProgram(program);
        glBindVertexArray(VAOs[VAOId]);
        glDrawArrays(GL_TRIANGLES, 0, vertexCount);
        glBindVertexArray(0);
        //this->processKeyboard();
    }

    glm::vec3 getPosition() { return glm::vec3(x, y, z); }

    void setEarthPosition(glm::vec3 earthPos) { this->earthPos = earthPos; }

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

        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        {
            scale += 10.f;
        }

        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        {
            scale -= 10.f;
        }
        std::cout << x << "," << y << "," << z << ',' << scale << std::endl;
    }

    void rotateMoon()
    {
        // Update orbit angle over time
        if (orbitAngle < 0)
            orbitSpeed = -orbitSpeed;
        else if (orbitAngle > 180)
            orbitSpeed = -orbitSpeed;


        
        orbitAngle += orbitSpeed;
        //std::cout << orbitAngle << std::endl;
        

        // Circular orbit around the Earth in the XZ plane
        x = earthPos.x + orbitRadius * cos(DEG2RAD(orbitAngle));
        z = earthPos.z + orbitRadius * sin(DEG2RAD(-orbitAngle));
        y = earthPos.y; 

        rotate += 0.01f;

    }
   

    

};

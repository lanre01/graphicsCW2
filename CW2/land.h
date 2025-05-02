#include <Utility.h>

/*class Land {
public:
    GLuint program;
    GLuint texture;
    int vertexCount;
    std::vector<Vertex> vertices;
    int VAOId;
	float x, y, z, scaleX, scaleY, scaleZ;
	float rotateX, rotateY, rotateZ;

    Land(int bufferId)
    {
        VAOId = bufferId;
		x = 475.0f, y = -6425.0f, z = 48251.0f, scaleX = 193400.f, scaleY = 324040.f, scaleZ = 232000.f;
		rotateX = 81.8993f, rotateY = 0.f, rotateZ = 0.f;
    }


	void init()
	{
		program = CompileShader("triangle.vert", "triangle.frag");

		texture = setup_texture("objs/rocky-terrain/textures/rocky_texture.png");
		//texture = setup_texture("objs/sandy-terrain/textures/colormap1.png");



		this->self_study8(vertices);

		vertexCount = vertices.size();

		glNamedBufferStorage(Buffers[VAOId], vertices.size() * sizeof(Vertex), vertices.data(), 0);

		glBindVertexArray(VAOs[VAOId]);
		glBindBuffer(GL_ARRAY_BUFFER, Buffers[VAOId]);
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
	}

	void self_study8(std::vector<Vertex>& gl_vertices)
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

	void renderLoop()
	{
		//glm::mat4 model = glm::translate(glm::mat4(1.f), glm::vec3(0.1f, -2.5f, -6.f));
		//glm::mat4 model = glm::translate(glm::mat4(1.f), glm::vec3(0.f, 0.f, -1.f));
		//model = glm::scale(model, glm::vec3(100.f));
		//model = glm::rotate(model, glm::radians(45.f), glm::vec3(1.f));

		glm::mat4 model = glm::mat4(1.0f);

		// Move terrain down slightly and back so it's in front of camera
		model = glm::translate(model, glm::vec3(x, y, z));

		// Rotate based on pitch (reverse so terrain appears flat under view) -515,0,5269
		model = glm::rotate(model, glm::radians(rotateX), glm::vec3(1.0f, 0.0f, 0.0f));
		model = glm::rotate(model, glm::radians(rotateY), glm::vec3(0.0f, 1.0f, 0.0f));
		model = glm::rotate(model, glm::radians(rotateZ), glm::vec3(0.0f, 0.0f, 1.0f));

	
		// Expand the terrain to fill screen
		model = glm::scale(model, glm::vec3(scaleX, scaleY, scaleZ)); // X and Z scale to stretch the terrain


		

		glUseProgram(program);
		glBindTexture(GL_TEXTURE_2D, texture);
		glUniformMatrix4fv(glGetUniformLocation(program, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glUniformMatrix4fv(glGetUniformLocation(program, "view"), 1, GL_FALSE, glm::value_ptr(view));
		glUniformMatrix4fv(glGetUniformLocation(program, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

		//glUniform3fv(glGetUniformLocation(program, "lightPos"), 1, glm::value_ptr(Sun.pos));
		//glUniform3fv(glGetUniformLocation(program, "viewPos"), 1, glm::value_ptr(Camera.Position));
		//glUniform3fv(glGetUniformLocation(program, "lightDirection"), 1, glm::value_ptr(lightDirection));
		//glUniform3fv(glGetUniformLocation(program, "lightDirection"), 1, glm::value_ptr(Sun.dir));

		glUseProgram(program);

		glBindVertexArray(VAOs[VAOId]);
		glDrawArrays(GL_TRIANGLES, 0, vertices.size());
		glBindVertexArray(0);

		//this->processKeyboard();
	}

	void processKeyboard()
	{
		if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
		{
			x += 1.f;

		}

		else if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
		{
			x -= 1.f;
		}

		else if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
		{
			y += 1.f;
		}

		else if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
		{
			y -= 1.f;
		}

		else if (glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS)
		{
			z += 10.f;
		}
		else if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS)
		{
			z -= 10.f;
			if (z < 0)
				z = 0;
		}
		else if (glfwGetKey(window, GLFW_KEY_X) == GLFW_PRESS)
		{
			scaleX += 10.f;
			//rotateX += 0.1f;
			if (rotateX > 90)
				rotateX = 90;
			//std::cout << "rotateX = " << rotateX << std::endl;
			std::cout << "scaleX = " << scaleX << std::endl;
		}

		else if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
		{
			
			scaleX -= 10.f;
			//rotateX -= 0.1f;
			if (rotateX < -90)
				rotateX = -90;

			if (scaleX < 0)
				scaleX = 0;
			//std::cout << "rotateX = " << rotateX << std::endl;
			std::cout << "scaleX = " << scaleX << std::endl;
		}
		else if (glfwGetKey(window, GLFW_KEY_Y) == GLFW_PRESS)
		{
			scaleY += 10.f;
			//rotateY += 0.1f;
			if (rotateY > 90)
				rotateY = 90;
			//std::cout << "rotateY = " << rotateY << std::endl;
			std::cout << "scaleY = " << scaleY << std::endl;
		}

		else if (glfwGetKey(window, GLFW_KEY_H) == GLFW_PRESS)
		{

			scaleY -= 10.f;
			//rotateY -= 0.1f;
			if (scaleY < 0)
				scaleY = 0;
			if (rotateY < -90)
				rotateY = -90;
			//std::cout << "rotateY = " << rotateY << std::endl;
			std::cout << "scaleY = " << scaleY << std::endl;
		}

		else if (glfwGetKey(window, GLFW_KEY_Z) == GLFW_PRESS)
		{
			scaleZ += 10.f;
			//rotateZ += 0.1f;
			if (rotateZ > 90)
				rotateZ = 90;
			//std::cout << "rotateZ = " << rotateZ << std::endl;
			std::cout << "scaleZ = " << scaleZ << std::endl;
		}

		else if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
		{

			scaleZ -= 10.f;
			//rotateZ -= 0.1f;
			if (rotateZ < -90)
				rotateZ = -90;

			if (scaleZ < 0)
				scaleZ = 0;

			//std::cout << "rotateZ = " << rotateZ << std::endl;
			std::cout << "scaleZ = " << scaleZ << std::endl;
		}

		//std::cout << x << "," << y << "," << z << ',' << scaleX << std::endl;
	}

	glm::vec3 getPosition() { return glm::vec3(x, y, z); }


};*/
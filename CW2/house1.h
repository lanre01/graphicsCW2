#pragma once
#include <Utility.h>


void self_study8(std::vector<Vertex>& gl_vertices)
{
	// trying to load a file
	//const std::string MODEL_PATH = "objs/cornell2/cornell-box.obj";
	//const std::string MODEL_PATH = "objs/quad/quad.obj";
	const std::string MODEL_PATH = "objs/single-room-building/source/single_room_building.obj";
	//const std::string MODEL_PATH = "objs/house-3d-hd/source/house_04.obj";
	std::vector<Triangle> tris;
	obj_parse(MODEL_PATH.c_str(), &tris);

	for (const auto& tri : tris)
	{
		gl_vertices.push_back(tri.v1);
		gl_vertices.push_back(tri.v2);
		gl_vertices.push_back(tri.v3);
	}





}
 


void renderHouse1()
{
	

	GLuint program2 = CompileShader("triangle.vert", "triangle.frag");

	GLuint texture = setup_texture("objs/single-room-building/textures/room.jpeg");
	//GLuint texture = setup_texture("objs/house-3d-hd/textures/house_04_diff.png");

	


	std::vector<Vertex> gl_vertices;
	self_study8(gl_vertices);


	glCreateBuffers(NUM_BUFFERS, Buffers);
	glNamedBufferStorage(Buffers[0],
		gl_vertices.size() * sizeof(Vertex), gl_vertices.data(), 0);

	glGenVertexArrays(NUM_VAOS, VAOs);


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



	glEnable(GL_DEPTH_TEST);


	while (!glfwWindowShouldClose(window))
	{
		static const GLfloat bgd[] = { .8f, .8f, .8f, 1.f };
		glClearBufferfv(GL_COLOR, 0, bgd);
		glClear(GL_DEPTH_BUFFER_BIT);
		//glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);


		//glm::mat4 model = glm::translate(glm::mat4(1.f), glm::vec3(0.1f, -2.5f, -6.f));
		glm::mat4 model = glm::translate(glm::mat4(1.f), glm::vec3(0.f, 0.f, -1.f));
		model = glm::scale(model, glm::vec3(0.1f)); // to scale the objects
		glm::mat4 view = glm::lookAt(Camera.Position, Camera.Position + Camera.Front, Camera.Up);
		glm::mat4 projection = glm::perspective(glm::radians(45.f), (float)WIDTH / (float)HEIGHT, 0.1f, 10000.f);

		glUseProgram(program2);
		glBindTexture(GL_TEXTURE_2D, texture);
		glUniformMatrix4fv(glGetUniformLocation(program2, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glUniformMatrix4fv(glGetUniformLocation(program2, "view"), 1, GL_FALSE, glm::value_ptr(view));
		glUniformMatrix4fv(glGetUniformLocation(program2, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

		glUniform3fv(glGetUniformLocation(program2, "lightPos"), 1, glm::value_ptr(lightPos));
		glUniform3fv(glGetUniformLocation(program2, "viewPos"), 1, glm::value_ptr(Camera.Position));
		glUniform3fv(glGetUniformLocation(program2, "lightDirection"), 1, glm::value_ptr(lightDirection));


		glUseProgram(program2);

		glBindVertexArray(VAOs[0]);
		glDrawArrays(GL_TRIANGLES, 0, gl_vertices.size());
		glBindVertexArray(0);

		glfwSwapBuffers(window);
		glfwPollEvents();
		processKeyboard(window);
	}


	glfwDestroyWindow(window);
	glfwTerminate();

}

class House
{
public:

	House(int bufferId) {
		VAOId = bufferId;
		x = 68.0f, y = 34.0f, z = -44.0f, scale = 1.f;

	}

	GLuint program;
	GLuint texture;
	int vertexCount;
	std::vector<Vertex> vertices;
	int VAOId;
	float x, y, z, scale;
	ShadowStruct shadow;
	GLuint shadow_program;

	void init()
	{
		program = CompileShader("triangle.vert", "triangle.frag");

		texture = setup_texture("objs/single-room-building/textures/room.jpeg");
		//texture = setup_texture("objs/house-3d-hd/textures/house_04_diff.png");

		//shadow = setup_shadowmap(SH_MAP_WIDTH, SH_MAP_HEIGHT);
		
		//shadow_program = CompileShader("shadow.vert", "shadow.frag");


		self_study8(vertices);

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

	void renderLoop()
	{
		glUseProgram(program);
		glBindTexture(GL_TEXTURE_2D, texture);

		glUniformMatrix4fv(glGetUniformLocation(program, "projectedLightSpaceMatrix"), 1, GL_FALSE,
			glm::value_ptr(projectedLightSpaceMatrix));
		glUniform3fv(glGetUniformLocation(program, "lightPos"), 1, glm::value_ptr(lightPos));
		glUniform3fv(glGetUniformLocation(program, "camPos"), 1, glm::value_ptr(Camera.Position));
		glUniform3fv(glGetUniformLocation(program, "lightDirection"), 1, glm::value_ptr(lightDirection));
		glUniform3fv(glGetUniformLocation(program, "lightColor"), 1, glm::value_ptr(Sun.col));

		glm::mat4 model = glm::mat4(1.f);
		model = glm::translate(model, glm::vec3(x, y, z));
		glUniformMatrix4fv(glGetUniformLocation(program, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glUniformMatrix4fv(glGetUniformLocation(program, "view"), 1, GL_FALSE, glm::value_ptr(view));
		glUniformMatrix4fv(glGetUniformLocation(program, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

		glUseProgram(program);
		glBindVertexArray(VAOs[VAOId]);
		glDrawArrays(GL_TRIANGLES, 0, vertices.size());
		glBindVertexArray(0);

		//this->processKeyboard();
	}


	void renderShadow()
	{
		glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(0.f, -10.f, -1.f));
		model = glm::scale(model, glm::vec3(20.f, 1.f, 20.f));
		glBindVertexArray(VAOs[VAOId]);
		glDrawArrays(GL_TRIANGLES, 0, vertices.size());
		glBindVertexArray(0);
	}


	
	void processKeyboard()
	{
		if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
		{
			x += 0.1f;
			std::cout << "x " << x << std::endl;
		}

		if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
		{
			x -= 0.1f;
			std::cout << "x " << x << std::endl;
		}

		if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
		{
			y += 0.1f;
			std::cout << "y " << y << std::endl;
		}

		if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
		{
			y -= 0.1f;
			std::cout << "y " << y << std::endl;
		}

		if (glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS)
		{
			z += 0.1f;
			std::cout << "z " << z << std::endl;
		}
		if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS)
		{
			z -= 0.1f;
			std::cout << "z " << z << std::endl;
		}

		if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
		{
			scale += .01f;

		}

		if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
		{
			scale -= .01f;
			if (scale < .01f)
				scale = .01f;
		}
		//std::cout << x << "," << y << "," << z << ',' << scale << std::endl;
	}


};
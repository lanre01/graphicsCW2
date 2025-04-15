#pragma once


class Objects {
public:
	unsigned int buffer;
	unsigned int texture;
	unsigned int vertexArray;
	unsigned int program;
	unsigned int shadowMap;
	std::vector<Vertex> vertices;
	Light light;
	glm::mat4& view;
	glm::mat4& projection;
	SCamera& camera;

public:
	Objects(glm::mat4& view, glm::mat4& projection, SCamera& camera, Light& light)
		:camera(camera),
		view(view),
		projection(projection),
		light(light)
	{
	}
	virtual ~Objects() {};

	virtual void init() {}
	virtual void renderloop(const glm::mat4& projectedLightSpaceMatrix){}
	virtual void renderDepthMap(const glm::mat4& projectedLightSpaceMatrix, unsigned int& shadowProgram) {}
	void setShadowTexture(unsigned int t) { shadowMap = t; }
};

class House : public Objects
{
	float x, y, z, scale;
public:
	House(glm::mat4& view, glm::mat4& projection, SCamera& camera, Light& light)
		: Objects(view, projection, camera, light)
	{
		x = 80.0f, y = -8.7f, z = -8.0f, scale = 1.f;
	}
	void init() 
	{
		glCreateBuffers(1, &buffer);
		glGenVertexArrays(1, &vertexArray);

		program = CompileShader("house.vert", "house.frag");
		texture = setup_texture("objs/single-room-building/textures/room.jpeg");
		loadObj(vertices);
		
		glNamedBufferStorage(buffer, vertices.size() * sizeof(Vertex), vertices.data(), 0);
		glBindVertexArray(vertexArray);
		glBindBuffer(GL_ARRAY_BUFFER, buffer);
		glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(4 * sizeof(float)));//color
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(7 * sizeof(float)));//normal
		glEnableVertexAttribArray(2);
		glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(10 * sizeof(float)));//texture
		glEnableVertexAttribArray(3);
		glBindVertexArray(0);
		
	}

	void renderloop(const glm::mat4& projectedLightSpaceMatrix) override
	{
		glUseProgram(program);
		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, shadowMap);
		glUniform1i(glGetUniformLocation(program, "shadowMap"), 1);


		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, texture);
		glUniform1i(glGetUniformLocation(program, "diffuseTexture"), 0);

		glm::mat4 model = glm::mat4(1.f);
		model = glm::translate(model, glm::vec3(x, y, z));
		glUniformMatrix4fv(glGetUniformLocation(program, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glUniformMatrix4fv(glGetUniformLocation(program, "view"), 1, GL_FALSE, glm::value_ptr(view));
		glUniformMatrix4fv(glGetUniformLocation(program, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

		glUniformMatrix4fv(glGetUniformLocation(program, "projectedLightSpaceMatrix"), 1, GL_FALSE,
			glm::value_ptr(projectedLightSpaceMatrix));
		glUniform3fv(glGetUniformLocation(program, "lightPos"), 1, glm::value_ptr(light.pos));
		glUniform3fv(glGetUniformLocation(program, "camPos"), 1, glm::value_ptr(camera.Position));
		glUniform3fv(glGetUniformLocation(program, "lightDirection"), 1, glm::value_ptr(light.dir));
		glUniform3fv(glGetUniformLocation(program, "lightColor"), 1, glm::value_ptr(light.col));

		glUseProgram(program);
		glBindVertexArray(vertexArray);
		glDrawArrays(GL_TRIANGLES, 0, vertices.size());
		glBindVertexArray(0);
		//processInput();
	}


	void renderDepthMap(const glm::mat4& projectedLightSpaceMatrix, unsigned int& shadowProgram) override
	{
		glm::mat4 model = glm::mat4(1.f);
		model = glm::translate(model, glm::vec3(x, y, z));
		glBindVertexArray(vertexArray);
		glUniformMatrix4fv(glGetUniformLocation(shadowProgram, "projectedLightSpaceMatrix"),
			1, GL_FALSE, glm::value_ptr(projectedLightSpaceMatrix));
		glUniformMatrix4fv(glGetUniformLocation(shadowProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glDrawArrays(GL_TRIANGLES, 0, vertices.size());
	}

private:

	std::vector<Triangle> tris;

	void loadObj(std::vector<Vertex>& vertices)
	{
		const std::string MODEL_PATH = "objs/single-room-building/source/single_room_building.obj";
		//const std::string MODEL_PATH = "objs/house-3d-hd/source/house_04.obj";
		obj_parse(MODEL_PATH.c_str(), &tris);

		for (const auto& tri : tris)
		{
			vertices.push_back(tri.v1);
			vertices.push_back(tri.v2);
			vertices.push_back(tri.v3);
		}
	}

	void processInput()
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
			scale += .1f;

		}

		if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
		{
			scale -= .01f;
			if (scale < .01f)
				scale = .01f;
		}
	}


	

};

class Terrain : public Objects{
	float x, y, z, scale;
public:
	Terrain(glm::mat4& view, glm::mat4& projection, SCamera& camera, Light& light)
		: Objects(view, projection, camera, light)
	{
		x = 55.f, y = -8.0f, z = -370.0f, scale = 1.f;
		
	}
	void init()
	{
		GLuint BUFFERS[2];
		glCreateBuffers(2, BUFFERS);
		glGenVertexArrays(1, &vertexArray);

		buffer = BUFFERS[0];
		indicesBuffer = BUFFERS[1];

			

		program = CompileShader("terrain.vert", "terrain.frag");
		texture = setup_texture("Textures/ground_texture.jpg");


		generateTerrain(128, 4.0f, vertices, indices);
		std::cout << "lawal1 " << indices.size() << std::endl;
		glNamedBufferStorage(buffer, vertices.size() * sizeof(Vertex), vertices.data(), 0);
		glBindVertexArray(vertexArray);

		std::cout << "lawal2 " << indices.size() << std::endl;

		glNamedBufferStorage(indicesBuffer, indices.size() * sizeof(unsigned int), indices.data(), 0);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indicesBuffer);

		glBindBuffer(GL_ARRAY_BUFFER, buffer);
		glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(4 * sizeof(float)));//color
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(7 * sizeof(float)));//normal
		glEnableVertexAttribArray(2);
		glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(10 * sizeof(float)));//texture
		glEnableVertexAttribArray(3);
		glBindVertexArray(0);

	}

	void renderloop(const glm::mat4& projectedLightSpaceMatrix) override
	{
		glUseProgram(program);
		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, shadowMap);
		glUniform1i(glGetUniformLocation(program, "shadowMap"), 1);


		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, texture);
		glUniform1i(glGetUniformLocation(program, "diffuseTexture"), 0);

		glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(x, y, z));
		model = glm::scale(model, glm::vec3(20.f, 1.f, 20.f));
		glUniformMatrix4fv(glGetUniformLocation(program, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glUniformMatrix4fv(glGetUniformLocation(program, "view"), 1, GL_FALSE, glm::value_ptr(view));
		glUniformMatrix4fv(glGetUniformLocation(program, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

		glUniformMatrix4fv(glGetUniformLocation(program, "projectedLightSpaceMatrix"), 1, GL_FALSE,
			glm::value_ptr(projectedLightSpaceMatrix));
		glUniform3fv(glGetUniformLocation(program, "lightPos"), 1, glm::value_ptr(light.pos));
		glUniform3fv(glGetUniformLocation(program, "camPos"), 1, glm::value_ptr(camera.Position));
		glUniform3fv(glGetUniformLocation(program, "lightDirection"), 1, glm::value_ptr(light.dir));
		glUniform3fv(glGetUniformLocation(program, "lightColor"), 1, glm::value_ptr(light.col));

		glUseProgram(program);
		glBindVertexArray(vertexArray);
		glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices.size()), GL_UNSIGNED_INT, 0);
		glBindVertexArray(0);
		//processInput();
	}


	void renderDepthMap(const glm::mat4& projectedLightSpaceMatrix, unsigned int& shadowProgram) override
	{
		glm::mat4 model = glm::mat4(1.f);
		model = glm::translate(model, glm::vec3(x, y, z));
		glBindVertexArray(vertexArray);
		glUniformMatrix4fv(glGetUniformLocation(shadowProgram, "projectedLightSpaceMatrix"),
			1, GL_FALSE, glm::value_ptr(projectedLightSpaceMatrix));
		glUniformMatrix4fv(glGetUniformLocation(shadowProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices.size()), GL_UNSIGNED_INT, 0);
	}

private:

	std::vector<unsigned int> indices;
	unsigned int indicesBuffer, indecesVertexArray;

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

		std::cout << "lawal " << indices.size() << std::endl;
	}

	void processInput()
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
			scale += .1f;

		}

		if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
		{
			scale -= .01f;
			if (scale < .01f)
				scale = .01f;
		}
	}


};

class Moon : public Objects
{
	float x, y, z, scale, rotate;
public:
	Moon(glm::mat4& view, glm::mat4& projection, SCamera& camera, Light& light)
		: Objects(view, projection, camera, light)
	{
		x = 25.0f, y = 1036.0f, z = 2319.0f, scale = 100.f, rotate = 0;
	}
	void init()
	{
		
		glCreateBuffers(1, &buffer);
		glGenVertexArrays(1, &vertexArray);

		program = CompileShader("moon.vert", "moon.frag");
		texture = setup_texture("Textures/moon_texture.jpg");


		CreateSphere(64, 32, 1.0f, vertexCount, vertices);

		
		glNamedBufferStorage(buffer, vertices.size() * sizeof(Vertex), vertices.data(), 0);
		glBindVertexArray(vertexArray);


		glBindBuffer(GL_ARRAY_BUFFER, buffer);
		glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(4 * sizeof(float)));//color
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(7 * sizeof(float)));//normal
		glEnableVertexAttribArray(2);
		glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(10 * sizeof(float)));//texture
		glEnableVertexAttribArray(3);
		glBindVertexArray(0);

	}

	void renderloop(const glm::mat4& projectedLightSpaceMatrix) override
	{
		glUseProgram(program);
		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, shadowMap);
		glUniform1i(glGetUniformLocation(program, "shadowMap"), 1);


		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, texture);
		glUniform1i(glGetUniformLocation(program, "diffuseTexture"), 0);

		glm::mat4 model = glm::translate(glm::mat4(1.f), glm::vec3(x, y, z));

		model = glm::scale(model, glm::vec3(scale));
		model = glm::rotate(model, glm::radians(rotate), glm::vec3(0.f, 1.f, 0.f));

		glUniformMatrix4fv(glGetUniformLocation(program, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glUniformMatrix4fv(glGetUniformLocation(program, "view"), 1, GL_FALSE, glm::value_ptr(view));
		glUniformMatrix4fv(glGetUniformLocation(program, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

		glUniformMatrix4fv(glGetUniformLocation(program, "projectedLightSpaceMatrix"), 1, GL_FALSE,
			glm::value_ptr(projectedLightSpaceMatrix));
		glUniform3fv(glGetUniformLocation(program, "lightPos"), 1, glm::value_ptr(light.pos));
		glUniform3fv(glGetUniformLocation(program, "camPos"), 1, glm::value_ptr(camera.Position));
		glUniform3fv(glGetUniformLocation(program, "lightDirection"), 1, glm::value_ptr(light.dir));
		glUniform3fv(glGetUniformLocation(program, "lightColor"), 1, glm::value_ptr(light.col));

		glUseProgram(program);
		glBindVertexArray(vertexArray);
		glDrawArrays(GL_TRIANGLES, 0, vertexCount);
		glBindVertexArray(0);
		rotateMoon();

	}


	void renderDepthMap(const glm::mat4& projectedLightSpaceMatrix, unsigned int& shadowProgram) override
	{
		glm::mat4 model = glm::mat4(1.f);
		model = glm::translate(model, glm::vec3(x, y, z));
		glBindVertexArray(vertexArray);
		glUniformMatrix4fv(glGetUniformLocation(shadowProgram, "projectedLightSpaceMatrix"),
			1, GL_FALSE, glm::value_ptr(projectedLightSpaceMatrix));
		glUniformMatrix4fv(glGetUniformLocation(shadowProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glDrawArrays(GL_TRIANGLES, 0, vertices.size());
	}

private:

	int vertexCount;
	float orbitRadius = 4000.f;       // distance from Earth
	float orbitSpeed = 0.01f;         // how fast it orbits
	float orbitAngle = 0.0f;
	glm::vec3 earthPos = glm::vec3(0.f, 1036.f, -2319.0f); // Earth's fixed position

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

class Tree : public Objects
{
	float x, y, z, scale, rotate;
public:
	Tree(glm::mat4& view, glm::mat4& projection, SCamera& camera, Light& light)
		: Objects(view, projection, camera, light)
	{
		x = 458.0f, y = -14.0f, z = 236.0f, scale = 1.f, rotate = 0.01f;
	}

	void init()
	{

		glCreateBuffers(1, &buffer);
		glGenVertexArrays(1, &vertexArray);

		program = CompileShader("tree.vert", "tree.frag");
		texture = setup_texture("objs/tree/textures/body.jpeg");

		loadObj(vertices);

		if (textures.empty()) {
			textures["default"] = setup_texture("objs/tree/textures/body.jpeg");
		}

		


		glNamedBufferStorage(buffer, vertices.size() * sizeof(Vertex), vertices.data(), 0);
		glBindVertexArray(vertexArray);


		glBindBuffer(GL_ARRAY_BUFFER, buffer);
		glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(4 * sizeof(float)));//color
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(7 * sizeof(float)));//normal
		glEnableVertexAttribArray(2);
		glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(10 * sizeof(float)));//texture
		glEnableVertexAttribArray(3);
		glBindVertexArray(0);

	}

	void renderloop(const glm::mat4& projectedLightSpaceMatrix) override
	{
		glUseProgram(program);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, shadowMap);
		glUniform1i(glGetUniformLocation(program, "shadowMap"), 0);


		
		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, texture);
		glUniform1i(glGetUniformLocation(program, "diffuseTexture"), 1);

		

		glm::mat4 model = glm::translate(glm::mat4(1.f), glm::vec3(x, y, z));

		model = glm::scale(model, glm::vec3(scale));

		glUniformMatrix4fv(glGetUniformLocation(program, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glUniformMatrix4fv(glGetUniformLocation(program, "view"), 1, GL_FALSE, glm::value_ptr(view));
		glUniformMatrix4fv(glGetUniformLocation(program, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

		glUniformMatrix4fv(glGetUniformLocation(program, "projectedLightSpaceMatrix"), 1, GL_FALSE,
			glm::value_ptr(projectedLightSpaceMatrix));
		glUniform3fv(glGetUniformLocation(program, "lightPos"), 1, glm::value_ptr(light.pos));
		glUniform3fv(glGetUniformLocation(program, "camPos"), 1, glm::value_ptr(camera.Position));
		glUniform3fv(glGetUniformLocation(program, "lightDirection"), 1, glm::value_ptr(light.dir));
		glUniform3fv(glGetUniformLocation(program, "lightColor"), 1, glm::value_ptr(light.col));

		int i = 0;
		for (const auto& [texname, texture] : textures)
		{
			const auto& mat = material_groups[i].material;

			glActiveTexture(GL_TEXTURE1);
			glBindTexture(GL_TEXTURE_2D, textures[texname]);
			glUniform1i(glGetUniformLocation(program, "diffuseTexture"), 1);
			
			glUniform3fv(glGetUniformLocation(program, "ambient"), 1, glm::value_ptr(mat.ambient));
			glUniform3fv(glGetUniformLocation(program, "diffuse"), 1, glm::value_ptr(mat.diffuse));
			glUniform3fv(glGetUniformLocation(program, "ambient"), 1, glm::value_ptr(mat.specular));
			glUniform1i(glGetUniformLocation(program, "shininess"), mat.shininess);
			glUniform1i(glGetUniformLocation(program, "opacity"), mat.opacity);
			glBindVertexArray(vertexArray);
			glDrawArrays(GL_TRIANGLES, texturesIndex[i], texturesIndex[i+1]);
			i++;
		}

		model = glm::translate(glm::mat4(1.f), glm::vec3(-x, y, z));

		model = glm::scale(model, glm::vec3(scale));
		glUniformMatrix4fv(glGetUniformLocation(program, "model"), 1, GL_FALSE, glm::value_ptr(model));
		i = 0;
		for (const auto& [texname, texture] : textures)
		{
			const auto& mat = material_groups[i].material;

			glActiveTexture(GL_TEXTURE1);
			glBindTexture(GL_TEXTURE_2D, textures[texname]);
			glUniform1i(glGetUniformLocation(program, "diffuseTexture"), 1);
			glBindVertexArray(vertexArray);

			glUniform3fv(glGetUniformLocation(program, "ambient"), 1, glm::value_ptr(mat.ambient));
			glUniform3fv(glGetUniformLocation(program, "diffuse"), 1, glm::value_ptr(mat.diffuse));
			glUniform3fv(glGetUniformLocation(program, "ambient"), 1, glm::value_ptr(mat.specular));
			glUniform1i(glGetUniformLocation(program, "shininess"), mat.shininess);
			glUniform1i(glGetUniformLocation(program, "opacity"), mat.opacity);

			glBindVertexArray(vertexArray);
			glDrawArrays(GL_TRIANGLES, texturesIndex[i], texturesIndex[i+1]);
			i++;
		}
		
		
		//processInput();
	}


	void renderDepthMap(const glm::mat4& projectedLightSpaceMatrix, unsigned int& shadowProgram) override
	{
		glm::mat4 model = glm::mat4(1.f);
		model = glm::translate(model, glm::vec3(x, y, z));
		model = glm::scale(model, glm::vec3(scale));
		glBindVertexArray(vertexArray);
		glUniformMatrix4fv(glGetUniformLocation(shadowProgram, "projectedLightSpaceMatrix"),
			1, GL_FALSE, glm::value_ptr(projectedLightSpaceMatrix));
		glUniformMatrix4fv(glGetUniformLocation(shadowProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glDrawArrays(GL_TRIANGLES, 0, vertices.size());

		model = glm::translate(model, glm::vec3(-x, y, z));
		model = glm::scale(model, glm::vec3(scale));
		glBindVertexArray(vertexArray);
		glUniformMatrix4fv(glGetUniformLocation(shadowProgram, "projectedLightSpaceMatrix"),
			1, GL_FALSE, glm::value_ptr(projectedLightSpaceMatrix));
		glUniformMatrix4fv(glGetUniformLocation(shadowProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glDrawArrays(GL_TRIANGLES, 0, vertices.size());
	}



private:

	std::vector<Triangle> tris;
	std::unordered_map<std::string, std::vector<Triangle>> materialGroups;
	std::unordered_map<std::string, GLuint> textures;

	std::vector<MaterialGroup> material_groups;

	std::vector<int> texturesIndex;

	void loadObj(std::vector<Vertex>& vertices)
	{

		const std::string MODEL_PATH = "objs/tree/source/jasmim_manga.obj";
		obj_parse(MODEL_PATH.c_str(), &tris, nullptr, &material_groups);

		std::cout << material_groups.size() << std::endl;
		

		for (int i = 0; i < tris.size(); i++) {
			
			materialGroups[tris[i].material.diffuse_texname].push_back(tris[i]);
		}

		texturesIndex.push_back(0);

		for (const auto& mg : material_groups)
		{
			texturesIndex.push_back(mg.tris.size() + texturesIndex.back());

			if (!mg.material.diffuse_texname.empty()) {
				std::string path = "objs/tree/source/" + mg.material.diffuse_texname;
				textures[mg.material.diffuse_texname] = setup_texture(path.c_str());
			}
			else {
				textures["default"] = createDefaultTexture();
			}

			for (const auto& tri : mg.tris)
			{
				vertices.push_back(tri.v1);
				vertices.push_back(tri.v2);
				vertices.push_back(tri.v3);
			}



		}
		/*
		for (const auto& [texname, triangles] : materialGroups)
		{
			texturesIndex.push_back(triangles.size() + texturesIndex.back());

			if (!texname.empty()) {
				std::string path = "objs/tree/source/" + texname;
				textures[texname] = setup_texture(path.c_str());
			}

			for (const auto& tri : triangles)
			{
				vertices.push_back(tri.v1);
				vertices.push_back(tri.v2);
				vertices.push_back(tri.v3);
			}



		}*/
		
		std::for_each(texturesIndex.begin(), texturesIndex.end(), [](int t) {printf("%i,", t); });


	}

	unsigned int createDefaultTexture() {
		unsigned int defaultTexture;
		unsigned char whitePixel[3] = { 255, 255, 255 }; // RGB white color
		glGenTextures(1, &defaultTexture);
		glBindTexture(GL_TEXTURE_2D, defaultTexture);

		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 1, 1, 0, GL_RGB, GL_UNSIGNED_BYTE, whitePixel);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		return defaultTexture;
	}


	void processInput()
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
			scale += .1f;

		}

		if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
		{
			scale -= .01f;
			if (scale < .01f)
				scale = .01f;
		}
	}


};

// TODO - pass in the ambient, diffuse and specular colors directly instead of using just color;

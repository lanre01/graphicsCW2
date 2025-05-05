#pragma once
#include <filesystem>
namespace fs = std::filesystem;

float bulbPower = 500000.0f;
float bulbEfficiency = 50.f;


class Objects {
public:
	unsigned int buffer;
	unsigned int texture;
	unsigned int vertexArray;
	unsigned int program;
	unsigned int shadowMap;
	unsigned int cubeMap;
	std::vector<Vertex> vertices;
	Light* light;
	glm::mat4& view;
	glm::mat4& projection;
	SCamera& camera;
	

public:
	Objects(glm::mat4& view, glm::mat4& projection, SCamera& camera, Light* light)
		:camera(camera),
		view(view),
		projection(projection),
		light(light)
	{
	}
	virtual ~Objects() {};

	virtual void init() {}
	virtual void renderloop(const glm::mat4& projectedLightSpaceMatrix, std::vector<float>&  shadowCascadeLevels,
		const unsigned int cascadeTexture){}
	virtual void renderDepthMap(const glm::mat4& projectedLightSpaceMatrix, const unsigned int shadowProgram) {}
	void setShadowTexture(unsigned int shadow, unsigned int cubeShadow) { shadowMap = shadow;  cubeMap = cubeShadow; }
	virtual void renderCubeMap(const unsigned int shadowProgram) {}
	virtual void renderCascadeMap(const unsigned int shadowProgram) {}
};

class House : public Objects
{
	float x, y, z, scale;
public:
	House(glm::mat4& view, glm::mat4& projection, SCamera& camera, Light* light)
		: Objects(view, projection, camera, light)
	{
		x = 57.0f, y = 45.f, z = -10.0f, scale = 1.20f;
	}
	void init() 
	{
		glCreateBuffers(1, &buffer);
		glGenVertexArrays(1, &vertexArray);

		program = CompileShader("house.vert", "house.frag");
		texture = setup_texture("objs/single-room-building/textures/room.jpeg");
		normalMap = setup_texture("objs/single-room-building/textures/NormalMap.jpg");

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
		glVertexAttribPointer(4, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(12 * sizeof(float)));//tangent
		glEnableVertexAttribArray(4);
		glVertexAttribPointer(5, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(15 * sizeof(float)));//texture
		glEnableVertexAttribArray(5);


		glBindVertexArray(0);
		
	}

	void  renderloop(const glm::mat4& projectedLightSpaceMatrix, std::vector<float>&  shadowCascadeLevels,
		const unsigned int cascadeTexture)override
	{
		glUseProgram(program);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, shadowMap);
		glUniform1i(glGetUniformLocation(program, "shadowMap"), 0);


		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, texture);
		glUniform1i(glGetUniformLocation(program, "diffuseTexture"), 1);

		glActiveTexture(GL_TEXTURE2);
		glBindTexture(GL_TEXTURE_CUBE_MAP, cubeMap);
		glUniform1i(glGetUniformLocation(program, "cubeMap"), 2);
		
		glActiveTexture(GL_TEXTURE3);
		glBindTexture(GL_TEXTURE_2D, normalMap);
		glUniform1i(glGetUniformLocation(program, "normalMap"), 3);


		glm::mat4 model = glm::mat4(1.f);
		model = glm::translate(model, glm::vec3(x, y, z));
		model = glm::scale(model, glm::vec3(scale));
		glUniformMatrix4fv(glGetUniformLocation(program, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glUniformMatrix4fv(glGetUniformLocation(program, "view"), 1, GL_FALSE, glm::value_ptr(view));
		glUniformMatrix4fv(glGetUniformLocation(program, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

		glUniformMatrix4fv(glGetUniformLocation(program, "projectedLightSpaceMatrix"), 1, GL_FALSE,
			glm::value_ptr(projectedLightSpaceMatrix));
		glUniform3fv(glGetUniformLocation(program, "camPos"), 1, glm::value_ptr(camera.Position));
		glUniform3fv(glGetUniformLocation(program, "lightDirection"), 1, glm::value_ptr(light->dir));
		glUniform3fv(glGetUniformLocation(program, "lightPos"), 1, glm::value_ptr(light->pos));
		glUniform3fv(glGetUniformLocation(program, "lightColor"), 1, glm::value_ptr(light->col));
		glUniform3fv(glGetUniformLocation(program, "ambient"), 1, glm::value_ptr(material.ambient));
		glUniform3fv(glGetUniformLocation(program, "diffuse"), 1, glm::value_ptr(material.diffuse));
		glUniform3fv(glGetUniformLocation(program, "specular"), 1, glm::value_ptr(material.specular));
		glUniform1f(glGetUniformLocation(program, "shininess"), material.shininess);
		glUniform1f(glGetUniformLocation(program, "opacity"), material.opacity);
		glUniform3fv(glGetUniformLocation(program, "bulbColor"), 1, glm::value_ptr(BulbLight.col));
		glUniform1f(glGetUniformLocation(program, "bulbLightRadius"), 10000.f);
		glUniform3fv(glGetUniformLocation(program, "bulbPos"), 1, glm::value_ptr(BulbLight.pos));
		glUniform1f(glGetUniformLocation(program, "bulbPower"), bulbPower);
		glUniform1f(glGetUniformLocation(program, "bulbEfficiency"), bulbEfficiency);
		glUniform1f(glGetUniformLocation(program, "camera_far_plane"), FAR_POINT);


		glUniform1f(glGetUniformLocation(program, "far_plane"), CUBE_MAP_FAR_PLANE);

		glUseProgram(program);
		glBindVertexArray(vertexArray);
		glDrawArrays(GL_TRIANGLES, 0, vertices.size());
		glBindVertexArray(0);
		//processInput();
	}


	void renderDepthMap(const glm::mat4& projectedLightSpaceMatrix, const unsigned int shadowProgram) override
	{
		glBindVertexArray(vertexArray);
		glm::mat4 model = glm::mat4(1.f);
		model = glm::translate(model, glm::vec3(x, y, z));
		model = glm::scale(model, glm::vec3(scale));
		
		glUniformMatrix4fv(glGetUniformLocation(shadowProgram, "projectedLightSpaceMatrix"),
			1, GL_FALSE, glm::value_ptr(projectedLightSpaceMatrix));
		glUniformMatrix4fv(glGetUniformLocation(shadowProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glDrawArrays(GL_TRIANGLES, 0, vertices.size());
		glBindVertexArray(0);
	}

	void renderCubeMap(const unsigned int shadowProgram) override
	{
		glBindVertexArray(vertexArray);
		glm::mat4 model = glm::mat4(1.f);
		model = glm::translate(model, glm::vec3(x, y, z));
		model = glm::scale(model, glm::vec3(scale));

		glUniformMatrix4fv(glGetUniformLocation(shadowProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glDrawArrays(GL_TRIANGLES, 0, vertices.size());
		glBindVertexArray(0);
	}

	void renderCascadeMap(const unsigned int shadowProgram) override 
	{
		glBindVertexArray(vertexArray);
		glm::mat4 model = glm::mat4(1.f);
		model = glm::translate(model, glm::vec3(x, y, z));
		model = glm::scale(model, glm::vec3(scale));
		glUniformMatrix4fv(glGetUniformLocation(shadowProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glDrawArrays(GL_TRIANGLES, 0, vertices.size());
		glBindVertexArray(0);
	}


private:
	unsigned int normalMap;
	std::vector<Triangle> tris;
	std::unordered_map<std::string, GLuint> textures;

	std::vector<MaterialGroup> material_groups;

	std::vector<int> texturesIndex;
	Material material;
	

	void loadObj(std::vector<Vertex>& vertices)
	{

		const std::string MODEL_PATH = "objs/single-room-building/source/single_room_building.obj";
		obj_parse(MODEL_PATH.c_str(), &tris, nullptr, &material_groups);


		texturesIndex.push_back(0);
		material = material_groups[0].material;

		if (glm::length(material.ambient) <= 0.001)
		{
			material.ambient = glm::vec3(0.1);
		}

		for (const auto& tri : tris)
		{
			vertices.push_back(tri.v1);
			vertices.push_back(tri.v2);
			vertices.push_back(tri.v3);
		}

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

class Terrain : public Objects{
	float x, y, z, scale;
public:
	Terrain(glm::mat4& view, glm::mat4& projection, SCamera& camera, Light* light)
		: Objects(view, projection, camera, light)
	{
		x = 0.f, y = -3.0f, z = -100.0f, scale = 1.f;
		
	}
	void init()
	{
		GLuint BUFFERS[2];
		glCreateBuffers(2, BUFFERS);
		glGenVertexArrays(1, &vertexArray);

		buffer = BUFFERS[0];
		indicesBuffer = BUFFERS[1];

			
		program = CompileShader("phong.vert", "phong.frag");
		

		const char* images[] =
		{
			"Textures/ground_mipmap/4000x2828.png",
			"Textures/ground_mipmap/2000x1414.png",
			"Textures/ground_mipmap/1000x707.png",
			"Textures/ground_mipmap/500x354.png",
			"Textures/ground_mipmap/250x177.png",
			"Textures/ground_mipmap/125x89.png",
			
		};

		
		//texture = setup_texture("Textures/ground_mipmap/4000x2828.png");
		texture = setup_texture("Textures/ground_texture.jpg");
		//texture = setup_mipmaps(images, 6);

		generateTerrain(128, 4.0f, vertices, indices);
		glNamedBufferStorage(buffer, vertices.size() * sizeof(Vertex), vertices.data(), 0);
		glBindVertexArray(vertexArray);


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

	void  renderloop(const glm::mat4& projectedLightSpaceMatrix, std::vector<float>&  shadowCascadeLevels,
		const unsigned int cascadeTexture)override
	{
		glUseProgram(program);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, shadowMap);
		glUniform1i(glGetUniformLocation(program, "shadowMap"), 0);


		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, texture);
		glUniform1i(glGetUniformLocation(program, "diffuseTexture"), 1);

		glActiveTexture(GL_TEXTURE2);
		glBindTexture(GL_TEXTURE_CUBE_MAP, cubeMap);
		glUniform1i(glGetUniformLocation(program, "cubeMap"), 2);

		glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(x, y, z));
		model = glm::scale(model, glm::vec3(20.f, 5.f, 20.f));
		//model = glm::rotate(model, glm::radians(90.f), glm::vec3(0.f, 1.f, 0.f));
		glUniformMatrix4fv(glGetUniformLocation(program, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glUniformMatrix4fv(glGetUniformLocation(program, "view"), 1, GL_FALSE, glm::value_ptr(view));
		glUniformMatrix4fv(glGetUniformLocation(program, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

		glUniformMatrix4fv(glGetUniformLocation(program, "projectedLightSpaceMatrix"), 1, GL_FALSE,
			glm::value_ptr(projectedLightSpaceMatrix));
		glUniform3fv(glGetUniformLocation(program, "camPos"), 1, glm::value_ptr(camera.Position));
		glUniform3fv(glGetUniformLocation(program, "lightDirection"), 1, glm::value_ptr(light->dir));
		glUniform3fv(glGetUniformLocation(program, "lightPos"), 1, glm::value_ptr(light->pos));
		glUniform3fv(glGetUniformLocation(program, "lightColor"), 1, glm::value_ptr(light->col));
		glUniform3fv(glGetUniformLocation(program, "bulbColor"), 1, glm::value_ptr(BulbLight.col));
		glUniform1f(glGetUniformLocation(program, "bulbLightRadius"), 10000.f);
		glUniform3fv(glGetUniformLocation(program, "bulbPos"), 1, glm::value_ptr(BulbLight.pos));
		glUniform1f(glGetUniformLocation(program, "bulbPower"), bulbPower);
		glUniform1f(glGetUniformLocation(program, "bulbEfficiency"), 1.0f);
		glUniform1f(glGetUniformLocation(program, "far_plane"), CUBE_MAP_FAR_PLANE);

		glUseProgram(program);
		glBindVertexArray(vertexArray);
		glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices.size()), GL_UNSIGNED_INT, 0);
		glBindVertexArray(0);
		//processInput();
	}


	void renderDepthMap(const glm::mat4& projectedLightSpaceMatrix, const unsigned int shadowProgram) override
	{
		glm::mat4 model = glm::mat4(1.f);
		model = glm::translate(model, glm::vec3(x, y, z));
		model = glm::scale(model, glm::vec3(20.f, 5.f, 20.f));
		//model = glm::rotate(model, glm::radians(90.f), glm::vec3(0.f, 1.f, 0.f));
		glBindVertexArray(vertexArray);
		glUniformMatrix4fv(glGetUniformLocation(shadowProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices.size()), GL_UNSIGNED_INT, 0);
		glBindVertexArray(0);
	}

	void renderCubeMap(const unsigned int shadowProgram) override
	{
		glm::mat4 model = glm::mat4(1.f);
		model = glm::translate(model, glm::vec3(x, y, z));
		model = glm::scale(model, glm::vec3(20.f, 5.f, 20.f));
		//model = glm::rotate(model, glm::radians(90.f), glm::vec3(0.f, 1.f, 0.f));
		glBindVertexArray(vertexArray);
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
	Moon(glm::mat4& view, glm::mat4& projection, SCamera& camera, Light* light)
		: Objects(view, projection, camera, light)
	{
		x = -3987.52, y = 2036.0f, z = -2634.73f, scale = 400.f, rotate = 0;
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
		
		initialLightDir = glm::vec3(1.0f, 0.0f, 0.0f);
	}

	void  renderloop(const glm::mat4& projectedLightSpaceMatrix, std::vector<float>&  shadowCascadeLevels,
		const unsigned int cascadeTexture)override
	{
		rotateMoon();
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
		glUniform3fv(glGetUniformLocation(program, "camPos"), 1, glm::value_ptr(camera.Position));
		glUniform3fv(glGetUniformLocation(program, "lightDirection"), 1, glm::value_ptr(light->dir));
		glUniform3fv(glGetUniformLocation(program, "lightPos"), 1, glm::value_ptr(light->pos));
		glUniform3fv(glGetUniformLocation(program, "lightColor"), 1, glm::value_ptr(light->col));

		glUseProgram(program);
		glBindVertexArray(vertexArray);
		glDrawArrays(GL_TRIANGLES, 0, vertexCount);
		glBindVertexArray(0);
		

	}


private:

	int vertexCount;
	float orbitRadius = 4000.f;       // distance from Earth
	float orbitSpeed = 0.01f;         // how fast it orbits
	float orbitAngle = 0.0f;
	float rotateSpeed = 0.01f;
	glm::vec3 initialLightDir;

	glm::vec3 earthPos = glm::vec3(0.f, 1036.f, -2319.0f); // Earth's fixed position

	glm::vec3 getPosition()
	{
		return glm::vec3(x, y, z);
	}

	void rotateMoon()
	{	
		


		orbitAngle += orbitSpeed;
		rotate += rotateSpeed;
		//std::cout << "Orbit angle is " << orbitAngle << std::endl;

		if (orbitAngle >= 360)
			orbitAngle = 0;
		if (rotate >= 360)
			rotate = 0;
	
		x = earthPos.x + orbitRadius * cos(DEG2RAD(orbitAngle));
		z = earthPos.z + orbitRadius * sin(DEG2RAD(-orbitAngle));
		y = earthPos.y;

	

		
		
		
		/*glm::mat3 newLigthDirMat = glm::rotate(glm::mat4(1.f), glm::radians(rotate), glm::vec3(1.0f, .0f, .0f));
		glm::vec3 newLightDir = newLigthDirMat * glm::vec3(1.0f, .0f, .0f);
		light->updateLightDir(newLightDir);
		light->updateLightPos(glm::vec3(x, y, z));
		*/
		// Create a rotation matrix that matches the moon's rotation around Y-axis
		glm::mat4 rotationMatrix = glm::rotate(glm::mat4(1.0f), glm::radians(rotate), glm::vec3(0.0f, 1.0f, 0.0f));

		// Apply the rotation to the initial light direction
		// This will make the light rotate with the moon, keeping the same face illuminated
		glm::vec3 newLightDir = glm::vec3(rotationMatrix * glm::vec4(initialLightDir, 0.0f));

		// Update the light direction
		light->updateLightDir(glm::normalize(newLightDir));

		// If you want the light to be positioned at a distance from the moon in the light direction:
		glm::vec3 moonPos = glm::vec3(x, y, z);
		//glm::vec3 lightPos = moonPos - newLightDir * 1000.0f; // Position light in opposite direction of light vector
		light->updateLightPos(moonPos);


	}
};

class Tree : public Objects
{
	float x, y, z, x2, y2, z2, scale, rotate;
public:
	Tree(glm::mat4& view, glm::mat4& projection, SCamera& camera, Light* light)
		: Objects(view, projection, camera, light)
	{
		x = 246.0f, y = 22.0f, z = 10.0f, scale = 1.0f, rotate = 0.01f;
		x2 = -353, y2 = 22.f, z2 = 10.f;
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

	void  renderloop(const glm::mat4& projectedLightSpaceMatrix, std::vector<float>&  shadowCascadeLevels,
		const unsigned int cascadeTexture)override
	{
		glUseProgram(program);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, shadowMap);
		glUniform1i(glGetUniformLocation(program, "shadowMap"), 0);


		
		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, texture);
		glUniform1i(glGetUniformLocation(program, "diffuseTexture"), 1);

		glActiveTexture(GL_TEXTURE2);
		glBindTexture(GL_TEXTURE_CUBE_MAP, cubeMap);
		glUniform1i(glGetUniformLocation(program, "cubeMap"), 2);
		
		glm::mat4 model = glm::translate(glm::mat4(1.f), glm::vec3(x, y, z));

		model = glm::scale(model, glm::vec3(scale));

		glUniformMatrix4fv(glGetUniformLocation(program, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glUniformMatrix4fv(glGetUniformLocation(program, "view"), 1, GL_FALSE, glm::value_ptr(view));
		glUniformMatrix4fv(glGetUniformLocation(program, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

		glUniformMatrix4fv(glGetUniformLocation(program, "projectedLightSpaceMatrix"), 1, GL_FALSE,
			glm::value_ptr(projectedLightSpaceMatrix));
		glUniform3fv(glGetUniformLocation(program, "bulbPos"), 1, glm::value_ptr(BulbLight.pos));
		glUniform3fv(glGetUniformLocation(program, "camPos"), 1, glm::value_ptr(camera.Position));
		glUniform3fv(glGetUniformLocation(program, "lightDirection"), 1, glm::value_ptr(light->dir));
		glUniform3fv(glGetUniformLocation(program, "lightPos"), 1, glm::value_ptr(light->pos));
		glUniform3fv(glGetUniformLocation(program, "lightColor"), 1, glm::value_ptr(light->col));
		glUniform3fv(glGetUniformLocation(program, "bulbColor"), 1, glm::value_ptr(BulbLight.col));
		glUniform1f(glGetUniformLocation(program, "bulbLightRadius"), 10000.f);


		glUniform1f(glGetUniformLocation(program, "bulbPower"), bulbPower);
		glUniform1f(glGetUniformLocation(program, "bulbEfficiency"), bulbEfficiency);
		glUniform1f(glGetUniformLocation(program, "far_plane"), CUBE_MAP_FAR_PLANE);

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
			glUniform1f(glGetUniformLocation(program, "shininess"), mat.shininess);
			glUniform1f(glGetUniformLocation(program, "opacity"), mat.opacity);
			glBindVertexArray(vertexArray);
			glDrawArrays(GL_TRIANGLES, texturesIndex[i], texturesIndex[i+1]);
			i++;
		}

		model = glm::translate(glm::mat4(1.f), glm::vec3(x2, y2, z2));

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
			glUniform3fv(glGetUniformLocation(program, "specular"), 1, glm::value_ptr(mat.specular));
			glUniform1f(glGetUniformLocation(program, "shininess"), mat.shininess);
			glUniform1f(glGetUniformLocation(program, "opacity"), mat.opacity);

			glBindVertexArray(vertexArray);
			glDrawArrays(GL_TRIANGLES, texturesIndex[i], texturesIndex[i+1]);
			i++;
		}
		
		glBindVertexArray(0);
		//processInput();
	}


	void renderDepthMap(const glm::mat4& projectedLightSpaceMatrix, const unsigned int shadowProgram) override
	{
		glm::mat4 model = glm::mat4(1.f);
		model = glm::translate(model, glm::vec3(x, y, z));
		model = glm::scale(model, glm::vec3(scale));
		glBindVertexArray(vertexArray);
		glUniformMatrix4fv(glGetUniformLocation(shadowProgram, "projectedLightSpaceMatrix"),
			1, GL_FALSE, glm::value_ptr(projectedLightSpaceMatrix));
		glUniformMatrix4fv(glGetUniformLocation(shadowProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glDrawArrays(GL_TRIANGLES, 0, vertices.size());

		model = glm::translate(glm::mat4(1.f), glm::vec3(x2, y2, z2));
		model = glm::scale(model, glm::vec3(scale));
		glBindVertexArray(vertexArray);
		glUniformMatrix4fv(glGetUniformLocation(shadowProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glDrawArrays(GL_TRIANGLES, 0, vertices.size());
		glBindVertexArray(0);
	}

	void renderCubeMap(const unsigned int shadowProgram) override
	{
		glm::mat4 model = glm::mat4(1.f);
		model = glm::translate(model, glm::vec3(x, y, z));
		model = glm::scale(model, glm::vec3(scale));
		glBindVertexArray(vertexArray);
		glUniformMatrix4fv(glGetUniformLocation(shadowProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glDrawArrays(GL_TRIANGLES, 0, vertices.size());

		model = glm::translate(glm::mat4(1.f), glm::vec3(x2, y2, z2));
		model = glm::scale(model, glm::vec3(scale));
		glBindVertexArray(vertexArray);
		glUniformMatrix4fv(glGetUniformLocation(shadowProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glDrawArrays(GL_TRIANGLES, 0, vertices.size());
		glBindVertexArray(0);
	}
	void renderCascadeMap(const unsigned int shadowProgram) 
	{
		glm::mat4 model = glm::mat4(1.f);
		model = glm::translate(model, glm::vec3(x, y, z));
		model = glm::scale(model, glm::vec3(scale));
		glBindVertexArray(vertexArray);
		glUniformMatrix4fv(glGetUniformLocation(shadowProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glDrawArrays(GL_TRIANGLES, 0, vertices.size());

		model = glm::translate(glm::mat4(1.f), glm::vec3(x2, y2, z2));
		model = glm::scale(model, glm::vec3(scale));
		glBindVertexArray(vertexArray);
		glUniformMatrix4fv(glGetUniformLocation(shadowProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glDrawArrays(GL_TRIANGLES, 0, vertices.size());
		glBindVertexArray(0);
	}


private:

	std::vector<Triangle> tris;

	std::unordered_map<std::string, GLuint> textures;

	std::vector<MaterialGroup> material_groups;

	std::vector<int> texturesIndex;

	void loadObj(std::vector<Vertex>& vertices)
	{

		const std::string MODEL_PATH = "objs/tree/source/jasmim_manga.obj";
		obj_parse(MODEL_PATH.c_str(), &tris, nullptr, &material_groups);
		

		texturesIndex.push_back(0);

		for (const auto& mg : material_groups)
		{
			texturesIndex.push_back(mg.tris.size() + texturesIndex.back());

			if (!mg.material.diffuse_texname.empty()) {
				std::string path = "objs/tree/source/" + mg.material.diffuse_texname;
				textures[mg.material.diffuse_texname] = setup_texture(path.c_str());
			}
			else {
				//textures["default"] = createDefaultTexture();
				textures["default"] = setup_texture("objs/tree/textures/body.jpeg");
			}

			for (const auto& tri : mg.tris)
			{
				vertices.push_back(tri.v1);
				vertices.push_back(tri.v2);
				vertices.push_back(tri.v3);
			}
		}
		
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
			x2 += 0.1f;
			std::cout << "x " << x << ", x2 " << x2 << std::endl;
		}

		if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
		{
			x -= 0.1f;
			x2 -= 0.1f;
			std::cout << "x " << x << ", x2 " << x2 << std::endl;
		}

		if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
		{
			y += 0.1f;
			y2 += 0.1f;
			std::cout << "y " << y << ", y2 " << y2 << std::endl;
		}

		if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
		{
			y -= 0.1f;
			y2 -= 0.1f;
			std::cout << "y " << y << ", y2 " << y2 << std::endl;
		}

		if (glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS)
		{
			z += 0.1f;
			z2 += 0.1f;
			std::cout << "z " << z << ", z2 " << z2 << std::endl;
		}
		if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS)
		{
			z -= 0.1f;
			z2 -= 0.1f;
			std::cout << "z " << z << ", z2 " << z2 << std::endl;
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

class GlassShield : public Objects {
	float x, y, z, scaleX, scaleY, scaleZ;
public:
	
	std::vector<float> verticesArray;

	GlassShield(glm::mat4& view, glm::mat4& projection, SCamera& camera, Light* light)
		: Objects(view, projection, camera, light)
	{
		x = 72.f, y = 291.0f, z = -115.0f, scaleX = 900.f, scaleY = 500.f, scaleZ = 900.f;
		verticesArray =
		{
			//back face
			//pos					//col				//normal         //Alpha
			-0.5f, -0.5f, -0.5f,  	1.f, 1.f, 1.0f, 0.8f,	0.f, 0.f, -1.f,
			0.5f, -0.5f, -0.5f,  	1.f, 1.f, 1.0f,	0.8f,	0.f, 0.f, -1.f,
			0.5f,  0.5f, -0.5f,  	1.f, 1.f, 1.0f,	0.8f,	0.f, 0.f, -1.f,
			0.5f,  0.5f, -0.5f,  	1.f, 1.f, 1.0f,	0.8f,	0.f, 0.f, -1.f,
			-0.5f,  0.5f, -0.5f,  	1.f, 1.f, 1.0f,	0.8f,	0.f, 0.f, -1.f,
			-0.5f, -0.5f, -0.5f,  	1.f, 1.f, 1.0f,	0.8f,	0.f, 0.f, -1.f,

			//front face
			-0.5f, -0.5f,  0.5f,  	1.0f, 1.0f, 1.0f, 0.8f,		0.f, 0.f, 1.f,
			0.5f, -0.5f,  0.5f,  	1.0f, 1.0f, 1.0f, 0.8f,		0.f, 0.f, 1.f,
			0.5f,  0.5f,  0.5f,  	1.0f, 1.0f, 1.0f, 0.8f,		0.f, 0.f, 1.f,
			0.5f,  0.5f,  0.5f,  	1.0f, 1.0f, 1.0f, 0.8f,		0.f, 0.f, 1.f,
			-0.5f,  0.5f,  0.5f,  	1.0f, 1.0f, 1.0f, 0.8f,		0.f, 0.f, 1.f,
			-0.5f, -0.5f,  0.5f,  	1.0f, 1.0f, 1.0f, 0.8f,		0.f, 0.f, 1.f,

			//left face
			-0.5f,  0.5f,  0.5f,  	1.0f, 1.0f, 1.0f, 0.8f,		-1.f, 0.f, 0.f,
			-0.5f,  0.5f, -0.5f,  	1.0f, 1.0f, 1.0f, 0.8f,		-1.f, 0.f, 0.f,
			-0.5f, -0.5f, -0.5f,  	1.0f, 1.0f, 1.0f, 0.8f,		-1.f, 0.f, 0.f,
			-0.5f, -0.5f, -0.5f,  	1.0f, 1.0f, 1.0f, 0.8f,		-1.f, 0.f, 0.f,
			-0.5f, -0.5f,  0.5f,  	1.0f, 1.0f, 1.0f, 0.8f,		-1.f, 0.f, 0.f,
			-0.5f,  0.5f,  0.5f,  	1.0f, 1.0f, 1.0f, 0.8f,		-1.f, 0.f, 0.f,

			//right face
			0.5f,  0.5f,  0.5f,  	1.f, 1.0f, 1.0f, 0.8f,		1.f, 0.f, 0.f,
			0.5f,  0.5f, -0.5f,  	1.f, 1.0f, 1.0f, 0.8f,		1.f, 0.f, 0.f,
			0.5f, -0.5f, -0.5f, 	1.f, 1.0f, 1.0f, 0.8f,		1.f, 0.f, 0.f,
			0.5f, -0.5f, -0.5f,  	1.f, 1.0f, 1.0f, 0.8f,		1.f, 0.f, 0.f,
			0.5f, -0.5f,  0.5f,  	1.f, 1.0f, 1.0f, 0.8f,		1.f, 0.f, 0.f,
			0.5f,  0.5f,  0.5f,  	1.f, 1.0f, 1.0f, 0.8f,		1.f, 0.f, 0.f,

			//bottom face
			/*-0.5f, -0.5f, -0.5f,  	1.f, 1.0f, 1.0f, 0.2f,		0.f, -1.f, 0.f,
			0.5f, -0.5f, -0.5f,  	1.f, 1.0f, 1.0f, 0.2f, 		0.f, -1.f, 0.f,   
			0.5f, -0.5f,  0.5f,  	1.f, 1.0f, 1.0f, 0.2f,		0.f, -1.f, 0.f,  
			0.5f, -0.5f,  0.5f,  	1.f, 1.0f, 1.0f, 0.2f, 		0.f, -1.f, 0.f,   
			-0.5f, -0.5f,  0.5f,  	1.f, 1.0f, 1.0f, 0.2f, 		0.f, -1.f, 0.f,   
			-0.5f, -0.5f, -0.5f,  	1.f, 1.0f, 1.0f, 0.2f, 		0.f, -1.f, 0.f,   */

			//top face
			-0.5f,  0.5f, -0.5f,  	0.2f, 0.2f, 0.2f, 1.f,		0.f, 1.f, 0.f,
			0.5f,  0.5f, -0.5f,  	0.2f, 0.2f, 0.2f, 1.f,		0.f, 1.f, 0.f,
			0.5f,  0.5f,  0.5f,  	0.2f, 0.2f, 0.2f, 1.f,		0.f, 1.f, 0.f,
			0.5f,  0.5f,  0.5f,  	0.2f, 0.2f, 0.2f, 1.f,		0.f, 1.f, 0.f,
			-0.5f,  0.5f,  0.5f,  	0.2f, 0.2f, 0.2f, 1.f,		0.f, 1.f, 0.f,
			-0.5f,  0.5f, -0.5f, 	0.2f, 0.2f, 0.2f, 1.f,		0.f, 1.f, 0.f,
		};
	}

	void init()
	{
		
		glCreateBuffers(1, &buffer);
		glGenVertexArrays(1, &vertexArray);

		program = CompileShader("phong.vert", "phong.frag");

		const char* images[] =
		{
			"Textures/ground_mipmap/4000x2828.png",
			"Textures/ground_mipmap/2000x1414.png",
			"Textures/ground_mipmap/1000x707.png",
			"Textures/ground_mipmap/500x354.png",
			"Textures/ground_mipmap/250x177.png",
			"Textures/ground_mipmap/125x89.png",

		};


		//texture = setup_texture("Textures/ground_mipmap/4000x2828.png");

		//texture = setup_mipmaps(images, 6);

		
		glNamedBufferStorage(buffer, verticesArray.size()*sizeof(float), verticesArray.data(), 0);
		glBindVertexArray(vertexArray);
		glBindBuffer(GL_ARRAY_BUFFER, buffer);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 10*sizeof(float), (void*)0);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 10 * sizeof(float), (void*)(3 * sizeof(float)));//color
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 10 * sizeof(float), (void*)(7 * sizeof(float)));//normal
		glEnableVertexAttribArray(2);
		glBindVertexArray(0);

	}

	void  renderloop(const glm::mat4& projectedLightSpaceMatrix, std::vector<float>&  shadowCascadeLevels,
		const unsigned int cascadeTexture)override
	{
		// 1) Prepare shader & common uniforms
		glUseProgram(program);

		// Build model matrix
		glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(x, y, z));
		model = glm::scale(model, glm::vec3(scaleX, scaleY, scaleZ));

		// Upload matrices
		glUniformMatrix4fv(glGetUniformLocation(program, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glUniformMatrix4fv(glGetUniformLocation(program, "view"), 1, GL_FALSE, glm::value_ptr(view));
		glUniformMatrix4fv(glGetUniformLocation(program, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
		glUniformMatrix4fv(glGetUniformLocation(program, "projectedLightSpaceMatrix"),
			1, GL_FALSE, glm::value_ptr(projectedLightSpaceMatrix));

		// Upload lighting uniforms
		glUniform3fv(glGetUniformLocation(program, "camPos"), 1, glm::value_ptr(camera.Position));
		glUniform3fv(glGetUniformLocation(program, "lightDirection"), 1, glm::value_ptr(light->dir));
		glUniform3fv(glGetUniformLocation(program, "lightPos"), 1, glm::value_ptr(light->pos));
		glUniform3fv(glGetUniformLocation(program, "lightColor"), 1, glm::value_ptr(light->col));

		// Bind shadow map
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, shadowMap);
		glUniform1i(glGetUniformLocation(program, "shadowMap"), 0);

		glBindVertexArray(vertexArray);

		// --- Pass 1: Draw the opaque top face (vertices 24–29) ---
		glDepthMask(GL_TRUE);    // enable depth writes
		glDisable(GL_BLEND);     // no blending
		glDrawArrays(GL_TRIANGLES, 24, 6);

		// --- Pass 2: Draw the transparent faces (vertices 0–23) ---
		glDepthMask(GL_FALSE);   // disable depth writes (but depth test remains on)
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		glDrawArrays(GL_TRIANGLES, 0, 24);

		// Restore state
		glDepthMask(GL_TRUE);
		glDisable(GL_BLEND);
		glBindVertexArray(0);

		// Optional: handle input
		//processInput();
	}


	void renderDepthMap(const glm::mat4& projectedLightSpaceMatrix, const unsigned int shadowProgram) override
	{
		return;
		glBindVertexArray(vertexArray);
		glm::mat4 model = glm::mat4(1.f);
		model = glm::translate(model, glm::vec3(x, y, z));
		model = glm::scale(model, glm::vec3(scaleX, scaleY, scaleZ));
		glUniformMatrix4fv(glGetUniformLocation(shadowProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glDrawArrays(GL_TRIANGLES, 0, 30);
		glBindVertexArray(0);
	}

private:
	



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
			scaleX += 1.f;
			std::cout << "scale " << scaleX << std::endl;
		}

		if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
		{
			scaleX -= 1.f;
			if (scaleX < 1.f)
				scaleX = 1.f;

			std::cout << "scale " << scaleX << std::endl;
		}
	}


};

class Bulb : public Objects {
	float x, y, z, scaleX, scaleY, scaleZ;
public:

	

	Bulb(glm::mat4& view, glm::mat4& projection, SCamera& camera, Light* light)
		: Objects(view, projection, camera, light)
	{
		x = 512.0f, y = 400.0f, z = -126.f, scaleX = 10.f, scaleY = 10.f, scaleZ = 10.f;
		
	}

	void init()
	{

		glCreateBuffers(1, &buffer);
		glGenVertexArrays(1, &vertexArray);

		program = CompileShader("bulb.vert", "bulb.frag");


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
		glBindVertexArray(0);

	}

	void  renderloop(const glm::mat4& projectedLightSpaceMatrix, std::vector<float>&  shadowCascadeLevels,
		const unsigned int cascadeTexture)override
	{
		//glDepthMask(GL_FALSE);

		//glEnable(GL_BLEND);
		//glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

		glUseProgram(program);

		glBindTexture(GL_TEXTURE_2D, shadowMap);

		glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(x, y, z));
		model = glm::scale(model, glm::vec3(scaleX, scaleY, scaleZ));
		model = glm::rotate(model, glm::radians(180.f), glm::vec3(1.f, 0.f, 0.f));
		model = glm::rotate(model, glm::radians(45.f), glm::vec3(0.f, 0.f, 1.f));
		glUniformMatrix4fv(glGetUniformLocation(program, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glUniformMatrix4fv(glGetUniformLocation(program, "view"), 1, GL_FALSE, glm::value_ptr(view));
		glUniformMatrix4fv(glGetUniformLocation(program, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

		glUniformMatrix4fv(glGetUniformLocation(program, "projectedLightSpaceMatrix"), 1, GL_FALSE,
			glm::value_ptr(projectedLightSpaceMatrix));
		glUniform3fv(glGetUniformLocation(program, "camPos"), 1, glm::value_ptr(camera.Position));
		glUniform3fv(glGetUniformLocation(program, "lightDirection"), 1, glm::value_ptr(light->dir));
		glUniform3fv(glGetUniformLocation(program, "lightPos"), 1, glm::value_ptr(light->pos));
		glUniform3fv(glGetUniformLocation(program, "lightColor"), 1, glm::value_ptr(light->col));
		glUniform3fv(glGetUniformLocation(program, "bulbColor"), 1, glm::value_ptr(BulbLight.col));
		glUniform1f(glGetUniformLocation(program, "bulbLightRadius"), 10000.f); 
		glUniform3fv(glGetUniformLocation(program, "bulbPos"), 1, glm::value_ptr(BulbLight.pos));
		const float bulbLuminousPower = 800.0f; 
		const float bulbEfficiency = 1.0f;      

		glUniform1f(glGetUniformLocation(program, "bulbPower"), 50000.0f);
		glUniform1f(glGetUniformLocation(program, "bulbEfficiency"), 1.0f);

		glBindVertexArray(vertexArray);
		for (int i = 0; i < material_groups.size(); i++)
		{
			const auto& mat = material_groups[i].material;
			glUniform3fv(glGetUniformLocation(program, "ambient"), 1, glm::value_ptr(mat.ambient));
			glUniform3fv(glGetUniformLocation(program, "diffuse"), 1, glm::value_ptr(mat.diffuse));
			glUniform3fv(glGetUniformLocation(program, "specular"), 1, glm::value_ptr(mat.specular));
			glUniform1f(glGetUniformLocation(program, "shininess"), mat.shininess);
			glUniform1f(glGetUniformLocation(program, "opacity"), mat.opacity);

			glDrawArrays(GL_TRIANGLES, groupIndex[i], groupIndex[i+1]);
			
		}

		glBindVertexArray(0);

		//glDepthMask(GL_TRUE);
		//glDisable(GL_BLEND);
		processInput();
	}


	void renderDepthMap(const glm::mat4& projectedLightSpaceMatrix, const unsigned int shadowProgram) override
	{
		/*glBindVertexArray(vertexArray);
		glm::mat4 model = glm::mat4(1.f);
		model = glm::translate(model, glm::vec3(x, y, z));
		model = glm::scale(model, glm::vec3(scaleX, scaleY, scaleZ));
		model = glm::rotate(model, glm::radians(180.f), glm::vec3(1.f, 0.f, 0.f));
		model = glm::rotate(model, glm::radians(45.f), glm::vec3(0.f, 0.f, 1.f));
		glUniformMatrix4fv(glGetUniformLocation(shadowProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glDrawArrays(GL_TRIANGLES, 0, vertices.size());
		glBindVertexArray(0);
		*/
	}

private:


	std::vector<Triangle> tris;

	std::unordered_map<std::string, GLuint> textures;

	std::vector<MaterialGroup> material_groups;

	std::vector<int> groupIndex;


	void loadObj(std::vector<Vertex>& vertices)
	{

		const std::string MODEL_PATH = "objs/edison-light-bulb/source/bolb/bolb.obj";
		obj_parse(MODEL_PATH.c_str(), &tris, nullptr, &material_groups);

		//std::cout << "Size of material group " + material_groups.size() << std::endl;

		groupIndex.push_back(0);
		int i = 0;

		for (auto& mg : material_groups)
		{
			groupIndex.push_back(mg.tris.size() + groupIndex.back());

			//if (i == 0 || i == 1)
			//{
				//mg.material.opacity = 0.0f;
			//}
			//else 
				//mg.material.opacity = 1.f;
			
			for (const auto& tri : mg.tris)
			{
				vertices.push_back(tri.v1);
				vertices.push_back(tri.v2);
				vertices.push_back(tri.v3);
			}
			i++;
		}

		std::for_each(groupIndex.begin(), groupIndex.end(), [](int t) {printf("%i,", t); });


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
			scaleX += 1.f;
			std::cout << "scale " << scaleX << std::endl;
		}

		if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
		{
			scaleX -= 1.f;
			if (scaleX < 1.f)
				scaleX = 1.f;

			std::cout << "scale " << scaleX << std::endl;
		}
	}


};

class Floor : public Objects {
	float x, y, z, scaleX, scaleY, scaleZ;
public:

	std::vector<float> verticesArray;
	GLuint normalMap;

	Floor(glm::mat4& view, glm::mat4& projection, SCamera& camera, Light* light)
		: Objects(view, projection, camera, light)
	{
		x = 0.f, y = -3.0f, z = -100.0f, scaleX = 1500.f,   scaleY = 100.f, scaleZ = 1500.f;
		verticesArray = {
			// Back Face (-Z) - Correct
			-0.5f, -0.5f, -0.5f,  0.f, 0.f, -1.f,  0.0f, 0.0f,  1,0,0,  0,1,0,
			 0.5f, -0.5f, -0.5f,  0.f, 0.f, -1.f,  1.0f, 0.0f,  1,0,0,  0,1,0,
			 0.5f,  0.5f, -0.5f,  0.f, 0.f, -1.f,  1.0f, 1.0f,  1,0,0,  0,1,0,
			 0.5f,  0.5f, -0.5f,  0.f, 0.f, -1.f,  1.0f, 1.0f,  1,0,0,  0,1,0,
			-0.5f,  0.5f, -0.5f,  0.f, 0.f, -1.f,  0.0f, 1.0f,  1,0,0,  0,1,0,
			-0.5f, -0.5f, -0.5f,  0.f, 0.f, -1.f,  0.0f, 0.0f,  1,0,0,  0,1,0,

			// Front Face (+Z) - FIXED TANGENT (was -1,0,0)
			-0.5f, -0.5f,  0.5f,  0.f, 0.f, 1.f,  0.0f, 0.0f,  1,0,0,  0,1,0, // T=+X
			 0.5f, -0.5f,  0.5f,  0.f, 0.f, 1.f,  1.0f, 0.0f,  1,0,0,  0,1,0,
			 0.5f,  0.5f,  0.5f,  0.f, 0.f, 1.f,  1.0f, 1.0f,  1,0,0,  0,1,0,
			 0.5f,  0.5f,  0.5f,  0.f, 0.f, 1.f,  1.0f, 1.0f,  1,0,0,  0,1,0,
			-0.5f,  0.5f,  0.5f,  0.f, 0.f, 1.f,  0.0f, 1.0f,  1,0,0,  0,1,0,
			-0.5f, -0.5f,  0.5f,  0.f, 0.f, 1.f,  0.0f, 0.0f,  1,0,0,  0,1,0,

			// Left Face (-X)
			-0.5f,  0.5f,  0.5f, -1.f, 0.f, 0.f,  1.0f, 1.0f,  0,0,-1,  0,1,0, // T=-Z
			-0.5f,  0.5f, -0.5f, -1.f, 0.f, 0.f,  0.0f, 1.0f,  0,0,-1,  0,1,0,
			-0.5f, -0.5f, -0.5f, -1.f, 0.f, 0.f,  0.0f, 0.0f,  0,0,-1,  0,1,0,
			-0.5f, -0.5f, -0.5f, -1.f, 0.f, 0.f,  0.0f, 0.0f,  0,0,-1,  0,1,0,
			-0.5f, -0.5f,  0.5f, -1.f, 0.f, 0.f,  1.0f, 0.0f,  0,0,-1,  0,1,0,
			-0.5f,  0.5f,  0.5f, -1.f, 0.f, 0.f,  1.0f, 1.0f,  0,0,-1,  0,1,0,

			// Right Face (+X)
			 0.5f,  0.5f,  0.5f,  1.f, 0.f, 0.f,  0.0f, 1.0f,  0,0,1,  0,1,0, // T=+Z
			 0.5f,  0.5f, -0.5f,  1.f, 0.f, 0.f,  1.0f, 1.0f,  0,0,1,  0,1,0,
			 0.5f, -0.5f, -0.5f,  1.f, 0.f, 0.f,  1.0f, 0.0f,  0,0,1,  0,1,0,
			 0.5f, -0.5f, -0.5f,  1.f, 0.f, 0.f,  1.0f, 0.0f,  0,0,1,  0,1,0,
			 0.5f, -0.5f,  0.5f,  1.f, 0.f, 0.f,  0.0f, 0.0f,  0,0,1,  0,1,0,
			 0.5f,  0.5f,  0.5f,  1.f, 0.f, 0.f,  0.0f, 1.0f,  0,0,1,  0,1,0,

			 // Bottom Face (-Y)
			 -0.5f, -0.5f, -0.5f,  0.f, -1.f, 0.f,  0.0f, 0.0f,  1,0,0,  0,0,1, // T=+X, B=+Z
			  0.5f, -0.5f, -0.5f,  0.f, -1.f, 0.f,  1.0f, 0.0f,  1,0,0,  0,0,1,
			  0.5f, -0.5f,  0.5f,  0.f, -1.f, 0.f,  1.0f, 1.0f,  1,0,0,  0,0,1,
			  0.5f, -0.5f,  0.5f,  0.f, -1.f, 0.f,  1.0f, 1.0f,  1,0,0,  0,0,1,
			 -0.5f, -0.5f,  0.5f,  0.f, -1.f, 0.f,  0.0f, 1.0f,  1,0,0,  0,0,1,
			 -0.5f, -0.5f, -0.5f,  0.f, -1.f, 0.f,  0.0f, 0.0f,  1,0,0,  0,0,1,

			 // Top Face (+Y)
			 -0.5f,  0.5f, -0.5f,  0.f, 1.f, 0.f,  0.0f, 0.0f,  1,0,0,  0,0,-1, // T=+X, B=-Z
			  0.5f,  0.5f, -0.5f,  0.f, 1.f, 0.f,  1.0f, 0.0f,  1,0,0,  0,0,-1,
			  0.5f,  0.5f,  0.5f,  0.f, 1.f, 0.f,  1.0f, 1.0f,  1,0,0,  0,0,-1,
			  0.5f,  0.5f,  0.5f,  0.f, 1.f, 0.f,  1.0f, 1.0f,  1,0,0,  0,0,-1,
			 -0.5f,  0.5f,  0.5f,  0.f, 1.f, 0.f,  0.0f, 1.0f,  1,0,0,  0,0,-1,
			 -0.5f,  0.5f, -0.5f,  0.f, 1.f, 0.f,  0.0f, 0.0f,  1,0,0,  0,0,-1,
		};


	}

	void init()
	{

		glCreateBuffers(1, &buffer);
		glGenVertexArrays(1, &vertexArray);

		program = CompileShader("floor.vert", "floor.frag");

		texture = setup_texture("Textures/metal_plate_02_diff_1k.jpg");
		normalMap = setup_texture("Textures/NormalMap.jpg");

		glNamedBufferStorage(buffer, verticesArray.size() * sizeof(float), verticesArray.data(), 0);
		glBindVertexArray(vertexArray);
		glBindBuffer(GL_ARRAY_BUFFER, buffer);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void*)0);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void*)(3 * sizeof(float)));//normal
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void*)(6 * sizeof(float))); //texture
		glEnableVertexAttribArray(2);
		glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void*)(8 * sizeof(float))); //tangent
		glEnableVertexAttribArray(3);
		glVertexAttribPointer(4, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void*)(11 * sizeof(float))); //bitangent
		glEnableVertexAttribArray(4);
		glBindVertexArray(0);

	}

	void renderloop(const glm::mat4& projectedLightSpaceMatrix, std::vector<float>&  shadowCascadeLevels,
		const unsigned int cascadeTexture) override
	{
		glUseProgram(program);

		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, shadowMap);
		glUniform1i(glGetUniformLocation(program, "shadowMap"), 0);

		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_CUBE_MAP, cubeMap);
		glUniform1i(glGetUniformLocation(program, "cubeMap"), 1);

		glActiveTexture(GL_TEXTURE2);
		glBindTexture(GL_TEXTURE_2D, texture);
		glUniform1i(glGetUniformLocation(program, "diffuseTexture"), 2);

		glActiveTexture(GL_TEXTURE3);
		glBindTexture(GL_TEXTURE_2D, normalMap);
		glUniform1i(glGetUniformLocation(program, "normalMap"), 3);

		glActiveTexture(GL_TEXTURE4);
		glBindTexture(GL_TEXTURE_2D_ARRAY, cascadeTexture);
		glUniform1i(glGetUniformLocation(program, "cascadeMap"), 4);


		
		glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(x, y, z));
		model = glm::scale(model, glm::vec3(scaleX, scaleY, scaleZ));
		glUniformMatrix4fv(glGetUniformLocation(program, "model"), 1, GL_FALSE, glm::value_ptr(model));

		// 3) View/projection
		glUniformMatrix4fv(glGetUniformLocation(program, "view"), 1, GL_FALSE, glm::value_ptr(view));
		glUniformMatrix4fv(glGetUniformLocation(program, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

		// 4) Light/other uniforms
		glUniformMatrix4fv(glGetUniformLocation(program, "projectedLightSpaceMatrix"),
			1, GL_FALSE, glm::value_ptr(projectedLightSpaceMatrix));
		glUniform3fv(glGetUniformLocation(program, "camPos"), 1, glm::value_ptr(camera.Position));
		glUniform3fv(glGetUniformLocation(program, "lightDirection"), 1, glm::value_ptr(light->dir));
		glUniform3fv(glGetUniformLocation(program, "lightPos"), 1, glm::value_ptr(light->pos));
		glUniform3fv(glGetUniformLocation(program, "lightColor"), 1, glm::value_ptr(light->col));
		glUniform3fv(glGetUniformLocation(program, "bulbColor"), 1, glm::value_ptr(BulbLight.col));
		glUniform1f(glGetUniformLocation(program, "bulbLightRadius"),  10000.f);
		glUniform3fv(glGetUniformLocation(program, "bulbPos"), 1, glm::value_ptr(BulbLight.pos));
		glUniform1f(glGetUniformLocation(program, "bulbPower"), bulbPower);
		glUniform1f(glGetUniformLocation(program, "bulbEfficiency"), bulbEfficiency);
		glUniform1f(glGetUniformLocation(program, "far_plane"), CUBE_MAP_FAR_PLANE);
		glUniform1f(glGetUniformLocation(program, "camera_far_plane"), FAR_POINT);
		glUniform1i(glGetUniformLocation(program, "cascadeCount"), shadowCascadeLevels.size());
		for (size_t i = 0; i < shadowCascadeLevels.size(); ++i)
		{
			glUniform1f(glGetUniformLocation(program, ("shadowCascadeLevels[" + std::to_string(i) + "]").c_str()),
				shadowCascadeLevels[i]);
		}



		glBindVertexArray(vertexArray);
		glDrawArrays(GL_TRIANGLES, 0, 36);
		glBindVertexArray(0);

		//processInput();
	}



	void renderDepthMap(const glm::mat4& projectedLightSpaceMatrix, const unsigned int shadowProgram) override
	{
		glBindVertexArray(vertexArray);
		glm::mat4 model = glm::mat4(1.f);
		model = glm::translate(model, glm::vec3(x, y, z));
		model = glm::scale(model, glm::vec3(scaleX, scaleY, scaleZ));
		glUniformMatrix4fv(glGetUniformLocation(shadowProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glDrawArrays(GL_TRIANGLES, 0, 36);
		glBindVertexArray(0);
	}

	void renderCascadeMap(const unsigned int shadowProgram) override
	{
		glBindVertexArray(vertexArray);
		glm::mat4 model = glm::mat4(1.f);
		model = glm::translate(model, glm::vec3(x, y, z));
		model = glm::scale(model, glm::vec3(scaleX, scaleY, scaleZ));
		glUniformMatrix4fv(glGetUniformLocation(shadowProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glDrawArrays(GL_TRIANGLES, 0, 36);
		glBindVertexArray(0);
	}



	void renderCubeMap(const unsigned int shadowProgram) override
	{
		glBindVertexArray(vertexArray);
		glm::mat4 model = glm::mat4(1.f);
		model = glm::translate(model, glm::vec3(x, y, z));
		model = glm::scale(model, glm::vec3(scaleX, scaleY, scaleZ));
		glUniformMatrix4fv(glGetUniformLocation(shadowProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glDrawArrays(GL_TRIANGLES, 0, 36);
		glBindVertexArray(0);
	}

private:

	void calcualateTangent(std::vector<float>& vertices)
	{
		std::vector<float> newVertices;

		int i = 0; 
		while (i < vertices.size())
		{
			glm::vec3 pos1(vertices[i], vertices[i + 1], vertices[i + 2]);
	        glm::vec3 pos2(vertices[i], vertices[i + 1], vertices[i + 2]);
		    glm::vec3 pos3(vertices[i], vertices[i + 1], vertices[i + 2]); 



			i += 8;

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
			scaleX += 1.f;
			std::cout << "scale " << scaleX << std::endl;
		}

		if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
		{
			scaleX -= 1.f;
			if (scaleX < 1.f)
				scaleX = 1.f;

			std::cout << "scale " << scaleX << std::endl;
		}
	}


};

class SkyBox : public Objects {
public:
	std::vector<float> verticesArray;
	float x, y, z;
	GLuint cubeMapTexture;

	SkyBox(glm::mat4& view, glm::mat4& projection, SCamera& camera, Light* light)
		: Objects(view, projection, camera, light)
	{
		verticesArray =
		{    
			-1.0f,  1.0f, -1.0f,
			-1.0f, -1.0f, -1.0f,
			 1.0f, -1.0f, -1.0f,
			 1.0f, -1.0f, -1.0f,
			 1.0f,  1.0f, -1.0f,
			-1.0f,  1.0f, -1.0f,

			-1.0f, -1.0f,  1.0f,
			-1.0f, -1.0f, -1.0f,
			-1.0f,  1.0f, -1.0f,
			-1.0f,  1.0f, -1.0f,
			-1.0f,  1.0f,  1.0f,
			-1.0f, -1.0f,  1.0f,

			 1.0f, -1.0f, -1.0f,
			 1.0f, -1.0f,  1.0f,
			 1.0f,  1.0f,  1.0f,
			 1.0f,  1.0f,  1.0f,
			 1.0f,  1.0f, -1.0f,
			 1.0f, -1.0f, -1.0f,

			-1.0f, -1.0f,  1.0f,
			-1.0f,  1.0f,  1.0f,
			 1.0f,  1.0f,  1.0f,
			 1.0f,  1.0f,  1.0f,
			 1.0f, -1.0f,  1.0f,
			-1.0f, -1.0f,  1.0f,

			-1.0f,  1.0f, -1.0f,
			 1.0f,  1.0f, -1.0f,
			 1.0f,  1.0f,  1.0f,
			 1.0f,  1.0f,  1.0f,
			-1.0f,  1.0f,  1.0f,
			-1.0f,  1.0f, -1.0f,

			-1.0f, -1.0f, -1.0f,
			-1.0f, -1.0f,  1.0f,
			 1.0f, -1.0f, -1.0f,
			 1.0f, -1.0f, -1.0f,
			-1.0f, -1.0f,  1.0f,
			 1.0f, -1.0f,  1.0f
		};
	}

	void init()
	{

		glCreateBuffers(1, &buffer);
		glGenVertexArrays(1, &vertexArray);

		program = CompileShader("skybox.vert", "skybox.frag");


		glNamedBufferStorage(buffer, verticesArray.size() * sizeof(float), verticesArray.data(), 0);
		glBindVertexArray(vertexArray);
		glBindBuffer(GL_ARRAY_BUFFER, buffer);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
		glEnableVertexAttribArray(0);
		glBindVertexArray(0);

	}


	void setSkyBoxMap(GLuint sk)
	{
		cubeMapTexture = sk;
	}

	void  renderloop(const glm::mat4& projectedLightSpaceMatrix, std::vector<float>&  shadowCascadeLevels,
		const unsigned int cascadeTexture) override
	{
		glDepthFunc(GL_LEQUAL);
		//glDepthMask(GL_FALSE);
		glUseProgram(program);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_CUBE_MAP, cubeMapTexture);

		glm::mat4 newView = glm::mat4(glm::mat3(view));
		glUniformMatrix4fv(glGetUniformLocation(program, "view"), 1, GL_FALSE, glm::value_ptr(newView));
		glUniformMatrix4fv(glGetUniformLocation(program, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

		
		
		glBindVertexArray(vertexArray);
		glDrawArrays(GL_TRIANGLES, 0, 36);

		glDepthFunc(GL_LESS);
		glBindVertexArray(0);

		// Optional: keyboard input
		// processInput();
	}



};

class GlassCup : public Objects {
	float x, y, z, scaleX, scaleY, scaleZ;
public:
	
	std::vector<float> verticesArray;

	GlassCup(glm::mat4& view, glm::mat4& projection, SCamera& camera, Light* light)
		: Objects(view, projection, camera, light)
	{
		x = -329.f, y = -46.0f, z = 457.0f, scaleX = 50.f, scaleY = 50.f, scaleZ = 50.f;
	}

	void init()
	{
		
		glCreateBuffers(1, &buffer);
		glGenVertexArrays(1, &vertexArray);

		program = CompileShader("cup.vert", "cup.frag");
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
		glEnableVertexAttribArray(0);


	}

	void  renderloop(const glm::mat4& projectedLightSpaceMatrix, std::vector<float>&  shadowCascadeLevels,
		const unsigned int cascadeTexture)override
	{
	
		glUseProgram(program);


		glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(x, y, z));
		model = glm::scale(model, glm::vec3(scaleX, scaleY, scaleZ));


		glUniformMatrix4fv(glGetUniformLocation(program, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glUniformMatrix4fv(glGetUniformLocation(program, "view"), 1, GL_FALSE, glm::value_ptr(view));
		glUniformMatrix4fv(glGetUniformLocation(program, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
		glUniformMatrix4fv(glGetUniformLocation(program, "projectedLightSpaceMatrix"),
			1, GL_FALSE, glm::value_ptr(projectedLightSpaceMatrix));


		glUniform3fv(glGetUniformLocation(program, "camPos"), 1, glm::value_ptr(camera.Position));
		glUniform3fv(glGetUniformLocation(program, "lightDirection"), 1, glm::value_ptr(light->dir));
		glUniform3fv(glGetUniformLocation(program, "lightPos"), 1, glm::value_ptr(light->pos));
		glUniform3fv(glGetUniformLocation(program, "lightColor"), 1, glm::value_ptr(light->col));


		/*glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, shadowMap);
		glUniform1i(glGetUniformLocation(program, "shadowMap"), 0);*/

		glBindVertexArray(vertexArray);
		glDrawArrays(GL_TRIANGLES, 0, vertices.size());
		glBindVertexArray(0);


		//processInput();
	}


	void renderDepthMap(const glm::mat4& projectedLightSpaceMatrix, const unsigned int shadowProgram) override
	{
		return;
		glBindVertexArray(vertexArray);
		glm::mat4 model = glm::mat4(1.f);
		model = glm::translate(model, glm::vec3(x, y, z));
		model = glm::scale(model, glm::vec3(scaleX, scaleY, scaleZ));
		glUniformMatrix4fv(glGetUniformLocation(shadowProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glDrawArrays(GL_TRIANGLES, 0, 30);
		glBindVertexArray(0);
	}

private:
	

	std::vector<Triangle> tris;

	void loadObj(std::vector<Vertex>& vertices)
	{

		const std::string MODEL_PATH = "objs/water_glass/water_glass.obj";
		obj_parse(MODEL_PATH.c_str(), &tris, nullptr, nullptr);
		
		


		for (const auto& tri : tris)
		{
			vertices.push_back(tri.v1);
			vertices.push_back(tri.v2);
			vertices.push_back(tri.v3);
		}

		std::cout << "Triangles size is " << vertices.size() << std::endl;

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
			scaleX += 1.f;
			std::cout << "scale " << scaleX << std::endl;
		}

		if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
		{
			scaleX -= 1.f;
			if (scaleX < 1.f)
				scaleX = 1.f;

			std::cout << "scale " << scaleX << std::endl;
		}
	}


};

class LampPost : public Objects {
	float x, y, z, scaleX, scaleY, scaleZ;
public:



	LampPost(glm::mat4& view, glm::mat4& projection, SCamera& camera, Light* light)
		: Objects(view, projection, camera, light)
	{
		x = 0.0f, y = 47.0f, z = -400.f, scaleX = 300.f, scaleY = 400.f, scaleZ = 300.f;
		
	}

	void init()
	{
		glCreateBuffers(1, &buffer);
		glGenVertexArrays(1, &vertexArray);

		program = CompileShader("lamp.vert", "lamp.frag");
		texture = setup_texture("objs/street_lamp/textures/Albeldo.jpg");
		normalMap = setup_texture("objs/street_lamp/textures/Normal.jpg");
		roughnessMap = setup_texture("objs/street_lamp/textures/Roughness.jpg");
		metallicTexture = setup_texture("objs/street_lamp/textures/Metallic.jpg");
		AO = setup_texture("objs/street_lamp/textures/AO.jpg");
		emissive = setup_texture("objs/street_lamp/textures/Emissive.jpg");
		opacity = setup_texture("objs/street_lamp/textures/opacity.jpg");
		

		loadObj(vertices);


		glNamedBufferStorage(buffer, vertices.size() * sizeof(Vertex), vertices.data(), 0);
		glBindVertexArray(vertexArray);
		glBindBuffer(GL_ARRAY_BUFFER, buffer);
		glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0); // position
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(4 * sizeof(float)));//color
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(7 * sizeof(float)));//normal
		glEnableVertexAttribArray(2);
		glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(10 * sizeof(float)));//texture
		glEnableVertexAttribArray(3);
		glVertexAttribPointer(4, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(12 * sizeof(float)));//tangent
		glEnableVertexAttribArray(4);
		glVertexAttribPointer(5, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(15 * sizeof(float)));//bitangent
		glEnableVertexAttribArray(5);

	}

	void  renderloop(const glm::mat4& projectedLightSpaceMatrix, std::vector<float>& shadowCascadeLevels,
		const unsigned int cascadeTexture)override
	{

		glUseProgram(program);

		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, normalMap);
		glUniform1i(glGetUniformLocation(program, "normalMap"), 0);


		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, texture);
		glUniform1i(glGetUniformLocation(program, "albedoMap"), 1);

		glActiveTexture(GL_TEXTURE2);
		glBindTexture(GL_TEXTURE_CUBE_MAP, cubeMap);
		glUniform1i(glGetUniformLocation(program, "cubeMap"), 2);

		glActiveTexture(GL_TEXTURE3);
		glBindTexture(GL_TEXTURE_2D, metallicTexture);
		glUniform1i(glGetUniformLocation(program, "metallicMap"), 3);

		glActiveTexture(GL_TEXTURE4);
		glBindTexture(GL_TEXTURE_2D, roughnessMap);
		glUniform1i(glGetUniformLocation(program, "roughnessMap"), 4);

		glActiveTexture(GL_TEXTURE5);
		glBindTexture(GL_TEXTURE_2D, AO);
		glUniform1i(glGetUniformLocation(program, "AO"), 5);

		glActiveTexture(GL_TEXTURE6);
		glBindTexture(GL_TEXTURE_2D, opacity);
		glUniform1i(glGetUniformLocation(program, "opacityMap"), 6);

		glActiveTexture(GL_TEXTURE7);
		glBindTexture(GL_TEXTURE_2D, emissive);
		glUniform1i(glGetUniformLocation(program, "emissiveMap"), 7);

		glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(x, y, z));
		model = glm::scale(model, glm::vec3(scaleX, scaleY, scaleZ));
		glUniformMatrix4fv(glGetUniformLocation(program, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glUniformMatrix4fv(glGetUniformLocation(program, "view"), 1, GL_FALSE, glm::value_ptr(view));
		glUniformMatrix4fv(glGetUniformLocation(program, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

		glUniformMatrix4fv(glGetUniformLocation(program, "projectedLightSpaceMatrix"), 1, GL_FALSE,
			glm::value_ptr(projectedLightSpaceMatrix));
		glUniform3fv(glGetUniformLocation(program, "camPos"), 1, glm::value_ptr(camera.Position));
		glUniform3fv(glGetUniformLocation(program, "lightDirection"), 1, glm::value_ptr(light->dir));
		glUniform3fv(glGetUniformLocation(program, "lightPos"), 1, glm::value_ptr(light->pos));
		glUniform3fv(glGetUniformLocation(program, "lightColor"), 1, glm::value_ptr(light->col));
		glUniform3fv(glGetUniformLocation(program, "bulbColor"), 1, glm::value_ptr(BulbLight.col));
		glUniform1f(glGetUniformLocation(program, "bulbLightRadius"), 10000.f);
		glUniform3fv(glGetUniformLocation(program, "bulbPos"), 1, glm::value_ptr(BulbLight.pos));
		glUniform1f(glGetUniformLocation(program, "camera_far_plane"), FAR_POINT);
		glUniform1f(glGetUniformLocation(program, "bulbPower"), bulbPower);
		glUniform1f(glGetUniformLocation(program, "bulbEfficiency"), bulbEfficiency);
		glUniform1f(glGetUniformLocation(program, "far_plane"), CUBE_MAP_FAR_PLANE);


		glBindVertexArray(vertexArray);
		glDrawArrays(GL_TRIANGLES, 0, vertices.size());
		glBindVertexArray(0);

		//processInput();
	}


	void renderDepthMap(const glm::mat4& projectedLightSpaceMatrix, const unsigned int shadowProgram) override
	{
		glBindVertexArray(vertexArray);
		glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(x, y, z));
		model = glm::scale(model, glm::vec3(scaleX, scaleY, scaleZ));
		glUniformMatrix4fv(glGetUniformLocation(shadowProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glDrawArrays(GL_TRIANGLES, 0, vertices.size());
		glBindVertexArray(0);
	}

	void renderCubeMap(const unsigned int shadowProgram) override
	{
		/*glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(x, y, z));
		model = glm::scale(model, glm::vec3(scaleX, scaleY, scaleZ));
		glBindVertexArray(vertexArray);
		glUniformMatrix4fv(glGetUniformLocation(shadowProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glDrawArrays(GL_TRIANGLES, 0, vertices.size());
		glBindVertexArray(0);
		*/
	}

	void renderCascadeMap(const unsigned int shadowProgram)
	{
		glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(x, y, z));
		model = glm::scale(model, glm::vec3(scaleX, scaleY, scaleZ));
		glBindVertexArray(vertexArray);
		glUniformMatrix4fv(glGetUniformLocation(shadowProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glDrawArrays(GL_TRIANGLES, 0, vertices.size());
		glBindVertexArray(0);
	}

private:

	std::vector<Triangle> tris;

	std::unordered_map<std::string, GLuint> textures;

	std::vector<MaterialGroup> material_groups;

	std::vector<int> groupIndex;

	GLuint metallicTexture, normalMap, roughnessMap, AO, emissive, opacity;
	std::vector<int> materialIndex;

	void loadObj(std::vector<Vertex>& vertices)
	{

		//const std::string MODEL_PATH = "objs/street_light/street_light.obj";
		const std::string MODEL_PATH = "objs/street_lamp/source/Street_Lamp_7.obj";
		obj_parse(MODEL_PATH.c_str(), &tris, nullptr, &material_groups);

		for (const auto& tri : tris)
		{
			vertices.push_back(tri.v1);
			vertices.push_back(tri.v2);
			vertices.push_back(tri.v3);
		}
		std::cout << vertices.size() << std::endl;


		/*
		materialIndex.push_back(0);

		for (const auto& mg : material_groups)
		{
			std::cout << "group is " << mg.material.id << " " << mg.material.name << std::endl;
			materialIndex.push_back(mg.tris.size() + materialIndex.back());
			for (const auto& tri : mg.tris)
			{
				vertices.push_back(tri.v1);
				vertices.push_back(tri.v2);
				vertices.push_back(tri.v3);
			}
		}

		std::for_each(materialIndex.begin(), materialIndex.end(), [](int t) {printf("%i,", t); });
		*/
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
			scaleX += 1.f;
			std::cout << "scale " << scaleX << std::endl;
		}

		if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
		{
			scaleX -= 1.f;
			if (scaleX < 1.f)
				scaleX = 1.f;

			std::cout << "scale " << scaleX << std::endl;
		}
	}


};


class TransparentCube : public Objects {
	float x, y, z, scale;

	
	struct Triangle {
		glm::vec3 vertices[3];
		glm::vec3 normals[3];
		glm::vec2 texCoords[3];
		glm::vec3 tangents[3];
		glm::vec3 bitangents[3];
		float avgDistance; // Average distance from camera for sorting
	};

	std::vector<Triangle> triangles;
	std::vector<float> sortedVerticesArray; // Final sorted vertices for rendering

public:
	GLuint crossTexture;

	TransparentCube(glm::mat4& view, glm::mat4& projection, SCamera& camera, Light* light)
		: Objects(view, projection, camera, light)
	{
		x = 10.0f, y = 100.0f, z = 500.0f, scale = 100.0f;

		// Define cube vertices with texture coordinates for cross pattern
		// Each face has the same vertex pattern but different normals
		std::vector<float> cubeVertices = {
			// Format: posX, posY, posZ, normalX, normalY, normalZ, texU, texV, tangentX, tangentY, tangentZ, bitangentX, bitangentY, bitangentZ

			// Back Face (-Z) 
			-0.5f, -0.5f, -0.5f,  0.f, 0.f, -1.f,  0.0f, 0.0f,  1,0,0,  0,1,0,
			 0.5f, -0.5f, -0.5f,  0.f, 0.f, -1.f,  1.0f, 0.0f,  1,0,0,  0,1,0,
			 0.5f,  0.5f, -0.5f,  0.f, 0.f, -1.f,  1.0f, 1.0f,  1,0,0,  0,1,0,
			 0.5f,  0.5f, -0.5f,  0.f, 0.f, -1.f,  1.0f, 1.0f,  1,0,0,  0,1,0,
			-0.5f,  0.5f, -0.5f,  0.f, 0.f, -1.f,  0.0f, 1.0f,  1,0,0,  0,1,0,
			-0.5f, -0.5f, -0.5f,  0.f, 0.f, -1.f,  0.0f, 0.0f,  1,0,0,  0,1,0,

			// Front Face (+Z)
			-0.5f, -0.5f,  0.5f,  0.f, 0.f, 1.f,  0.0f, 0.0f,  1,0,0,  0,1,0,
			 0.5f, -0.5f,  0.5f,  0.f, 0.f, 1.f,  1.0f, 0.0f,  1,0,0,  0,1,0,
			 0.5f,  0.5f,  0.5f,  0.f, 0.f, 1.f,  1.0f, 1.0f,  1,0,0,  0,1,0,
			 0.5f,  0.5f,  0.5f,  0.f, 0.f, 1.f,  1.0f, 1.0f,  1,0,0,  0,1,0,
			-0.5f,  0.5f,  0.5f,  0.f, 0.f, 1.f,  0.0f, 1.0f,  1,0,0,  0,1,0,
			-0.5f, -0.5f,  0.5f,  0.f, 0.f, 1.f,  0.0f, 0.0f,  1,0,0,  0,1,0,

			// Left Face (-X)
			-0.5f,  0.5f,  0.5f, -1.f, 0.f, 0.f,  1.0f, 1.0f,  0,0,-1,  0,1,0,
			-0.5f,  0.5f, -0.5f, -1.f, 0.f, 0.f,  0.0f, 1.0f,  0,0,-1,  0,1,0,
			-0.5f, -0.5f, -0.5f, -1.f, 0.f, 0.f,  0.0f, 0.0f,  0,0,-1,  0,1,0,
			-0.5f, -0.5f, -0.5f, -1.f, 0.f, 0.f,  0.0f, 0.0f,  0,0,-1,  0,1,0,
			-0.5f, -0.5f,  0.5f, -1.f, 0.f, 0.f,  1.0f, 0.0f,  0,0,-1,  0,1,0,
			-0.5f,  0.5f,  0.5f, -1.f, 0.f, 0.f,  1.0f, 1.0f,  0,0,-1,  0,1,0,

			// Right Face (+X)
			 0.5f,  0.5f,  0.5f,  1.f, 0.f, 0.f,  0.0f, 1.0f,  0,0,1,  0,1,0,
			 0.5f,  0.5f, -0.5f,  1.f, 0.f, 0.f,  1.0f, 1.0f,  0,0,1,  0,1,0,
			 0.5f, -0.5f, -0.5f,  1.f, 0.f, 0.f,  1.0f, 0.0f,  0,0,1,  0,1,0,
			 0.5f, -0.5f, -0.5f,  1.f, 0.f, 0.f,  1.0f, 0.0f,  0,0,1,  0,1,0,
			 0.5f, -0.5f,  0.5f,  1.f, 0.f, 0.f,  0.0f, 0.0f,  0,0,1,  0,1,0,
			 0.5f,  0.5f,  0.5f,  1.f, 0.f, 0.f,  0.0f, 1.0f,  0,0,1,  0,1,0,

			 // Bottom Face (-Y)
			 -0.5f, -0.5f, -0.5f,  0.f, -1.f, 0.f,  0.0f, 0.0f,  1,0,0,  0,0,1,
			  0.5f, -0.5f, -0.5f,  0.f, -1.f, 0.f,  1.0f, 0.0f,  1,0,0,  0,0,1,
			  0.5f, -0.5f,  0.5f,  0.f, -1.f, 0.f,  1.0f, 1.0f,  1,0,0,  0,0,1,
			  0.5f, -0.5f,  0.5f,  0.f, -1.f, 0.f,  1.0f, 1.0f,  1,0,0,  0,0,1,
			 -0.5f, -0.5f,  0.5f,  0.f, -1.f, 0.f,  0.0f, 1.0f,  1,0,0,  0,0,1,
			 -0.5f, -0.5f, -0.5f,  0.f, -1.f, 0.f,  0.0f, 0.0f,  1,0,0,  0,0,1,

			 // Top Face (+Y)
			 -0.5f,  0.5f, -0.5f,  0.f, 1.f, 0.f,  0.0f, 0.0f,  1,0,0,  0,0,-1,
			  0.5f,  0.5f, -0.5f,  0.f, 1.f, 0.f,  1.0f, 0.0f,  1,0,0,  0,0,-1,
			  0.5f,  0.5f,  0.5f,  0.f, 1.f, 0.f,  1.0f, 1.0f,  1,0,0,  0,0,-1,
			  0.5f,  0.5f,  0.5f,  0.f, 1.f, 0.f,  1.0f, 1.0f,  1,0,0,  0,0,-1,
			 -0.5f,  0.5f,  0.5f,  0.f, 1.f, 0.f,  0.0f, 1.0f,  1,0,0,  0,0,-1,
			 -0.5f,  0.5f, -0.5f,  0.f, 1.f, 0.f,  0.0f, 0.0f,  1,0,0,  0,0,-1,
		};

		// Convert to triangles for sorting
		for (size_t i = 0; i < cubeVertices.size(); i += 42) { // 3 vertices per triangle, 14 floats per vertex
			Triangle tri;

			// First vertex
			tri.vertices[0] = glm::vec3(cubeVertices[i], cubeVertices[i + 1], cubeVertices[i + 2]);
			tri.normals[0] = glm::vec3(cubeVertices[i + 3], cubeVertices[i + 4], cubeVertices[i + 5]);
			tri.texCoords[0] = glm::vec2(cubeVertices[i + 6], cubeVertices[i + 7]);
			tri.tangents[0] = glm::vec3(cubeVertices[i + 8], cubeVertices[i + 9], cubeVertices[i + 10]);
			tri.bitangents[0] = glm::vec3(cubeVertices[i + 11], cubeVertices[i + 12], cubeVertices[i + 13]);

			// Second vertex
			tri.vertices[1] = glm::vec3(cubeVertices[i + 14], cubeVertices[i + 15], cubeVertices[i + 16]);
			tri.normals[1] = glm::vec3(cubeVertices[i + 17], cubeVertices[i + 18], cubeVertices[i + 19]);
			tri.texCoords[1] = glm::vec2(cubeVertices[i + 20], cubeVertices[i + 21]);
			tri.tangents[1] = glm::vec3(cubeVertices[i + 22], cubeVertices[i + 23], cubeVertices[i + 24]);
			tri.bitangents[1] = glm::vec3(cubeVertices[i + 25], cubeVertices[i + 26], cubeVertices[i + 27]);

			// Third vertex
			tri.vertices[2] = glm::vec3(cubeVertices[i + 28], cubeVertices[i + 29], cubeVertices[i + 30]);
			tri.normals[2] = glm::vec3(cubeVertices[i + 31], cubeVertices[i + 32], cubeVertices[i + 33]);
			tri.texCoords[2] = glm::vec2(cubeVertices[i + 34], cubeVertices[i + 35]);
			tri.tangents[2] = glm::vec3(cubeVertices[i + 36], cubeVertices[i + 37], cubeVertices[i + 38]);
			tri.bitangents[2] = glm::vec3(cubeVertices[i + 39], cubeVertices[i + 40], cubeVertices[i + 41]);

			triangles.push_back(tri);
		}
	}

	void init() override
	{
		// Create texture with cross pattern
		crossTexture = createCrossTexture();

		// Compile shaders for transparent cube
		program = CompileShader("transparentCube.vert", "transparentCube.frag");

		// Create OpenGL buffers
		glCreateBuffers(1, &buffer);
		glGenVertexArrays(1, &vertexArray);

		// We'll fill the buffer in the renderloop when we sort the triangles
		glBindVertexArray(vertexArray);
		glBindBuffer(GL_ARRAY_BUFFER, buffer);

		// Define vertex attributes
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void*)0); // position
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void*)(3 * sizeof(float))); // normal
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void*)(6 * sizeof(float))); // texture
		glEnableVertexAttribArray(2);
		glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void*)(8 * sizeof(float))); // tangent
		glEnableVertexAttribArray(3);
		glVertexAttribPointer(4, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void*)(11 * sizeof(float))); // bitangent
		glEnableVertexAttribArray(4);

		glBindVertexArray(0);
	}

	void renderloop(const glm::mat4& projectedLightSpaceMatrix, std::vector<float>& shadowCascadeLevels,
		const unsigned int cascadeTexture) override
	{
		// Sort triangles back-to-front for transparency
		sortTriangles();

		// Update buffer with sorted vertices
		glNamedBufferData(buffer, sortedVerticesArray.size() * sizeof(float), sortedVerticesArray.data(), GL_DYNAMIC_DRAW);

		// Set up rendering state for transparency
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		glDepthMask(GL_FALSE); // Don't write to depth buffer for transparent objects

		// Use shader program
		glUseProgram(program);

		// Bind cross texture
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, crossTexture);
		glUniform1i(glGetUniformLocation(program, "crossTexture"), 0);

		// Set up transformation matrices
		glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(x, y, z));
		model = glm::scale(model, glm::vec3(scale));
		glUniformMatrix4fv(glGetUniformLocation(program, "model"), 1, GL_FALSE, glm::value_ptr(model));

		// View/projection matrices
		glUniformMatrix4fv(glGetUniformLocation(program, "view"), 1, GL_FALSE, glm::value_ptr(view));
		glUniformMatrix4fv(glGetUniformLocation(program, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

		// Camera position for lighting calculations
		glUniform3fv(glGetUniformLocation(program, "camPos"), 1, glm::value_ptr(camera.Position));

		// Draw the cube
		glBindVertexArray(vertexArray);
		glDrawArrays(GL_TRIANGLES, 0, sortedVerticesArray.size() / 14);
		glBindVertexArray(0);

		// Restore rendering state
		glDepthMask(GL_TRUE);
		glDisable(GL_BLEND);
	}

	// Position accessors
	void setPosition(float newX, float newY, float newZ) {
		x = newX;
		y = newY;
		z = newZ;
	}

	void setScale(float newScale) {
		scale = newScale;
	}

private:
	// Create texture with a cross pattern
	GLuint createCrossTexture() {
		// Create a texture with cross pattern (black cross on transparent background)
		const int width = 256;
		const int height = 256;
		std::vector<unsigned char> data(width * height * 4, 0); // RGBA format

		// Fill with transparent white
		for (int i = 0; i < width * height; i++) {
			data[i * 4 + 0] = 255; // R
			data[i * 4 + 1] = 255; // G
			data[i * 4 + 2] = 255; // B
			data[i * 4 + 3] = 80;  // A (partially transparent)
		}

		// Draw horizontal line of cross (black)
		int middle_y = height / 2;
		int thickness = width / 10;
		for (int x = 0; x < width; x++) {
			for (int y = middle_y - thickness / 2; y < middle_y + thickness / 2; y++) {
				int idx = (y * width + x) * 4;
				data[idx + 0] = 255;   // R
				data[idx + 1] = 0;   // G
				data[idx + 2] = 0;   // B
				data[idx + 3] = 255; // A (opaque)
			}
		}

		// Draw vertical line of cross (black)
		int middle_x = width / 2;
		for (int y = 0; y < height; y++) {
			for (int x = middle_x - thickness / 2; x < middle_x + thickness / 2; x++) {
				int idx = (y * width + x) * 4;
				data[idx + 0] = 255;   // R
				data[idx + 1] = 0;   // G
				data[idx + 2] = 0;   // B
				data[idx + 3] = 255; // A (opaque)
			}
		}

		// Create OpenGL texture
		GLuint texture;
		glGenTextures(1, &texture);
		glBindTexture(GL_TEXTURE_2D, texture);

		// Set texture parameters
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		// Upload texture data
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data.data());
		glGenerateMipmap(GL_TEXTURE_2D);

		return texture;
	}

	// Sort triangles back-to-front based on distance from camera
	void sortTriangles() {
		// Get camera position
		glm::vec3 cameraPos = camera.Position;
		glm::mat4 modelMatrix = glm::translate(glm::mat4(1.0f), glm::vec3(x, y, z));
		modelMatrix = glm::scale(modelMatrix, glm::vec3(scale));

		// Calculate distance for each triangle
		for (auto& triangle : triangles) {
			// Calculate world-space positions
			glm::vec3 worldPos[3];
			for (int i = 0; i < 3; i++) {
				glm::vec4 worldPosVec4 = modelMatrix * glm::vec4(triangle.vertices[i], 1.0f);
				worldPos[i] = glm::vec3(worldPosVec4);
			}

			// Get center of triangle
			glm::vec3 triangleCenter = (worldPos[0] + worldPos[1] + worldPos[2]) / 3.0f;

			// Calculate distance to camera
			triangle.avgDistance = glm::length(cameraPos - triangleCenter);
		}

		// Sort triangles by distance (back-to-front)
		std::sort(triangles.begin(), triangles.end(), [](const Triangle& a, const Triangle& b) {
			return a.avgDistance > b.avgDistance;
			});

		// Rebuild vertex array from sorted triangles
		sortedVerticesArray.clear();
		for (const auto& tri : triangles) {
			for (int v = 0; v < 3; v++) {
				// Position
				sortedVerticesArray.push_back(tri.vertices[v].x);
				sortedVerticesArray.push_back(tri.vertices[v].y);
				sortedVerticesArray.push_back(tri.vertices[v].z);

				// Normal
				sortedVerticesArray.push_back(tri.normals[v].x);
				sortedVerticesArray.push_back(tri.normals[v].y);
				sortedVerticesArray.push_back(tri.normals[v].z);

				// Texture coordinates
				sortedVerticesArray.push_back(tri.texCoords[v].x);
				sortedVerticesArray.push_back(tri.texCoords[v].y);

				// Tangent
				sortedVerticesArray.push_back(tri.tangents[v].x);
				sortedVerticesArray.push_back(tri.tangents[v].y);
				sortedVerticesArray.push_back(tri.tangents[v].z);

				// Bitangent
				sortedVerticesArray.push_back(tri.bitangents[v].x);
				sortedVerticesArray.push_back(tri.bitangents[v].y);
				sortedVerticesArray.push_back(tri.bitangents[v].z);
			}
		}
	}
};

class ReflectiveCube : public Objects {
	float x, y, z, scaleX, scaleY, scaleZ;
public:
	std::vector<float> verticesArray;
	GLuint reflectionFBO;        // Framebuffer for reflection
	GLuint reflectionTexture;    // Texture to store reflection
	GLuint reflectionDepth;      // Depth buffer for reflection
	int reflectionWidth;         // Width of reflection texture
	int reflectionHeight;        // Height of reflection texture

	// Store scene objects that should be reflected
	std::vector<std::unique_ptr<Objects>>* sceneObjects;

	ReflectiveCube(glm::mat4& view, glm::mat4& projection, SCamera& camera, Light* light,
		std::vector<std::unique_ptr<Objects>>* objects)
		: Objects(view, projection, camera, light), sceneObjects(objects)
	{
		// Small in x-axis, stretched in y and z
		x = -600.f, y = 210.f, z = 0.f, scaleX = 0.3f, scaleY = 300.0f, scaleZ = 500.0f;

		// Resolution of reflection texture
		reflectionWidth = 1024;
		reflectionHeight = 1024;

		// Same cube vertices as before
		verticesArray = {
			// Back Face (-Z) - Black
			-0.5f, -0.5f, -0.5f,  0.f, 0.f, -1.f,  0.0f, 0.0f,  1,0,0,  0,1,0,
			 0.5f, -0.5f, -0.5f,  0.f, 0.f, -1.f,  1.0f, 0.0f,  1,0,0,  0,1,0,
			 0.5f,  0.5f, -0.5f,  0.f, 0.f, -1.f,  1.0f, 1.0f,  1,0,0,  0,1,0,
			 0.5f,  0.5f, -0.5f,  0.f, 0.f, -1.f,  1.0f, 1.0f,  1,0,0,  0,1,0,
			-0.5f,  0.5f, -0.5f,  0.f, 0.f, -1.f,  0.0f, 1.0f,  1,0,0,  0,1,0,
			-0.5f, -0.5f, -0.5f,  0.f, 0.f, -1.f,  0.0f, 0.0f,  1,0,0,  0,1,0,

			// Front Face (+Z) - Black
			-0.5f, -0.5f,  0.5f,  0.f, 0.f, 1.f,  0.0f, 0.0f,  1,0,0,  0,1,0,
			 0.5f, -0.5f,  0.5f,  0.f, 0.f, 1.f,  1.0f, 0.0f,  1,0,0,  0,1,0,
			 0.5f,  0.5f,  0.5f,  0.f, 0.f, 1.f,  1.0f, 1.0f,  1,0,0,  0,1,0,
			 0.5f,  0.5f,  0.5f,  0.f, 0.f, 1.f,  1.0f, 1.0f,  1,0,0,  0,1,0,
			-0.5f,  0.5f,  0.5f,  0.f, 0.f, 1.f,  0.0f, 1.0f,  1,0,0,  0,1,0,
			-0.5f, -0.5f,  0.5f,  0.f, 0.f, 1.f,  0.0f, 0.0f,  1,0,0,  0,1,0,

			// Left Face (-X) - Black
			-0.5f,  0.5f,  0.5f, -1.f, 0.f, 0.f,  1.0f, 1.0f,  0,0,-1,  0,1,0,
			-0.5f,  0.5f, -0.5f, -1.f, 0.f, 0.f,  0.0f, 1.0f,  0,0,-1,  0,1,0,
			-0.5f, -0.5f, -0.5f, -1.f, 0.f, 0.f,  0.0f, 0.0f,  0,0,-1,  0,1,0,
			-0.5f, -0.5f, -0.5f, -1.f, 0.f, 0.f,  0.0f, 0.0f,  0,0,-1,  0,1,0,
			-0.5f, -0.5f,  0.5f, -1.f, 0.f, 0.f,  1.0f, 0.0f,  0,0,-1,  0,1,0,
			-0.5f,  0.5f,  0.5f, -1.f, 0.f, 0.f,  1.0f, 1.0f,  0,0,-1,  0,1,0,

			// Right Face (+X) - Reflective
			 0.5f,  0.5f,  0.5f,  1.f, 0.f, 0.f,  0.0f, 1.0f,  0,0,1,  0,1,0,
			 0.5f,  0.5f, -0.5f,  1.f, 0.f, 0.f,  1.0f, 1.0f,  0,0,1,  0,1,0,
			 0.5f, -0.5f, -0.5f,  1.f, 0.f, 0.f,  1.0f, 0.0f,  0,0,1,  0,1,0,
			 0.5f, -0.5f, -0.5f,  1.f, 0.f, 0.f,  1.0f, 0.0f,  0,0,1,  0,1,0,
			 0.5f, -0.5f,  0.5f,  1.f, 0.f, 0.f,  0.0f, 0.0f,  0,0,1,  0,1,0,
			 0.5f,  0.5f,  0.5f,  1.f, 0.f, 0.f,  0.0f, 1.0f,  0,0,1,  0,1,0,

			 // Bottom Face (-Y) - Black
			 -0.5f, -0.5f, -0.5f,  0.f, -1.f, 0.f,  0.0f, 0.0f,  1,0,0,  0,0,1,
			  0.5f, -0.5f, -0.5f,  0.f, -1.f, 0.f,  1.0f, 0.0f,  1,0,0,  0,0,1,
			  0.5f, -0.5f,  0.5f,  0.f, -1.f, 0.f,  1.0f, 1.0f,  1,0,0,  0,0,1,
			  0.5f, -0.5f,  0.5f,  0.f, -1.f, 0.f,  1.0f, 1.0f,  1,0,0,  0,0,1,
			 -0.5f, -0.5f,  0.5f,  0.f, -1.f, 0.f,  0.0f, 1.0f,  1,0,0,  0,0,1,
			 -0.5f, -0.5f, -0.5f,  0.f, -1.f, 0.f,  0.0f, 0.0f,  1,0,0,  0,0,1,

			 // Top Face (+Y) - Black
			 -0.5f,  0.5f, -0.5f,  0.f, 1.f, 0.f,  0.0f, 0.0f,  1,0,0,  0,0,-1,
			  0.5f,  0.5f, -0.5f,  0.f, 1.f, 0.f,  1.0f, 0.0f,  1,0,0,  0,0,-1,
			  0.5f,  0.5f,  0.5f,  0.f, 1.f, 0.f,  1.0f, 1.0f,  1,0,0,  0,0,-1,
			  0.5f,  0.5f,  0.5f,  0.f, 1.f, 0.f,  1.0f, 1.0f,  1,0,0,  0,0,-1,
			 -0.5f,  0.5f,  0.5f,  0.f, 1.f, 0.f,  0.0f, 1.0f,  1,0,0,  0,0,-1,
			 -0.5f,  0.5f, -0.5f,  0.f, 1.f, 0.f,  0.0f, 0.0f,  1,0,0,  0,0,-1,
		};
	}

	void init() override
	{
		glCreateBuffers(1, &buffer);
		glGenVertexArrays(1, &vertexArray);

		program = CompileShader("mirror.vert", "mirror.frag");

		// Setup the reflection framebuffer
		setupReflectionFBO();

		glNamedBufferStorage(buffer, verticesArray.size() * sizeof(float), verticesArray.data(), 0);
		glBindVertexArray(vertexArray);
		glBindBuffer(GL_ARRAY_BUFFER, buffer);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void*)0);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void*)(3 * sizeof(float)));//normal
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void*)(6 * sizeof(float))); //texture
		glEnableVertexAttribArray(2);
		glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void*)(8 * sizeof(float))); //tangent
		glEnableVertexAttribArray(3);
		glVertexAttribPointer(4, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void*)(11 * sizeof(float))); //bitangent
		glEnableVertexAttribArray(4);
		glBindVertexArray(0);
	}

	void setupReflectionFBO()
	{
		// Create FBO
		glGenFramebuffers(1, &reflectionFBO);
		glBindFramebuffer(GL_FRAMEBUFFER, reflectionFBO);

		// Create texture for color buffer
		glGenTextures(1, &reflectionTexture);
		glBindTexture(GL_TEXTURE_2D, reflectionTexture);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, reflectionWidth, reflectionHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, reflectionTexture, 0);

		// Create renderbuffer for depth
		glGenRenderbuffers(1, &reflectionDepth);
		glBindRenderbuffer(GL_RENDERBUFFER, reflectionDepth);
		glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT, reflectionWidth, reflectionHeight);
		glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, reflectionDepth);

		// Check FBO status
		if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
			std::cout << "ERROR: Reflection Framebuffer not complete!" << std::endl;

		glBindFramebuffer(GL_FRAMEBUFFER, 0);
	}

	void renderReflection(const glm::mat4& projectedLightSpaceMatrix, std::vector<float>& shadowCascadeLevels,
		const unsigned int cascadeTexture)
	{
		// Only render reflection if we have scene objects
		if (!sceneObjects || sceneObjects->empty())
			return;

		// Bind reflection framebuffer
		glBindFramebuffer(GL_FRAMEBUFFER, reflectionFBO);
		glViewport(0, 0, reflectionWidth, reflectionHeight);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		// Calculate reflection plane in world space (right face)
		// For +X face, normal is (1, 0, 0) in object space
		glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(x, y, z));
		model = glm::scale(model, glm::vec3(scaleX, scaleY, scaleZ));

		// Transform normal to world space
		glm::vec3 normal = glm::normalize(glm::mat3(glm::transpose(glm::inverse(model))) * glm::vec3(1.0f, 0.0f, 0.0f));

		// Point on the reflection plane (center of right face)
		glm::vec3 planePoint = glm::vec3(model * glm::vec4(0.5f, 0.0f, 0.0f, 1.0f));

		// Distance from origin to plane
		float d = -glm::dot(normal, planePoint);

		// Reflection plane in homogeneous coordinates
		glm::vec4 reflectionPlane = glm::vec4(normal, d);

		// Calculate reflection matrix
		glm::mat4 reflectionMat = makeReflectionMatrix(reflectionPlane); //glm::reflect(glm::mat4(1.0f), reflectionPlane);

		// Store original camera position
		glm::vec3 origCamPos = camera.Position;
		glm::mat4 origView = view;

		// Calculate reflected camera position
		glm::vec3 reflectedCamPos = glm::vec3(reflectionMat * glm::vec4(origCamPos, 1.0f));

		// Create view matrix for reflected camera
		glm::mat4 reflectionView = glm::lookAt(
			reflectedCamPos,
			reflectedCamPos + camera.Front,  // Keep looking in same direction
			-camera.Up                       // Flip up vector
		);

		// Update view matrix temporarily
		view = reflectionView;

		// Render scene objects from reflected viewpoint
		for (int i = 0; i < sceneObjects->size(); i++) {
			

			//sceneObjects->at(i)->renderloop(projectedLightSpaceMatrix, shadowCascadeLevels, cascadeTexture);
			// Skip rendering the cube itself in the reflection
			if (sceneObjects->at(i).get() != this) {
				sceneObjects->at(i)->renderloop(projectedLightSpaceMatrix, shadowCascadeLevels, cascadeTexture);
			}
		}

		// Restore original view matrix
		view = origView;

		// Unbind reflection framebuffer
		glBindFramebuffer(GL_FRAMEBUFFER, 0);

		// Reset viewport to window size
		int width, height;
		glfwGetFramebufferSize(glfwGetCurrentContext(), &width, &height);
		glViewport(0, 0, width, height);
	}

	glm::mat4 makeReflectionMatrix(const glm::vec4& plane) {
		float a = plane.x;
		float b = plane.y;
		float c = plane.z;
		float d = plane.w;

		return glm::mat4(
			1 - 2 * a * a, -2 * a * b, -2 * a * c, -2 * a * d,
			-2 * b * a, 1 - 2 * b * b, -2 * b * c, -2 * b * d,
			-2 * c * a, -2 * c * b, 1 - 2 * c * c, -2 * c * d,
			0, 0, 0, 1
		);
	}


	void renderloop(const glm::mat4& projectedLightSpaceMatrix, std::vector<float>& shadowCascadeLevels,
		const unsigned int cascadeTexture) override
	{
		// First render the scene reflection to texture
		renderReflection(projectedLightSpaceMatrix, shadowCascadeLevels, cascadeTexture);

		// Now render the cube with reflection texture
		glUseProgram(program);

		// Bind reflection texture
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, reflectionTexture);
		glUniform1i(glGetUniformLocation(program, "reflectionTexture"), 0);

		// Set matrices
		glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(x, y, z));
		model = glm::scale(model, glm::vec3(scaleX, scaleY, scaleZ));
		glUniformMatrix4fv(glGetUniformLocation(program, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glUniformMatrix4fv(glGetUniformLocation(program, "view"), 1, GL_FALSE, glm::value_ptr(view));
		glUniformMatrix4fv(glGetUniformLocation(program, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

		// Pass camera position
		glUniform3fv(glGetUniformLocation(program, "viewPos"), 1, glm::value_ptr(camera.Position));

		// Draw black faces first
		glDisable(GL_BLEND);
		glEnable(GL_DEPTH_TEST);
		glBindVertexArray(vertexArray);

		// Back face
		glUniform1i(glGetUniformLocation(program, "isReflective"), 0); // 0 = not reflective, use black
		glDrawArrays(GL_TRIANGLES, 0, 6);

		// Front face
		glUniform1i(glGetUniformLocation(program, "isReflective"), 0);
		glDrawArrays(GL_TRIANGLES, 6, 6);

		// Left face
		glUniform1i(glGetUniformLocation(program, "isReflective"), 0);
		glDrawArrays(GL_TRIANGLES, 12, 6);

		// Bottom face
		glUniform1i(glGetUniformLocation(program, "isReflective"), 0);
		glDrawArrays(GL_TRIANGLES, 24, 6);

		// Top face
		glUniform1i(glGetUniformLocation(program, "isReflective"), 0);
		glDrawArrays(GL_TRIANGLES, 30, 6);

		// Now draw the reflective face with the reflection texture
		glUniform1i(glGetUniformLocation(program, "isReflective"), 1); // 1 = reflective
		glDrawArrays(GL_TRIANGLES, 18, 6); // Right face

		glBindVertexArray(0);
	}

	// Position controls
	void setPosition(float newX, float newY, float newZ) {
		x = newX;
		y = newY;
		z = newZ;
	}

	// Scale controls
	void setScale(float newScaleX, float newScaleY, float newScaleZ) {
		scaleX = newScaleX;
		scaleY = newScaleY;
		scaleZ = newScaleZ;
	}

	// Set scene objects that should be reflected
	void setSceneObjects(std::vector<std::unique_ptr<Objects>>* objects) {
		sceneObjects = objects;
	}

	~ReflectiveCube() {
		// Clean up resources
		glDeleteFramebuffers(1, &reflectionFBO);
		glDeleteTextures(1, &reflectionTexture);
		glDeleteRenderbuffers(1, &reflectionDepth);
	}
};

/*
verticesArray =
		{
			//back face
			//pos					//col				//normal
			-0.5f, -0.5f, -0.5f,  	1.f, 1.f, 1.0f, 1.0f,	0.f, 0.f, -1.f,
			0.5f, -0.5f, -0.5f,  	1.f, 1.f, 1.0f,	1.0f,	0.f, 0.f, -1.f,
			0.5f,  0.5f, -0.5f,  	1.f, 1.f, 1.0f,	1.0f,	0.f, 0.f, -1.f,
			0.5f,  0.5f, -0.5f,  	1.f, 1.f, 1.0f,	1.0f,	0.f, 0.f, -1.f,
			-0.5f,  0.5f, -0.5f,  	1.f, 1.f, 1.0f,	1.0f,	0.f, 0.f, -1.f,
			-0.5f, -0.5f, -0.5f,  	1.f, 1.f, 1.0f,	1.0f,	0.f, 0.f, -1.f,

			//front face
			-0.5f, -0.5f,  0.5f,  	1.0f, 1.0f, 1.0f, 1.0f,		0.f, 0.f, 1.f,
			0.5f, -0.5f,  0.5f,  	1.0f, 1.0f, 1.0f, 1.0f,		0.f, 0.f, 1.f,
			0.5f,  0.5f,  0.5f,  	1.0f, 1.0f, 1.0f, 1.0f,		0.f, 0.f, 1.f,
			0.5f,  0.5f,  0.5f,  	1.0f, 1.0f, 1.0f, 1.0f,		0.f, 0.f, 1.f,
			-0.5f,  0.5f,  0.5f,  	1.0f, 1.0f, 1.0f, 1.0f,		0.f, 0.f, 1.f,
			-0.5f, -0.5f,  0.5f,  	1.0f, 1.0f, 1.0f, 1.0f,		0.f, 0.f, 1.f,

			//left face
			-0.5f,  0.5f,  0.5f,  	1.0f, 1.0f, 1.0f, 0.8f,		-1.f, 0.f, 0.f,
			-0.5f,  0.5f, -0.5f,  	1.0f, 1.0f, 1.0f, 0.8f,		-1.f, 0.f, 0.f,
			-0.5f, -0.5f, -0.5f,  	1.0f, 1.0f, 1.0f, 0.8f,		-1.f, 0.f, 0.f,
			-0.5f, -0.5f, -0.5f,  	1.0f, 1.0f, 1.0f, 0.8f,		-1.f, 0.f, 0.f,
			-0.5f, -0.5f,  0.5f,  	1.0f, 1.0f, 1.0f, 0.8f,		-1.f, 0.f, 0.f,
			-0.5f,  0.5f,  0.5f,  	1.0f, 1.0f, 1.0f, 0.8f,		-1.f, 0.f, 0.f,

			//right face
			0.5f,  0.5f,  0.5f,  	1.f, 1.0f, 1.0f, 0.8f,		1.f, 0.f, 0.f,
			0.5f,  0.5f, -0.5f,  	1.f, 1.0f, 1.0f, 0.8f,		1.f, 0.f, 0.f,
			0.5f, -0.5f, -0.5f, 	1.f, 1.0f, 1.0f, 0.8f,		1.f, 0.f, 0.f,
			0.5f, -0.5f, -0.5f,  	1.f, 1.0f, 1.0f, 0.8f,		1.f, 0.f, 0.f,
			0.5f, -0.5f,  0.5f,  	1.f, 1.0f, 1.0f, 0.8f,		1.f, 0.f, 0.f,
			0.5f,  0.5f,  0.5f,  	1.f, 1.0f, 1.0f, 0.8f,		1.f, 0.f, 0.f,

			//bottom face
			-0.5f, -0.5f, -0.5f,  	1.f, 1.0f, 1.0f, 0.2f,		0.f, -1.f, 0.f,
			0.5f, -0.5f, -0.5f,  	1.f, 1.0f, 1.0f, 0.2f, 		0.f, -1.f, 0.f,
			0.5f, -0.5f,  0.5f,  	1.f, 1.0f, 1.0f, 0.2f,		0.f, -1.f, 0.f,
			0.5f, -0.5f,  0.5f,  	1.f, 1.0f, 1.0f, 0.2f, 		0.f, -1.f, 0.f,
			-0.5f, -0.5f,  0.5f,  	1.f, 1.0f, 1.0f, 0.2f, 		0.f, -1.f, 0.f,
			-0.5f, -0.5f, -0.5f,  	1.f, 1.0f, 1.0f, 0.2f, 		0.f, -1.f, 0.f,

			//top face
			-0.5f,  0.5f, -0.5f,  	0.2f, 0.2f, 0.2f, 1.f,		0.f, 1.f, 0.f,
			0.5f,  0.5f, -0.5f,  	0.2f, 0.2f, 0.2f, 1.f,		0.f, 1.f, 0.f,
			0.5f,  0.5f,  0.5f,  	0.2f, 0.2f, 0.2f, 1.f,		0.f, 1.f, 0.f,
			0.5f,  0.5f,  0.5f,  	0.2f, 0.2f, 0.2f, 1.f,		0.f, 1.f, 0.f,
			-0.5f,  0.5f,  0.5f,  	0.2f, 0.2f, 0.2f, 1.f,		0.f, 1.f, 0.f,
			-0.5f,  0.5f, -0.5f, 	0.2f, 0.2f, 0.2f, 1.f,		0.f, 1.f, 0.f,
		};

*/
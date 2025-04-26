#pragma once
#include <filesystem>
namespace fs = std::filesystem;

float bulbPower = 500000.0f;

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
	virtual void renderloop(const glm::mat4& projectedLightSpaceMatrix){}
	virtual void renderDepthMap(const glm::mat4& projectedLightSpaceMatrix, unsigned int& shadowProgram) {}
	void setShadowTexture(unsigned int shadow, unsigned int cubeShadow) { shadowMap = shadow;  cubeMap = cubeShadow; }
	virtual void renderCubeMap(unsigned int& shadowProgram) {}
};

class House : public Objects
{
	float x, y, z, scale;
public:
	House(glm::mat4& view, glm::mat4& projection, SCamera& camera, Light* light)
		: Objects(view, projection, camera, light)
	{
		x = 57.0f, y = 45.f, z = -10.0f, scale = 0.8f;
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
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, shadowMap);
		glUniform1i(glGetUniformLocation(program, "shadowMap"), 0);


		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, texture);
		glUniform1i(glGetUniformLocation(program, "diffuseTexture"), 1);

		glActiveTexture(GL_TEXTURE2);
		glBindTexture(GL_TEXTURE_CUBE_MAP, cubeMap);
		glUniform1i(glGetUniformLocation(program, "cubeMap"), 2);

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
		const float bulbLuminousPower = 800.0f;
		const float bulbEfficiency = 1.0f;
		glUniform1f(glGetUniformLocation(program, "bulbPower"), bulbPower);
		glUniform1f(glGetUniformLocation(program, "bulbEfficiency"), 1.0f);


		glUniform1f(glGetUniformLocation(program, "far_plane"), CUBE_MAP_FAR_PLANE);

		glUseProgram(program);
		glBindVertexArray(vertexArray);
		glDrawArrays(GL_TRIANGLES, 0, vertices.size());
		glBindVertexArray(0);
		//processInput();
	}


	void renderDepthMap(const glm::mat4& projectedLightSpaceMatrix, unsigned int& shadowProgram) override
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

	void renderCubeMap(unsigned int& shadowProgram) override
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

	void renderloop(const glm::mat4& projectedLightSpaceMatrix) override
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


	void renderDepthMap(const glm::mat4& projectedLightSpaceMatrix, unsigned int& shadowProgram) override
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

	void renderCubeMap(unsigned int& shadowProgram) override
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
		x = -3987.52, y = 2036.0f, z = -2634.73f, scale = 200.f, rotate = 0;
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

	glm::vec3 earthPos = glm::vec3(0.f, 1036.f, -2319.0f); // Earth's fixed position

	glm::vec3 getPosition()
	{
		return glm::vec3(x, y, z);
	}

	void rotateMoon()
	{

		if (orbitAngle < 0)
			orbitSpeed = -orbitSpeed;
		else if (orbitAngle > 180)
			orbitSpeed = -orbitSpeed;



		orbitAngle += orbitSpeed;

		//std::cout << "Orbit angle is " << orbitAngle << std::endl;


		// Circular orbit around the Earth in the XZ plane
		x = earthPos.x - orbitRadius * cos(DEG2RAD(orbitAngle));
		z = earthPos.z + orbitRadius * sin(DEG2RAD(-orbitAngle));
		y = earthPos.y;

		if (rotate > 180)
			rotateSpeed = -rotateSpeed;
		if (rotate < 0)
			rotateSpeed = -rotateSpeed;

		rotate += rotateSpeed;
		
		//glm::vec3 moonToEarth = earthPos - getPosition();
		//glm::vec3 lightDirection = glm::normalize(moonToEarth);
		//light.updateLightDir(lightDirection);
		//light.updateLightPos(getPosition());
		/*glm::mat3 newLigthDirMat = glm::rotate(glm::mat4(1.f), glm::radians(rotate), glm::vec3(1.0f, 1.0f, .0f));
		glm::vec3 newLightDir = newLigthDirMat * glm::vec3(1.0f, -1.0f, .0f);
		light->updateLightDir(newLightDir);
		light->updateLightPos(glm::vec3(x, y, z));

		//printObject(this->light.pos);
		//printObject(getPosition());
		*/

		static const glm::vec3 localLightDir(0.0f, 0.0f, 1.0f);

		
		glm::mat4 selfRot = glm::rotate(
			glm::mat4(1.0f),
			glm::radians(rotate),
			glm::vec3(0.0f, 1.0f, 0.0f)
		);
		
		glm::vec3 worldLightDir = glm::normalize(glm::mat3(selfRot) * localLightDir);

		
		light->updateLightDir(worldLightDir);
		light->updateLightPos(glm::vec3(x, y, z));



	}
};

class Tree : public Objects
{
	float x, y, z, scale, rotate;
public:
	Tree(glm::mat4& view, glm::mat4& projection, SCamera& camera, Light* light)
		: Objects(view, projection, camera, light)
	{
		x = 300.0f, y = -14.0f, z = 10.0f, scale = 1.f, rotate = 0.01f;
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
		const float bulbLuminousPower = 800.0f;
		const float bulbEfficiency = 1.0f;

		glUniform1f(glGetUniformLocation(program, "bulbPower"), bulbPower);
		glUniform1f(glGetUniformLocation(program, "bulbEfficiency"), 1.0f);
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
		glUniformMatrix4fv(glGetUniformLocation(shadowProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glDrawArrays(GL_TRIANGLES, 0, vertices.size());
		glBindVertexArray(0);
	}

	void renderCubeMap(unsigned int& shadowProgram) 
	{
		glm::mat4 model = glm::mat4(1.f);
		model = glm::translate(model, glm::vec3(x, y, z));
		model = glm::scale(model, glm::vec3(scale));
		glBindVertexArray(vertexArray);
		glUniformMatrix4fv(glGetUniformLocation(shadowProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glDrawArrays(GL_TRIANGLES, 0, vertices.size());

		model = glm::translate(model, glm::vec3(-x, y, z));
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

	void renderloop(const glm::mat4& projectedLightSpaceMatrix) override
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


	void renderDepthMap(const glm::mat4& projectedLightSpaceMatrix, unsigned int& shadowProgram) override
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
		x = 512.0f, y = 500.0f, z = -126.f, scaleX = 10.f, scaleY = 10.f, scaleZ = 10.f;
		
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

	void renderloop(const glm::mat4& projectedLightSpaceMatrix) override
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
		//processInput();
	}


	void renderDepthMap(const glm::mat4& projectedLightSpaceMatrix, unsigned int& shadowProgram) override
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

	Floor(glm::mat4& view, glm::mat4& projection, SCamera& camera, Light* light)
		: Objects(view, projection, camera, light)
	{
		x = 0.f, y = -3.0f, z = -100.0f, scaleX = 1500.f,   scaleY = 100.f, scaleZ = 1500.f;
		verticesArray = {
			// back face
			-0.5f, -0.5f, -0.5f,  0.f, 0.f, -1.f,  0.0f, 0.0f,
			 0.5f, -0.5f, -0.5f,  0.f, 0.f, -1.f,  1.0f, 0.0f,
			 0.5f,  0.5f, -0.5f,  0.f, 0.f, -1.f,  1.0f, 1.0f,
			 0.5f,  0.5f, -0.5f,  0.f, 0.f, -1.f,  1.0f, 1.0f,
			-0.5f,  0.5f, -0.5f,  0.f, 0.f, -1.f,  0.0f, 1.0f,
			-0.5f, -0.5f, -0.5f,  0.f, 0.f, -1.f,  0.0f, 0.0f,

			// front face
			-0.5f, -0.5f,  0.5f,  0.f, 0.f, 1.f,  0.0f, 0.0f,
			 0.5f, -0.5f,  0.5f,  0.f, 0.f, 1.f,  1.0f, 0.0f,
			 0.5f,  0.5f,  0.5f,  0.f, 0.f, 1.f,  1.0f, 1.0f,
			 0.5f,  0.5f,  0.5f,  0.f, 0.f, 1.f,  1.0f, 1.0f,
			-0.5f,  0.5f,  0.5f,  0.f, 0.f, 1.f,  0.0f, 1.0f,
			-0.5f, -0.5f,  0.5f,  0.f, 0.f, 1.f,  0.0f, 0.0f,

			// left face
			-0.5f,  0.5f,  0.5f, -1.f, 0.f, 0.f,  1.0f, 1.0f,
			-0.5f,  0.5f, -0.5f, -1.f, 0.f, 0.f,  0.0f, 1.0f,
			-0.5f, -0.5f, -0.5f, -1.f, 0.f, 0.f,  0.0f, 0.0f,
			-0.5f, -0.5f, -0.5f, -1.f, 0.f, 0.f,  0.0f, 0.0f,
			-0.5f, -0.5f,  0.5f, -1.f, 0.f, 0.f,  1.0f, 0.0f,
			-0.5f,  0.5f,  0.5f, -1.f, 0.f, 0.f,  1.0f, 1.0f,

			// right face
			 0.5f,  0.5f,  0.5f,  1.f, 0.f, 0.f,  0.0f, 1.0f,
			 0.5f,  0.5f, -0.5f,  1.f, 0.f, 0.f,  1.0f, 1.0f,
			 0.5f, -0.5f, -0.5f,  1.f, 0.f, 0.f,  1.0f, 0.0f,
			 0.5f, -0.5f, -0.5f,  1.f, 0.f, 0.f,  1.0f, 0.0f,
			 0.5f, -0.5f,  0.5f,  1.f, 0.f, 0.f,  0.0f, 0.0f,
			 0.5f,  0.5f,  0.5f,  1.f, 0.f, 0.f,  0.0f, 1.0f,

			 // bottom face
			 -0.5f, -0.5f, -0.5f,  0.f, -1.f, 0.f,  0.0f, 0.0f,
			  0.5f, -0.5f, -0.5f,  0.f, -1.f, 0.f,  1.0f, 0.0f,
			  0.5f, -0.5f,  0.5f,  0.f, -1.f, 0.f,  1.0f, 1.0f,
			  0.5f, -0.5f,  0.5f,  0.f, -1.f, 0.f,  1.0f, 1.0f,
			 -0.5f, -0.5f,  0.5f,  0.f, -1.f, 0.f,  0.0f, 1.0f,
			 -0.5f, -0.5f, -0.5f,  0.f, -1.f, 0.f,  0.0f, 0.0f,

			 // top face
			 -0.5f,  0.5f, -0.5f,  0.f, 1.f, 0.f,  0.0f, 0.0f,
			  0.5f,  0.5f, -0.5f,  0.f, 1.f, 0.f,  1.0f, 0.0f,
			  0.5f,  0.5f,  0.5f,  0.f, 1.f, 0.f,  1.0f, 1.0f,
			  0.5f,  0.5f,  0.5f,  0.f, 1.f, 0.f,  1.0f, 1.0f,
			 -0.5f,  0.5f,  0.5f,  0.f, 1.f, 0.f,  0.0f, 1.0f,
			 -0.5f,  0.5f, -0.5f,  0.f, 1.f, 0.f,  0.0f, 0.0f,
		};

	}

	void init()
	{

		glCreateBuffers(1, &buffer);
		glGenVertexArrays(1, &vertexArray);

		program = CompileShader("floor.vert", "floor.frag");

		texture = setup_texture("Textures/metal_plate_02_diff_1k.jpg");


		glNamedBufferStorage(buffer, verticesArray.size() * sizeof(float), verticesArray.data(), 0);
		glBindVertexArray(vertexArray);
		glBindBuffer(GL_ARRAY_BUFFER, buffer);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));//normal
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float))); //texture
		glEnableVertexAttribArray(2);
		glBindVertexArray(0);

	}

	void renderloop(const glm::mat4& projectedLightSpaceMatrix) override
	{
		// 1) Use shader and bind textures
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


		// 2) Model matrix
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
		glUniform1f(glGetUniformLocation(program, "bulbEfficiency"), 1.0f);
		glUniform1f(glGetUniformLocation(program, "far_plane"), CUBE_MAP_FAR_PLANE);

		glBindVertexArray(vertexArray);
		glDrawArrays(GL_TRIANGLES, 0, 36);
		glBindVertexArray(0);

		//processInput();
	}



	void renderDepthMap(const glm::mat4& projectedLightSpaceMatrix, unsigned int& shadowProgram) override
	{
		glBindVertexArray(vertexArray);
		glm::mat4 model = glm::mat4(1.f);
		model = glm::translate(model, glm::vec3(x, y, z));
		model = glm::scale(model, glm::vec3(scaleX, scaleY, scaleZ));
		glUniformMatrix4fv(glGetUniformLocation(shadowProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glDrawArrays(GL_TRIANGLES, 0, 36);
		glBindVertexArray(0);
	}

	void renderCubeMap(unsigned int& shadowProgram) override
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

	void renderloop(const glm::mat4& projectedLightSpaceMatrix) override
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
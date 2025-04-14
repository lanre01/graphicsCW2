
class Objects {
public:
	unsigned int buffer;
	unsigned int texture;
	unsigned int vertexArray;
	unsigned int program;
	unsigned int shadowMap;
	std::vector<Vertex> vertices;
	Light light;
	glm::mat4 view;
	glm::mat4 projection;
	SCamera camera;
	
	Objects(glm::mat4& view, glm::mat4& projection, SCamera& camera)
		:camera(camera),
		view(view),
		projection(projection)
	{
	}

	virtual void init();
	virtual void renderloop(const glm::mat4& projectedLightSpaceMatrix);
	virtual void renderDepthMap(const glm::mat4& projectedLightSpaceMatrix, unsigned int& shadowProgram);
	void setShadowTexture(unsigned int t) { shadowMap = t; }
	void setLight(Light& l) { light = l; }
};


class House : Objects
{
	float x, y, z, scale;
	House(glm::mat4& view, glm::mat4& projection, SCamera& camera)
		: Objects(view, projection, camera)
	{
		x = 68.0f, y = 34.0f, z = -44.0f, scale = 1.f;
	}
	void init() 
	{
		glCreateBuffers(1, &buffer);
		glGenVertexArrays(1, &vertexArray);

		program = CompileShader("triangle.vert", "triangle.frag");
		texture = setup_texture("objs/single-room-building/textures/room.jpeg");
		loadHouse(vertices);
		
		glNamedBufferStorage(buffer,
			vertices.size() * sizeof(Vertex), vertices.data(), 0);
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
		
	}


	void renderDepthMap(const glm::mat4& projectedLightSpaceMatrix, unsigned int& shadowProgram) override
	{
		glm::mat4 model = glm::mat4(1.f);
		model = glm::translate(model, glm::vec3(x, y, z));
		glBindVertexArray(VAOs[0]);
		glUniformMatrix4fv(glGetUniformLocation(shadowProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glDrawArrays(GL_TRIANGLES, 0, vertices.size());
	}

private:

	std::vector<Triangle> tris;

	void loadHouse(std::vector<Vertex>& vertices)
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


	

};

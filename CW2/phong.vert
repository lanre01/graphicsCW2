#version 450 core

layout(location = 0) in vec3 vPos;
layout(location = 1) in vec4 vCol;
layout(location = 2) in vec3 vNor;


uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat4 projectedLightSpaceMatrix;

out vec4 col;
out vec3 nor;
out vec3 FragPosWorldSpace;
out vec4 FragPosProjectedLightSpaceMatrix;

void main()
{
	gl_Position = projection * view * model * vec4(vPos, 1.f);
	col = vCol;
	nor = mat3(transpose(inverse(model))) * vNor;
	FragPosWorldSpace = vec3(model * vec4(vPos, 1.f));
	FragPosProjectedLightSpaceMatrix = projectedLightSpaceMatrix * model * vec4(vPos, 1.f);
}

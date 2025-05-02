#version 450 core

layout(location = 0) in vec3 vPos;
layout(location = 1) in vec3 vNor;
layout(location = 2) in vec2 vTex;
layout(location = 3) in vec3 vTangent;
layout(location = 4) in vec3 vBitangent;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat4 projectedLightSpaceMatrix;
//uniform vec3 lightPos;
//uniform vec3 camPos;
//uniform vec3 bulbPos;

out vec3 nor;
out vec3 FragPosWorldSpace;
out vec4 FragPosProjectedLightSpaceMatrix;
out vec2 texCoord;
//out vec3 tangentLightPos;
//out vec3 tangentViewPos;
//out vec3 tangentFragPos;
//out vec3 tangentBulbPos;
out mat3 TBN;


void main()
{
	gl_Position = projection * view * model * vec4(vPos, 1.f);
	nor = mat3(transpose(inverse(model))) * vNor;
	FragPosWorldSpace = vec3(model * vec4(vPos, 1.f));
	FragPosProjectedLightSpaceMatrix = projectedLightSpaceMatrix * model * vec4(vPos, 1.f);
	texCoord = vTex;

	mat3 normalMatrix = transpose(inverse(mat3(model)));
	vec3 T = normalize(normalMatrix * vTangent);
	vec3 N = normalize(normalMatrix * vNor);
	T = normalize(T - dot(T, N) * N);
	vec3 B = cross(N, T);

	TBN = mat3(T, B, N);
	//tangentLightPos = TBN * lightPos;
	//tangentBulbPos = TBN * bulbPos;
	//tangentViewPos = TBN * camPos;
	//tangentFragPos = TBN * FragPosWorldSpace;

}

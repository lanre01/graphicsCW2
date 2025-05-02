#version 450 core

layout (location = 0) out vec4 fColour;

in vec3 col;
in vec3 nor;
in vec3 FragPosWorldSpace;
in vec4 FragPosProjectedLightSpaceMatrix;
in float fragHeightPosModelSpace;

uniform vec3 lightDirection;
uniform vec3 lightColor;
uniform vec3 lightPos;
uniform vec3 camPos;


void main()
{
	float opacity = 0;
	float im = fragHeightPosModelSpace * 5.f;
	if(im < 5.0f){
		fColour = vec4(1.f, 1.f, 0.f, 1.f);
	}
	else
		fColour = vec4(col, 1.f);

	//float brightness = clamp((fragHeightPosModelSpace + 1.0) / 2.0, 0.0, 1.0);
	//fColour = vec4(vec3(brightness), 1.0);

}

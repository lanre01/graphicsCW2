#version 450 core

layout (location = 0) out vec3 fColor;

in vec3 col;

void main()
{
	fColor = col;
}
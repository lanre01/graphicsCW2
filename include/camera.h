#pragma once

#include <stdio.h>
#include <glm/glm.hpp>

struct SCamera
{
	enum Camera_Movement
	{
		FORWARD,
		BACKWARD,
		LEFT,
		RIGHT
	};

	glm::vec3 Position;
	glm::vec3 Front;
	glm::vec3 Up;
	glm::vec3 Right;

	glm::vec3 WorldUp;

	float Yaw;
	float Pitch;


	const float MovementSpeed = 5.5f;
	float MouseSensitivity = 1.f;



};


void InitCamera(SCamera& in)
{
	in.Front = glm::vec3(0.0f, 0.0f, -1.0f);
	in.Position = glm::vec3(0.0f, 0.0f, -10.0f);
	in.Up = glm::vec3(0.0f, 1.0f, 0.0f);
	in.WorldUp = in.Up;
	in.Right = glm::normalize(glm::cross(in.Front, in.WorldUp));

    in.Yaw = 89.f;   
    in.Pitch = 30.0f;
}

float cam_dist = 5.f;


void MoveAndOrientCamera(
    SCamera& in, glm::vec3 target,
    float distance, float xoffset,
    float yoffset)
{
    // Update Yaw and Pitch based on input
    in.Yaw += xoffset * in.MovementSpeed; // Rotate horizontally
    in.Pitch += yoffset * in.MovementSpeed; // Rotate vertically

    // Clamp Pitch to avoid flipping
    if (in.Pitch > 89.0f)
        in.Pitch = 89.0f;
    if (in.Pitch < -89.0f)
        in.Pitch = -89.0f;

    

    // Convert Yaw and Pitch to radians
    float yawRad = glm::radians(in.Yaw);
    float pitchRad = glm::radians(in.Pitch);


    //std::cout << "Pitch " << in.Pitch << std::endl;
    //std::cout << "Yaw " << in.Yaw << std::endl;

    // Calculate new camera position on the imaginary sphere
    in.Position.x = target.x + distance * cos(yawRad) * cos(pitchRad);
    const float heightOffset = 5.0f;
    in.Position.y = target.y + heightOffset + distance * sin(pitchRad);
    //in.Position.y = target.y + distance * sin(pitchRad);
    in.Position.z = target.z + distance * sin(yawRad) * cos(pitchRad);

    // Calculate the new Front vector (points from camera to target)
    in.Front = glm::normalize(target - in.Position);

    // Calculate the new Right vector (tangent to the sphere)
    in.Right = glm::normalize(glm::cross(in.Front, in.WorldUp));

    // Calculate the new Up vector (perpendicular to Front and Right)
    in.Up = glm::normalize(glm::cross(in.Right, in.Front));

}
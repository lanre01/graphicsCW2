#pragma once

#include <stdio.h>
#include <glm/glm.hpp>
#include <GL/glcorearb.h>
#include <glm/ext/matrix_transform.hpp>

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
    in.Position = glm::vec3(0.0f, 0.0f, 0.0f);
	in.Up = glm::vec3(0.0f, 1.0f, 0.0f);
	in.WorldUp = in.Up;
	in.Right = glm::normalize(glm::cross(in.Front, in.WorldUp));

    in.Yaw = 89.f;   
    in.Pitch = 30.0f;
}




float cam_dist = 1200.f;

bool mouse = false;

void MoveAndOrientCamera(
    SCamera& in, glm::vec3 target,
    float distance, float xoffset,
    float yoffset)
{
    if (!mouse)
    {
        // Update Yaw and Pitch based on input
        in.Yaw += xoffset * in.MovementSpeed; // Rotate horizontally
        in.Pitch += yoffset * in.MovementSpeed; // Rotate vertically
    }
    else {
        in.Yaw += xoffset * in.MouseSensitivity; // Rotate horizontally
        in.Pitch += yoffset * in.MouseSensitivity; // Rotate vertically
    }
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
    //in.Position.y = target.y + heightOffset + distance * sin(pitchRad);
    in.Position.y = target.y + distance * sin(pitchRad);
    in.Position.z = target.z + distance * sin(yawRad) * cos(pitchRad);

    // Calculate the new Front vector (points from camera to target)
    in.Front = glm::normalize(target - in.Position);

    // Calculate the new Right vector (tangent to the sphere)
    in.Right = glm::normalize(glm::cross(in.Front, in.WorldUp));

    // Calculate the new Up vector (perpendicular to Front and Right)
    in.Up = glm::normalize(glm::cross(in.Right, in.Front));

    //std::cout << in.Position.x << "," << in.Position.y << "," << in.Position.z << std::endl;
}


void updateCameraPosition(glm::vec3 newPos, SCamera camera)
{
    camera.Position += newPos;
    //std::cout << camera.Position.x << "," << camera.Position.y << "," << camera.Position.z << std::endl;
}

// Default camera values
const float YAW = -90.0f;
const float PITCH = 0.0f;
const float SPEED = 2.5f;
const float SENSITIVITY = 0.1f;
const float ZOOM = 45.0f;



class Camera
{
public:
    // camera Attributes
    glm::vec3 Position;
    glm::vec3 Front;
    glm::vec3 Up;
    glm::vec3 Right;
    glm::vec3 WorldUp;
    // euler Angles
    float Yaw;
    float Pitch;
    // camera options
    float MovementSpeed;
    float MouseSensitivity;
    float Zoom;

    enum Camera_Movement {
        FORWARD,
        BACKWARD,
        LEFT,
        RIGHT
    };

    // constructor with vectors
    Camera(glm::vec3 position = glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f), float yaw = YAW, float pitch = PITCH) : Front(glm::vec3(0.0f, 0.0f, -1.0f)), MovementSpeed(SPEED), MouseSensitivity(SENSITIVITY), Zoom(ZOOM)
    {
        Position = position;
        WorldUp = up;
        Yaw = yaw;
        Pitch = pitch;
        updateCameraVectors();
    }
    // constructor with scalar values
    Camera(float posX, float posY, float posZ, float upX, float upY, float upZ, float yaw, float pitch) : Front(glm::vec3(0.0f, 0.0f, -1.0f)), MovementSpeed(SPEED), MouseSensitivity(SENSITIVITY), Zoom(ZOOM)
    {
        Position = glm::vec3(posX, posY, posZ);
        WorldUp = glm::vec3(upX, upY, upZ);
        Yaw = yaw;
        Pitch = pitch;
        updateCameraVectors();
    }

    // returns the view matrix calculated using Euler Angles and the LookAt Matrix
    glm::mat4 GetViewMatrix()
    {
        return glm::lookAt(Position, Position + Front, Up);
    }

    // processes input received from any keyboard-like input system. Accepts input parameter in the form of camera defined ENUM (to abstract it from windowing systems)
    void ProcessKeyboard(Camera_Movement direction, float deltaTime)
    {
        float velocity = MovementSpeed * deltaTime;
        if (direction == FORWARD)
            Position += Front * velocity;
        if (direction == BACKWARD)
            Position -= Front * velocity;
        if (direction == LEFT)
            Position -= Right * velocity;
        if (direction == RIGHT)
            Position += Right * velocity;
    }

    // processes input received from a mouse input system. Expects the offset value in both the x and y direction.
    void ProcessMouseMovement(float xoffset, float yoffset, GLboolean constrainPitch = true)
    {
        xoffset *= MouseSensitivity;
        yoffset *= MouseSensitivity;

        Yaw += xoffset;
        Pitch += yoffset;

        // make sure that when pitch is out of bounds, screen doesn't get flipped
        if (constrainPitch)
        {
            if (Pitch > 89.0f)
                Pitch = 89.0f;
            if (Pitch < -89.0f)
                Pitch = -89.0f;
        }

        // update Front, Right and Up Vectors using the updated Euler angles
        updateCameraVectors();
    }

    // processes input received from a mouse scroll-wheel event. Only requires input on the vertical wheel-axis
    void ProcessMouseScroll(float yoffset)
    {
        Zoom -= (float)yoffset;
        if (Zoom < 1.0f)
            Zoom = 1.0f;
        if (Zoom > 45.0f)
            Zoom = 45.0f;
    }



private:
    // calculates the front vector from the Camera's (updated) Euler Angles
    void updateCameraVectors()
    {
        // calculate the new Front vector
        glm::vec3 front;
        front.x = cos(glm::radians(Yaw)) * cos(glm::radians(Pitch));
        front.y = sin(glm::radians(Pitch));
        front.z = sin(glm::radians(Yaw)) * cos(glm::radians(Pitch));
        Front = glm::normalize(front);
        // also re-calculate the Right and Up vector
        Right = glm::normalize(glm::cross(Front, WorldUp));  // normalize the vectors, because their length gets closer to 0 the more you look up or down which results in slower movement.
        Up = glm::normalize(glm::cross(Right, Front));
    }
};
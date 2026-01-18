#include "Camera.hpp"

Camera::Camera(glm::vec3 position, glm::vec3 up, float yaw, float pitch)
    : Position(position)
    , WorldUp(up)
    , Yaw(yaw)
    , Pitch(pitch)
    , Front(glm::vec3(0.0f, 0.0f, -1.0f))
    , MovementSpeed(20.5f)
    , MouseSensitivity(0.1f) {
    updateCameraVectors();
}

glm::mat4 Camera::getViewMatrix() const {
    glm::vec3 target = Position + Front;
    return glm::lookAt(Position, target, Up);
}

void Camera::processKeyboard(int direction, float deltaTime) {
    float velocity = MovementSpeed * deltaTime;

    if (direction == 0) {
        Position += Front * velocity;
    }
    else if (direction == 1) {
        Position -= Front * velocity;
    }
    else if (direction == 2) {
        Position -= Right * velocity;
    }
    else if (direction == 3) {
        Position += Right * velocity;
    }
}

void Camera::processMouseMovement(float xoffset, float yoffset, bool constrainPitch) {
    xoffset *= MouseSensitivity;
    yoffset *= MouseSensitivity;

    Yaw += xoffset;
    Pitch += yoffset;

    if (constrainPitch) {
        if (Pitch > 89.0f) {
            Pitch = 89.0f;
        }
        if (Pitch < -89.0f) {
            Pitch = -89.0f;
        }
    }

    updateCameraVectors();
}

void Camera::updateCameraVectors() {
    glm::vec3 front;

    float yawRadians = glm::radians(Yaw);
    float pitchRadians = glm::radians(Pitch);

    front.x = cos(yawRadians) * cos(pitchRadians);
    front.y = sin(pitchRadians);
    front.z = sin(yawRadians) * cos(pitchRadians);

    Front = glm::normalize(front);
    Right = glm::normalize(glm::cross(Front, WorldUp));
    Up = glm::normalize(glm::cross(Right, Front));
}

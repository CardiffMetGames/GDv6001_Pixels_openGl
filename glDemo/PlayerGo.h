#pragma once
#include "ExampleGO.h"
#include <glm/glm.hpp>
#include <vector>
#include <string>

class SandSimGO;

class PlayerGO : public ExampleGO {
public:
    PlayerGO();
    ~PlayerGO();

    void Init(Scene* _scene) override;
    void Tick(float _dt) override;
    void PreRender() override;

    glm::vec2 GetPosition2D() const { return glm::vec2(m_pos.x, m_pos.y); }
    void SetFacingLeft(bool left) { m_facingLeft = left; }
    void SetPosition2D(glm::vec2 pos) { m_pos = glm::vec3(pos.x, pos.y, m_pos.z); }


private:
    SandSimGO* m_sim = nullptr;

    GLuint m_texIdle = 0;
    GLuint m_texWalk = 0;
    GLuint m_texAir = 0;

    glm::vec2 m_velocity = glm::vec2(0.0f);
    glm::vec2 m_hitboxSize = glm::vec2(7.0f / 16.0f, 14.0f / 16.0f);

    float m_moveSpeed = 5.5f;
    float m_jumpForce = 9.5f;
    float m_gravity = -24.0f;
    int m_maxStepHeight = 4;

    bool m_isGrounded = false;
    bool m_jumpWasDown = false;
    bool m_facingLeft = false;
    float m_animTimer = 0.0f;

    static constexpr float PixelSize = 1.0f / 16.0f;

    GLuint BuildRobeTexture(const std::vector<std::string>& rows);
    void MoveHorizontal(float deltaX);
    void MoveVertical(float deltaY);
};



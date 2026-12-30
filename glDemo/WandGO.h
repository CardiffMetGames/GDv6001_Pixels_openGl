#pragma once
#include "ExampleGO.h"
#include <glm/glm.hpp>

class PlayerGO;
class Camera;

class WandGO : public ExampleGO {
public:
    WandGO();
    ~WandGO();

    void Init(Scene* _scene) override;
    void Tick(float _dt) override;
    void PreRender() override;

    glm::vec2 GetTipWorldPos() const { return m_tipWorldPos; }
    glm::vec2 GetAimDir() const { return m_aimDir; }

private:
    PlayerGO* m_player = nullptr;
    Camera* m_camera = nullptr;
    GLuint m_wandTex = 0;

    glm::vec2 m_aimDir = glm::vec2(1.0f, 0.0f);
    glm::vec2 m_tipWorldPos = glm::vec2(0.0f);
    bool m_aimingLeft = false;

    GLuint BuildWandTexture();
};


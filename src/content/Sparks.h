#pragma once
#include "game/Entity.h"

// A burst of glowing sparks that lights up everything around it, for bombs and fireworks.
class Sparks : public Entity
{
public:
    struct Kind
    {
        Vec3 color;
        int count;
        float speed, seconds;
        float light; // how bright its surroundings get
    };
    Sparks(Vec3 place, const Kind& kind);

    void update(Game& game, float dt) override;
    void draw(Scene& scene, float blend) const override;

private:
    struct Spark { Vec3 position, before, velocity; };
    std::vector<Spark> sparks;
    Kind kind;
    float timeLeft;
};

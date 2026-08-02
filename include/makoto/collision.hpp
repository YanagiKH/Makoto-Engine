#pragma once

#include "makoto/math.hpp"

#include <cstddef>
#include <cstdint>
#include <span>

namespace makoto {

struct Capsule {
    float radius{0.35F};
    float height{1.80F};
};

struct SweepHit {
    bool hit{false};
    float distance{0.0F};
    Vec3 point{};
    Vec3 normal{kUp};
    std::uint64_t collider_id{0};
};

struct Penetration {
    Vec3 direction{kUp};
    float depth{0.0F};
    std::uint64_t collider_id{0};
};

class CollisionWorld {
  public:
    virtual ~CollisionWorld() = default;

    [[nodiscard]] virtual SweepHit sweep_capsule(const Capsule& capsule, const Vec3& position,
                                                 const Vec3& direction, float distance) const
        noexcept = 0;

    [[nodiscard]] virtual std::size_t
    overlap_capsule(const Capsule& capsule, const Vec3& position,
                    std::span<Penetration> results) const noexcept = 0;
};

} // namespace makoto


#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace makoto {

struct Vec3 {
    float x{0.0F};
    float y{0.0F};
    float z{0.0F};

    [[nodiscard]] constexpr Vec3 operator+(const Vec3& rhs) const noexcept {
        return {x + rhs.x, y + rhs.y, z + rhs.z};
    }

    [[nodiscard]] constexpr Vec3 operator-(const Vec3& rhs) const noexcept {
        return {x - rhs.x, y - rhs.y, z - rhs.z};
    }

    [[nodiscard]] constexpr Vec3 operator-() const noexcept { return {-x, -y, -z}; }

    [[nodiscard]] constexpr Vec3 operator*(float scalar) const noexcept {
        return {x * scalar, y * scalar, z * scalar};
    }

    [[nodiscard]] constexpr Vec3 operator/(float scalar) const noexcept {
        return {x / scalar, y / scalar, z / scalar};
    }

    constexpr Vec3& operator+=(const Vec3& rhs) noexcept {
        x += rhs.x;
        y += rhs.y;
        z += rhs.z;
        return *this;
    }

    constexpr Vec3& operator-=(const Vec3& rhs) noexcept {
        x -= rhs.x;
        y -= rhs.y;
        z -= rhs.z;
        return *this;
    }

    constexpr Vec3& operator*=(float scalar) noexcept {
        x *= scalar;
        y *= scalar;
        z *= scalar;
        return *this;
    }
};

[[nodiscard]] constexpr Vec3 operator*(float scalar, const Vec3& value) noexcept {
    return value * scalar;
}

[[nodiscard]] constexpr float dot(const Vec3& lhs, const Vec3& rhs) noexcept {
    return lhs.x * rhs.x + lhs.y * rhs.y + lhs.z * rhs.z;
}

[[nodiscard]] constexpr Vec3 cross(const Vec3& lhs, const Vec3& rhs) noexcept {
    return {lhs.y * rhs.z - lhs.z * rhs.y, lhs.z * rhs.x - lhs.x * rhs.z,
            lhs.x * rhs.y - lhs.y * rhs.x};
}

[[nodiscard]] constexpr float length_squared(const Vec3& value) noexcept {
    return dot(value, value);
}

[[nodiscard]] inline float length(const Vec3& value) noexcept {
    return std::sqrt(length_squared(value));
}

[[nodiscard]] inline Vec3 normalized_or(const Vec3& value, const Vec3& fallback = {}) noexcept {
    const float magnitude = length(value);
    return magnitude > 1.0e-6F ? value / magnitude : fallback;
}

[[nodiscard]] constexpr Vec3 project_on_plane(const Vec3& value, const Vec3& normal) noexcept {
    return value - normal * dot(value, normal);
}

[[nodiscard]] constexpr float clamp01(float value) noexcept {
    return std::clamp(value, 0.0F, 1.0F);
}

[[nodiscard]] inline float move_towards(float current, float target, float max_delta) noexcept {
    if (std::abs(target - current) <= max_delta) {
        return target;
    }
    return current + std::copysign(max_delta, target - current);
}

[[nodiscard]] inline Vec3 move_towards(const Vec3& current, const Vec3& target,
                                       float max_delta) noexcept {
    const Vec3 delta = target - current;
    const float distance = length(delta);
    if (distance <= max_delta || distance <= 1.0e-6F) {
        return target;
    }
    return current + delta * (max_delta / distance);
}

[[nodiscard]] inline bool is_finite(const Vec3& value) noexcept {
    return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
}

inline constexpr Vec3 kUp{0.0F, 1.0F, 0.0F};
inline constexpr Vec3 kDown{0.0F, -1.0F, 0.0F};

} // namespace makoto


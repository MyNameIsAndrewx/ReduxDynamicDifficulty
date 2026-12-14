#pragma once

#include <array>
#include <algorithm>

namespace rdd247 {

enum class Mode {
    Original,
    Easy,
    Normal,
    Hard,
    Nightmare,
    Impossible
};

constexpr std::array<int, 6> ranks{
    15, 12, 9, 6, 3, 1
};

constexpr std::array<std::array<float, 6>, 5> curves{{
    {{10, 13, 16, 19, 22, 25}},
    {{20, 25, 30, 35, 41, 45}},
    {{30, 38, 46, 54, 63, 70}},
    {{45, 53, 61, 69, 79, 85}},
    {{60, 68, 76, 84, 94, 100}}
}};

inline float intensity(Mode mode, int rank) noexcept {

    const int index = static_cast<int>(mode) - 1;

    if (index < 0 || index >= 5)
        return 0.f;

    rank = std::clamp(rank, 1, 15);

    const auto& curve = curves[index];

    for (int i = 0; i < 5; ++i) {

        if (rank <= ranks[i] &&
            rank >= ranks[i + 1]) {

            const float t =
                float(ranks[i] - rank) /
                float(ranks[i] - ranks[i + 1]);

            return (
                curve[i] +
                (curve[i + 1] - curve[i]) * t
            ) / 100.f;
        }
    }

    return curve.back() / 100.f;
}

}

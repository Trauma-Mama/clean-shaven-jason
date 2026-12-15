#pragma once
struct Pose {
    vise::Vec3 player{}, camera{}, rot{};
    float fov{};
    csj::U32 scenario{};
    bool gameplay{};
};
inline bool nearValue(float a,float b,float eps) noexcept {
    return std::isfinite(a) && std::isfinite(b) && std::abs(a-b)<=eps;
}
inline bool closeVec(vise::Vec3 a, vise::Vec3 b, float eps) noexcept {
    return nearValue(a.x,b.x,eps) && nearValue(a.y,b.y,eps) && nearValue(a.z,b.z,eps);
}
inline bool matches(const Pose& a,const Pose& b) noexcept {
    return b.fov>1.f && b.fov<160.f && a.scenario==b.scenario && a.gameplay==b.gameplay
        && closeVec(a.player,b.player,.082f) && closeVec(a.camera,b.camera,.032f)
        && closeVec(a.rot,b.rot,.041f) && nearValue(a.fov,b.fov,.2f);
}
// Measured on the bathroom mirror in Jason's first home. The menu and
// preview share a close-up. No guesses about other properties are allowed.
inline constexpr Pose calibration() noexcept {
    return {{-2347.3284f,-5533.9854f,7.0015f},
            {-2346.7156f,-5533.9839f,7.6021f},
            {0.f,0.f,1.4711f},37.8493f,0x6C8555B7u,false};
}

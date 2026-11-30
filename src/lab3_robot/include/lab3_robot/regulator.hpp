#pragma once
#include <algorithm>
#include <cmath>
#include <deque>
#include <stdexcept>
#include <vector>

struct Params {
    double kp = 5.0, dt = 0.05, amax = 0.5, target = 0.05;
    double act = 0.0, feedback = 0.0, duration = 12.0;
    bool compensate = false;
};
struct Sample { double t, x, v, measured_x, measured_v, predicted_x, command, applied; };
inline int delay_steps(double delay, double dt) {
    const auto n = std::lround(delay / dt);
    if (delay < 0 || std::abs(delay - n * dt) > 1e-8)
        throw std::invalid_argument("Delays must be nonnegative multiples of T");
    return static_cast<int>(n);
}
inline std::vector<Sample> simulate(const Params& p) {
    if (p.dt <= 0 || p.amax <= 0 || p.kp < 0 || p.duration <= 0)
        throw std::invalid_argument("Invalid controller parameters");
    int na = delay_steps(p.act, p.dt), nf = delay_steps(p.feedback, p.dt);
    std::deque<double> commands(na, 0.0), xs(nf + 1, 0.0), vs(nf + 1, 0.0);
    double x = 0, v = 0;
    std::vector<Sample> samples;
    int steps = static_cast<int>(std::lround(p.duration / p.dt));
    for (int i = 0; i <= steps; ++i) {
        double xm = xs.front(), vm = vs.front();
        double pred = xm + (p.compensate ? vm * (p.act + p.feedback) : 0.0);
        double u = p.kp * (p.target - pred);
        commands.push_back(u);
        double applied = commands.front(); commands.pop_front();
        samples.push_back({i * p.dt, x, v, xm, vm, pred, u, applied});
        // Команда є бажаною швидкістю. Прискорення обмежене симетрично.
        double next_v = v + std::clamp(applied - v, -p.amax * p.dt, p.amax * p.dt);
        x += (v + next_v) * 0.5 * p.dt;
        v = next_v;
        xs.push_back(x); xs.pop_front(); vs.push_back(v); vs.pop_front();
    }
    return samples;
}

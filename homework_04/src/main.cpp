#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>

const long   ticks_per_revolution = 1024;
const double wheel_radius_m       = 0.3;
const double wheelbase_m          = 1.0;
const double distance_per_tick    = 2.0 * M_PI * wheel_radius_m / ticks_per_revolution;

struct EncoderSample {
    long timestamp_ms;
    long fl_ticks;
    long fr_ticks;
    long bl_ticks;
    long br_ticks;
};

struct State {
    double x;
    double y;
    double theta;
};

bool read_sample(std::istream& in, EncoderSample& s) {
    return static_cast<bool>(
        in >> s.timestamp_ms >> s.fl_ticks >> s.fr_ticks >> s.bl_ticks >> s.br_ticks);
}

State step(const State& state, const EncoderSample& prev, const EncoderSample& curr) {
    long d_fl = curr.fl_ticks - prev.fl_ticks;
    long d_fr = curr.fr_ticks - prev.fr_ticks;
    long d_bl = curr.bl_ticks - prev.bl_ticks;
    long d_br = curr.br_ticks - prev.br_ticks;

    double d_left  = (d_fl + d_bl) / 2.0;
    double d_right = (d_fr + d_br) / 2.0;

    double dL = d_left  * distance_per_tick;
    double dR = d_right * distance_per_tick;

    double d      = (dL + dR) / 2.0;
    double dtheta = (dR - dL) / wheelbase_m;

    State next;
    next.x     = state.x + d * std::cos(state.theta + dtheta / 2.0);
    next.y     = state.y + d * std::sin(state.theta + dtheta / 2.0);
    next.theta = state.theta + dtheta;
    return next;
}

void write_state(std::ostream& out, long timestamp_ms, const State& state) {
    out << timestamp_ms << ' ' << state.x << ' ' << state.y << ' ' << state.theta << '\n';
}

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "usage: ugv_odometry <input_path>\n";
        return 1;
    }

    std::ifstream in(argv[1]);
    if (!in) {
        std::cerr << "error: cannot open input file: " << argv[1] << '\n';
        return 1;
    }

    std::cout << std::fixed << std::setprecision(6);

    State state{0.0, 0.0, 0.0};
    EncoderSample prev;
    EncoderSample curr;

    if (!read_sample(in, prev)) {
        return 0;
    }

    while (read_sample(in, curr)) {
        state = step(state, prev, curr);
        write_state(std::cout, curr.timestamp_ms, state);
        prev = curr;
    }

    return 0;
}

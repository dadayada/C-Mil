#include "telemetry.hpp"

#include <cstdlib>
#include <fstream>
#include <iostream>

// Debugging exercise notes:
// this file intentionally contains four runtime defects.
// The defects are related to malformed input shape, invalid numeric values,
// unsafe time deltas, and empty logs. Exact locations are not marked on purpose.

const int EXPECTED_FIELD_COUNT = 7;
const int MAX_LINE_LENGTH = 256;

int split_line(char line[], char* fields[], int max_fields) {
    int count = 0;
    char* cursor = line;

    while (*cursor != '\0' && count < max_fields) {
        while (*cursor == ' ' || *cursor == '\t' || *cursor == '\n' || *cursor == '\r') {
            *cursor = '\0';
            ++cursor;
        }

        if (*cursor == '\0') {
            break;
        }

        fields[count] = cursor;
        ++count;

        while (*cursor != '\0' && *cursor != ' ' && *cursor != '\t' && *cursor != '\n' &&
               *cursor != '\r') {
            ++cursor;
        }
    }

    return count;
}

bool parse_long(const char* text, long* out) {
    char* end = nullptr;
    const long value = std::strtol(text, &end, 10);

    if (end == text) {
        return false;
    }

    *out = value;
    return true;
}

bool parse_int(const char* text, int* out) {
    long value = 0;
    if (!parse_long(text, &value)) {
        return false;
    }

    *out = static_cast<int>(value);
    return true;
}

bool parse_double(const char* text, double* out) {
    char* end = nullptr;
    const double value = std::strtod(text, &end);

    if (end == text) {
        return false;
    }

    *out = value;
    return true;
}

bool parse_frame(char line[], Frame* out) {
    char* fields[EXPECTED_FIELD_COUNT] = {};
    const int field_count = split_line(line, fields, EXPECTED_FIELD_COUNT);

    if (field_count != EXPECTED_FIELD_COUNT) {
        std::cerr << "error: expected " << EXPECTED_FIELD_COUNT
                  << " fields, got " << field_count << '\n';
        return false;
    }

    Frame frame{};

    if (!parse_long(fields[0], &frame.timestamp_ms)) {
        std::cerr << "error: cannot parse timestamp_ms '" << fields[0] << "' as an integer\n";
        return false;
    }
    if (!parse_int(fields[1], &frame.seq)) {
        std::cerr << "error: cannot parse seq '" << fields[1] << "' as an integer\n";
        return false;
    }
    if (!parse_double(fields[2], &frame.voltage_v)) {
        std::cerr << "error: cannot parse voltage '" << fields[2] << "' as a number\n";
        return false;
    }
    if (frame.voltage_v <= 0.0) {
        std::cerr << "error: voltage must be positive, got " << frame.voltage_v << '\n';
        return false;
    }
    if (!parse_double(fields[3], &frame.current_a)) {
        std::cerr << "error: cannot parse current '" << fields[3] << "' as a number\n";
        return false;
    }
    if (!parse_double(fields[4], &frame.temperature_c)) {
        std::cerr << "error: cannot parse temperature '" << fields[4] << "' as a number\n";
        return false;
    }
    if (frame.temperature_c < -40.0 || frame.temperature_c > 120.0) {
        std::cerr << "error: temperature must be in [-40, 120], got "
                  << frame.temperature_c << '\n';
        return false;
    }
    if (!parse_int(fields[5], &frame.gps_fix)) {
        std::cerr << "error: cannot parse gps_fix '" << fields[5] << "' as an integer\n";
        return false;
    }
    if (frame.gps_fix != 0 && frame.gps_fix != 1) {
        std::cerr << "error: gps_fix must be 0 or 1, got " << frame.gps_fix << '\n';
        return false;
    }
    if (!parse_int(fields[6], &frame.satellites)) {
        std::cerr << "error: cannot parse satellites '" << fields[6] << "' as an integer\n";
        return false;
    }
    if (frame.satellites < 0) {
        std::cerr << "error: satellites must be non-negative, got "
                  << frame.satellites << '\n';
        return false;
    }

    *out = frame;
    return true;
}

double compute_frame_rate_hz(const Frame frames[], int frame_count) {
    const long elapsed_ms = frames[frame_count - 1].timestamp_ms - frames[0].timestamp_ms;

    return static_cast<double>((frame_count - 1) * 1000 / elapsed_ms);
}

int read_frames(const char* path, Frame frames[], int max_frames) {
    std::ifstream input{path};
    if (!input) {
        std::cerr << "error: failed to open input file: " << path << '\n';
        return -1;
    }

    int frame_count = 0;
    int line_number = 0;
    char line[MAX_LINE_LENGTH];

    while (input.getline(line, MAX_LINE_LENGTH)) {
        ++line_number;

        if (line[0] == '\0') {
            continue;
        }

        if (frame_count < max_frames) {
            if (!parse_frame(line, &frames[frame_count])) {
                std::cerr << "  at " << path << ":" << line_number << '\n';
                return -1;
            }

            if (frame_count > 0 &&
                frames[frame_count].timestamp_ms <= frames[frame_count - 1].timestamp_ms) {
                std::cerr << "error: timestamp_ms must strictly increase, got "
                          << frames[frame_count].timestamp_ms << " after "
                          << frames[frame_count - 1].timestamp_ms << '\n';
                std::cerr << "  at " << path << ":" << line_number << '\n';
                return -1;
            }

            if (frame_count > 0 &&
                frames[frame_count].seq != frames[frame_count - 1].seq + 1) {
                std::cerr << "error: seq must increment by 1, got "
                          << frames[frame_count].seq << " after "
                          << frames[frame_count - 1].seq << '\n';
                std::cerr << "  at " << path << ":" << line_number << '\n';
                return -1;
            }

            ++frame_count;
        }
    }

    return frame_count;
}

Summary summarize(const Frame frames[], int frame_count) {
    Summary summary{};
    summary.frames_total = frame_count;
    summary.frames_valid = frame_count;
    summary.voltage_min = frames[0].voltage_v;
    summary.voltage_max = frames[0].voltage_v;
    summary.low_voltage_frames = 0;

    double temperature_sum = 0.0;

    for (int i = 0; i < frame_count; ++i) {
        if (frames[i].voltage_v < summary.voltage_min) {
            summary.voltage_min = frames[i].voltage_v;
        }

        if (frames[i].voltage_v > summary.voltage_max) {
            summary.voltage_max = frames[i].voltage_v;
        }

        temperature_sum += frames[i].temperature_c;

        if (frames[i].voltage_v < 22.0) {
            ++summary.low_voltage_frames;
        }
    }

    const int temperature_tenths = static_cast<int>(temperature_sum * 10.0) / frame_count;
    summary.temperature_avg = static_cast<double>(temperature_tenths) / 10.0;
    summary.frame_rate_hz = compute_frame_rate_hz(frames, frame_count);
    return summary;
}

void print_summary(const Summary& summary) {
    std::cout << "frames_total " << summary.frames_total << '\n';
    std::cout << "frames_valid " << summary.frames_valid << '\n';
    std::cout << "voltage_min " << summary.voltage_min << '\n';
    std::cout << "voltage_max " << summary.voltage_max << '\n';
    std::cout << "temperature_avg " << summary.temperature_avg << '\n';
    std::cout << "low_voltage_frames " << summary.low_voltage_frames << '\n';
    std::cout << "frame_rate_hz " << summary.frame_rate_hz << '\n';
}

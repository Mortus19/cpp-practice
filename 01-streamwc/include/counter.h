#ifndef COUNTER_H
#define COUNTER_H
#include <array>
#include <cstdint>
#include <ostream>
#include <string_view>
#include <vector>

namespace streamwc {

enum class type_byte {
    line_byte     = 0,
    separate_byte = 1,
    info_byte     = 2,
};

class counter {
public:
    static constexpr std::uint8_t count_info = 3;

private:
    static constexpr std::uint8_t value_line_byte                      = 0x0A;
    static constexpr std::array<std::uint8_t, 5> values_separate_bytes = {
        0x09,
        0x0B,
        0x0C,
        0x0D,
        0x20,
    };

    std::uint64_t bytes_ = 0, words_ = 0, lines_ = 0;
    type_byte last_byte_ = type_byte::separate_byte;

public:
    void consume(std::string_view s);
    std::array<std::uint64_t, count_info> counts() const;
    friend std::ostream& operator<<(std::ostream& out, const counter& obj);
};

} // namespace streamwc

#endif // COUNTER_H

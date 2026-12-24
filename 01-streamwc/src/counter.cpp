#include "counter.h"

#include <algorithm>
namespace streamwc {

void counter::consume(std::string_view s) {
    for (std::uint8_t c : s) {
        type_byte current_byte = type_byte::info_byte;
        if (c == value_line_byte) {
            current_byte = type_byte::line_byte;
        }
        if (std::ranges::find(values_separate_bytes.begin(), values_separate_bytes.end(), c) !=
            values_separate_bytes.end()) {
            current_byte = type_byte::separate_byte;
        }
        switch (current_byte) {
        case type_byte::separate_byte:
            {
                break;
            }
        case type_byte::line_byte:
            {
                lines_++;
                break;
            }
        case type_byte::info_byte:
            {
                if (last_byte_ != type_byte::info_byte) {
                    words_++;
                }
            }
        }
        last_byte_ = current_byte;
        bytes_++;
    }
}

std::array<std::uint64_t, counter::count_info> counter::counts() const {
    return {lines_, words_, bytes_};
}

std::ostream& operator<<(std::ostream& out, const counter& obj) {
    out << obj.lines_ << " " << obj.words_ << " " << obj.bytes_ << '\n';
    return out;
}

} // namespace streamwc

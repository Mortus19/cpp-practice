#include "reader.h"

namespace streamwc {

reader::reader(int argc, char** argv) {
    bool was_file         = false;
    bool was_dash         = false;
    bool correct_argument = true;
    auto process_bool     = [&](bool& v) {
        if (v) {
            correct_argument = false;
        } else {
            v = true;
        }
    };

    for (int i = 1; i < argc; i++) {
        std::string_view arg = argv[i];
        if (arg.empty()) {
            correct_argument = false;
        } else if (arg == "-") {
            process_bool(was_dash);
        } else if (arg.size() == 2u && arg[0] == '-') {
            if (arg == "-l") {
                process_bool(line_);
            } else if (arg == "-c") {
                process_bool(bytes_);
            } else if (arg == "-w") {
                process_bool(words_);
            } else {
                correct_argument = false;
            }
            if (was_file || was_dash) {
                correct_argument = false;
            }
        } else {
            if (arg[0] == '-') {
                correct_argument = false;
            } else {
                process_bool(was_file);
                file_path_ = arg;
            }
        }
    }
    if (was_file && was_dash) {
        correct_argument = false;
    }
    if (!correct_argument) {
        throw std::invalid_argument("invalid argument:");
    }

    process();
}

void reader::process() {
    counter& counter                        = counter_;
    constexpr std::uint64_t max_buffer_size = 4096;
    char buffer[max_buffer_size];
    std::istream* in = &std::cin;
    std::ifstream file;
    if (!file_path_.empty()) {
        file.open(file_path_, std::ios::binary);
        if (!file) {
            throw std::runtime_error("can't open input file");
        }
        in = &file;
    }
    while (true) {
        in->read(buffer, max_buffer_size);
        if (in->bad() || (in->fail() && !in->eof())) {
            throw std::runtime_error("Can't read input");
        }
        const std::uint64_t size = in->gcount();
        if (size == 0) {
            break;
        }
        const std::string_view data(buffer, size);
        counter.consume(data);
    }
}

std::ostream& operator<<(std::ostream& out, const reader& rdr) {
    if (!rdr.line_ && !rdr.bytes_ && !rdr.words_) {
        out << rdr.counter_;
    } else {
        bool printed_any                                     = false;
        std::array<std::uint64_t, counter::count_info> value = rdr.counter_.counts();
        if (rdr.line_) {
            out << value[0];
            printed_any = true;
        }
        if (rdr.words_) {
            if (printed_any) {
                out << ' ';
            }
            out << value[1];
            printed_any = true;
        }
        if (rdr.bytes_) {
            if (printed_any) {
                out << ' ';
            }
            out << value[2];
        }
        out << '\n';
    }
    return out;
}

} // namespace streamwc

#ifndef READER_H
#define READER_H

#include "counter.h"

#include <fstream>
#include <iostream>
#include <string>

namespace streamwc {

class reader {
    bool line_ = false, bytes_ = false, words_ = false;
    std::string file_path_ = "";
    counter counter_;

public:
    reader(int argc, char** argv);
    friend std::ostream& operator<<(std::ostream& out, const reader& rdr);

private:
    void process();
};

} // namespace streamwc

#endif // READER_H

#pragma once
#include <filesystem>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace rl {

// Minimal CSV writer for experiment results (one row per step or per episode).
// Analysis happens in Python with pandas.read_csv, so this only writes.
class CsvLogger {
public:
    CsvLogger(const std::filesystem::path& path, const std::vector<std::string>& header)
        : columns_{header.size()} {
        if (path.has_parent_path()) std::filesystem::create_directories(path.parent_path());
        out_.open(path);
        if (!out_) throw std::runtime_error("CsvLogger: cannot open " + path.string());
        out_.precision(std::numeric_limits<double>::max_digits10);  // doubles round-trip exactly
        for (std::size_t i = 0; i < header.size(); ++i) out_ << (i ? "," : "") << header[i];
        out_ << '\n';
    }

    template <typename... Ts>
    void row(const Ts&... values) {
        if (sizeof...(Ts) != columns_) throw std::invalid_argument("CsvLogger: wrong number of columns");
        std::size_t i = 0;
        ((out_ << (i++ ? "," : "") << values), ...);
        out_ << '\n';
    }

private:
    std::size_t columns_;
    std::ofstream out_;
};

}  // namespace rl

#include <filesystem>
#include <fstream>
#include <iostream>
#include <variant>
#include <vector>
#include <seqan3/alphabet/nucleotide/dna5.hpp>
#include <seqan3/io/sequence_file/all.hpp>
#include <seqan3/search/fm_index/all.hpp>
#include <cereal/archives/binary.hpp>
#include <sharg/parser.hpp>
#include <spdlog/spdlog.h>
#include "indexed_data.hpp"

using namespace seqan3::literals;
using index_type = seqan3::bi_fm_index<seqan3::dna5, seqan3::text_layout::collection>;

struct program_options {
    bool unidirectional_index{false};
    std::filesystem::path output_file{std::filesystem::current_path() / "index"};
    std::vector<std::filesystem::path> sequence_files{};
};

int main(int argc, char ** argv) {
    spdlog::set_level(spdlog::level::info);
    spdlog::set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%^%l%$] [thread %t] %v");
    spdlog::info("Starting \033[35moutsiders::build_index\033[m");
    sharg::parser parser{"BuildIndex", argc, argv, sharg::update_notifications::off};
    parser.info.short_description = "Builds an FM index from one or more target files";
    parser.info.version = "1.0.0";

    program_options options;

    parser.add_option(options.output_file,
            sharg::config{
            .short_id = 'o',
            .long_id = "output",
            .description = "Output file for the index",
        });

    parser.add_positional_option(options.sequence_files,
        sharg::config{
            .description = "Target files to build the index from"
        });

    try {
        parser.parse();
    }

    catch (sharg::parser_error const & exit) {
        spdlog::error("Parse error: {}", exit.what());
        return -1;
    }

    if (std::filesystem::exists(options.output_file)) {
        spdlog::error("Output file already exists: {}", options.output_file.string());
        return -1;
    }

    // Declare a vector to hold the sequences
    std::vector<seqan3::dna5_vector> sequences;
    std::vector<std::string> labels;

    spdlog::info("Reading sequence files");
    for (const auto& file : options.sequence_files) {
        if (std::filesystem::exists(file)) {
            seqan3::sequence_file_input handle{file};
            for (auto & record : handle) {
                sequences.push_back(record.sequence());
                labels.push_back("ref=" + file.stem().string() + "_seq=" + record.id());
            }
        } else {
            spdlog::error("Input sequence file does not exist: {}", file.string());
        }
    }

    spdlog::info("Building index");
    IndexedData data;
    data.fm_index = seqan3::bi_fm_index{sequences};
    data.labels = labels;

    spdlog::info("Serialising index to {}", options.output_file.string());
    std::ofstream os{options.output_file, std::ios::binary};
    cereal::BinaryOutputArchive oarchive{os};
    oarchive(data);
    
    spdlog::info("Done!");
    return 0;
}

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
#include "indexed_data.hpp"

using namespace seqan3::literals;
using index_type = seqan3::bi_fm_index<seqan3::dna5, seqan3::text_layout::collection>;

struct program_options {
    bool unidirectional_index{false};
    std::filesystem::path output_file{std::filesystem::current_path() / "index"};
    std::vector<std::filesystem::path> sequence_files{};
};

int main(int argc, char ** argv) {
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
        std::cerr << "Parse error: " << exit.what() << std::endl;
        return -1;
    }

    if (std::filesystem::exists(options.output_file)) {
        std::cerr << "Output file already exists: " << options.output_file << std::endl;
        return -1;
    }

    // Declare a vector to hold the sequences
    std::vector<seqan3::dna5_vector> sequences;
    std::vector<std::string> labels;

    for (const auto& file : options.sequence_files) {
        if (std::filesystem::exists(file)) {
            seqan3::sequence_file_input handle{file};
            for (auto & record : handle) {
                sequences.push_back(record.sequence());
                labels.push_back("ref=" + file.stem().string() + "_seq=" + record.id());
            }
        } else {
            std::cerr << "File does not exist: " << file << std::endl;
        }
    }

    IndexedData data;
    data.fm_index = seqan3::bi_fm_index{sequences};
    data.labels = labels;

    std::ofstream os{options.output_file, std::ios::binary};
    cereal::BinaryOutputArchive oarchive{os};
    oarchive(data);
    
    return 0;
}

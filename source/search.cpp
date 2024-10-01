#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>
#include <seqan3/alphabet/nucleotide/dna5.hpp>
#include <seqan3/core/debug_stream.hpp>
#include <seqan3/io/sequence_file/all.hpp>
#include <seqan3/search/fm_index/all.hpp>
#include <seqan3/search/search.hpp>
#include <cereal/archives/binary.hpp>
#include <sharg/parser.hpp>
#include "indexed_data.hpp"

using namespace seqan3::literals;
using index_type = seqan3::bi_fm_index<seqan3::dna5, seqan3::text_layout::collection>;

struct program_options {
    std::filesystem::path index_file{};
    std::filesystem::path query_file{};
};

class cli_argument_error : public std::exception {
    std::string message;
public:
    cli_argument_error(std::string const & message) : message{message} {}
    char const * what() const noexcept override {
        return message.c_str();
    }
};

void parse_cli(int argc, char ** argv, program_options& options) {
    sharg::parser parser{"SearchIndex", argc, argv, sharg::update_notifications::off};
    parser.info.short_description = "Searches an FM index with sequences from a query file";
    parser.info.version = "1.0.0";

    parser.add_option(options.index_file,
            sharg::config{
            .short_id = 'i',
            .long_id = "index",
            .description = "Index file to search (required)",
            .required = true,
        });

    parser.add_option(options.query_file,
            sharg::config{
            .short_id = 'q',
            .long_id = "query",
            .description = "Query file containing sequences to search against the index (required)",
            .required = true,
        });
    parser.parse();

    if (!std::filesystem::exists(options.index_file)) {
        throw cli_argument_error("Index file does not exist: " + options.index_file.string());
    }

    if (!std::filesystem::exists(options.query_file)) {
        throw cli_argument_error("Query file does not exist: " + options.query_file.string());
    }
}

int main(int argc, char ** argv) {
    program_options options;
    try {
        parse_cli(argc, argv, options);
    }
    catch (sharg::parser_error const & exit) {
        std::cerr << "Parse error: " << exit.what() << std::endl;
        return -1;
    }
    catch (cli_argument_error const & exit) {
        std::cerr << "Argument error: " << exit.what() << std::endl;
        return -1;
    }
    
    // Load the index
    IndexedData index;
    try {
        std::ifstream is{options.index_file, std::ios::binary};
        cereal::BinaryInputArchive iarchive{is};
        iarchive(index);
    }
    catch (std::exception const & e) {
        std::cerr << "Error loading index: " << e.what() << std::endl;
        return -1;
    }

    std::cout << "Loaded index with " << index.labels.size() << " sequences\n";

    // Load each query sequence and search the index
    std::ifstream query_file{options.query_file};
    using namespace seqan3::search_cfg;
    auto const search_config = max_error_total{seqan3::search_cfg::error_count{1}} |
        max_error_substitution{seqan3::search_cfg::error_count{1}};
    for (std::string line; std::getline(query_file, line);) {
        auto query_sequence = line |
            seqan3::views::char_to<seqan3::dna5>;
        seqan3::debug_stream << "Searching for " << query_sequence << "\n";
        auto results = seqan3::search(query_sequence, index.fm_index, search_config);
        bool no_hits = true; // Can't know if the range is empty until iterating over it
        for (auto const & result : results) {
            if (no_hits) { no_hits = false; }
            auto hit_index = result.reference_id();
            seqan3::debug_stream << "Found in " << index.labels[hit_index]
                << " at position " << result.reference_begin_position() << "\n";
            break;
        }
        if (no_hits) {
            seqan3::debug_stream << "No hits found\n";
        }
    }
}

#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>
#include <seqan3/alignment/configuration/all.hpp>
#include <seqan3/alignment/pairwise/align_pairwise.hpp>
#include <seqan3/alphabet/nucleotide/dna5.hpp>
#include <seqan3/alphabet/views/complement.hpp>
#include <seqan3/core/debug_stream.hpp>
#include <seqan3/io/sequence_file/all.hpp>
#include <seqan3/search/fm_index/all.hpp>
#include <seqan3/search/search.hpp>
#include <cereal/archives/binary.hpp>
#include <sharg/parser.hpp>
#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include "indexed_data.hpp"

using namespace seqan3::literals;
using namespace seqan3::search_cfg;
using index_type = seqan3::bi_fm_index<seqan3::dna5, seqan3::text_layout::collection>;

struct program_options {
    std::filesystem::path index_file{};
    std::filesystem::path query_file{};
    uint8_t max_total_errors{0};
    uint8_t max_substitutions{0};
    uint8_t max_insertions{0};
    uint8_t max_deletions{0};
    bool reverse_complement{false};
};

template<typename ResultT>
struct AnnotatedHit {
    ResultT result;
    char orientation;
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

    parser.add_flag(options.reverse_complement,
            sharg::config{
            .short_id = 'r',
            .long_id = "reverse_complement",
            .description = "Also search the reverse complement of the query sequences",
        });

    parser.add_option(options.max_total_errors,
            sharg::config{
            .short_id = 't',
            .long_id = "max_total_errors",
            .description = "Max number of errors allowed in a hit",
        });

    parser.add_option(options.max_substitutions,
            sharg::config{
            .short_id = 's',
            .long_id = "max_substitutions",
            .description = "Max number of substitutions allowed in a hit",
        });

    parser.add_option(options.max_insertions,
            sharg::config{
            .short_id = 'n',
            .long_id = "max_insertions",
            .description = "Max number of insertions allowed in a hit",
        });

    parser.add_option(options.max_deletions,
            sharg::config{
            .short_id = 'd',
            .long_id = "max_deletions",
            .description = "Max number of deletions allowed in a hit",
        });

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
    auto logger = spdlog::stderr_color_mt("console");
    spdlog::set_default_logger(logger);
    spdlog::set_pattern("[%Y-%m-%d %H:%M:%S] [%^%l%$] %v");
    spdlog::info("Starting \033[1;32mOutsider Search\033[0m");

    program_options options;
    try {
        parse_cli(argc, argv, options);
    }
    catch (sharg::parser_error const & exit) {
        spdlog::error("Parse error: ", exit.what());
        return -1;
    }
    catch (cli_argument_error const & exit) {
        spdlog::error("Argument error: ", exit.what());
        return -1;
    }

    // Load the index
    IndexedData index;
    spdlog::info("Loading index from {}", options.index_file.string());
    try {
        std::ifstream is{options.index_file, std::ios::binary};
        cereal::BinaryInputArchive iarchive{is};
        iarchive(index);
    }
    catch (std::exception const & e) {
        spdlog::error("Error loading index: ", e.what());
        return -1;
    }

    spdlog::info("Loaded index with {} sequences", index.labels.size());

    // Configure the search strategy
    using seqan3::search_cfg::error_count;
    using seqan3::search_cfg::hit_all_best;
    auto const search_config =
        max_error_total{error_count{options.max_total_errors}} |
        max_error_substitution{error_count{options.max_substitutions}} |
        max_error_insertion{error_count{options.max_insertions}} |
        max_error_deletion{error_count{options.max_deletions}} |
        hit_all_best{};

    // Write the header line
    std::cout << "QuerySequence\tOrientation\tReference\tStart\tEnd\n";

    spdlog::info("Searching from query file {}", options.query_file.string());
    // Load each query sequence and search the index
    std::ifstream query_file{options.query_file};
    for (std::string line; std::getline(query_file, line);) {
        auto query_sequence = line |
            seqan3::views::char_to<seqan3::dna5>;

        auto results = seqan3::search(query_sequence, index.fm_index, search_config);

        using result_type = std::remove_reference_t<decltype(*results.begin())>;
        std::vector<AnnotatedHit<result_type>> search_hits;
        for (auto &&res : results) {
            search_hits.push_back({std::move(res), 'F'});
        }

        if (options.reverse_complement) {
            auto rev_comp_sequence = query_sequence | std::views::reverse | seqan3::views::complement;
            auto rev_comp_results = seqan3::search(rev_comp_sequence, index.fm_index, search_config);
            for (auto &&res : rev_comp_results) {
                search_hits.push_back({std::move(res), 'R'});
            }
        }

        std::sort(search_hits.begin(), search_hits.end(),
            [](AnnotatedHit<result_type> const & a, AnnotatedHit<result_type> const & b) {
                if (a.result.reference_id() != b.result.reference_id()) {
                    return a.result.reference_id() < b.result.reference_id();
                }
                return a.result.reference_begin_position() < b.result.reference_begin_position();
            });

        for (auto const & hit : search_hits) {
            auto const & result = hit.result;
            auto hit_index = result.reference_id();
            auto hit_label = index.labels[hit_index];
            auto hit_start = result.reference_begin_position() + 1; // 1-based
            auto hit_end = hit_start + query_sequence.size() - 1;

            // hit_label is of the format "ref=..._seq=..."
            // We extract the sequence part for display, and only up to the first space
            auto pos = hit_label.find("_seq=");
            if (pos != std::string::npos) {
                hit_label = hit_label.substr(pos + 5);
                pos = hit_label.find(" ");
                if (pos != std::string::npos) {
                    hit_label = hit_label.substr(0, pos);
                }
            }

            for (char c : query_sequence | seqan3::views::to_char) {
                std::cout << c;
            }

            std::cout << '\t' <<
                hit.orientation << '\t' <<
                hit_label << '\t' <<
                hit_start << '\t' <<
                hit_end << std::endl;
        }
    }
}

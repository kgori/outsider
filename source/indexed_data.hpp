#pragma once
#include <seqan3/search/fm_index/fm_index.hpp>
#include <cereal/archives/binary.hpp>
#include <cereal/types/vector.hpp>
#include <cereal/types/string.hpp>

struct IndexedData {
    seqan3::bi_fm_index<seqan3::dna5, seqan3::text_layout::collection> fm_index;
    std::vector<std::string> labels;

    // Define serialisation for this struct
    template <typename Archive>
    void serialize(Archive & archive) {
        archive(fm_index, labels);
    }
};

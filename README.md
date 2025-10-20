Outsider
========

Two tools - an indexer and a searcher - used to search for short queries in
a fasta file. I don't remember why I called it "outsider".

## Indexing

Build an FM index from a fasta file:

    outsider_index -o <output index file> input.fasta
    
    POSITIONAL ARGUMENTS
        ARGUMENT-1 (List of std::filesystem::path)
            Target files to build the index from Default: []

    OPTIONS
        -o, --output (std::filesystem::path)
            Output file for the index Default: "/nfs/dog_n_devil/kevin/code/c++/outsider/index"
    
## Searching

Search for a set of one or more query sequences from a plain text file. Each
line should contain a single query sequence. Results are writted to stdout.

    outsider_search -i <index file> -q <query file>
    
    OPTIONS
        -r, --reverse_complement
            Also search the reverse complement of the query sequences
        -t, --max_total_errors (unsigned 8 bit integer)
            Max number of errors allowed in a hit Default: 0
        -s, --max_substitutions (unsigned 8 bit integer)
            Max number of substitutions allowed in a hit Default: 0
        -n, --max_insertions (unsigned 8 bit integer)
            Max number of insertions allowed in a hit Default: 0
        -d, --max_deletions (unsigned 8 bit integer)
            Max number of deletions allowed in a hit Default: 0
        -i, --index (std::filesystem::path)
            Index file to search (required)
        -q, --query (std::filesystem::path)
            Query file containing sequences to search against the index (required)

## Building and installing

First clone the repository and pull all submodules. Then run cmake to build the programs.
Optionally, you can install the programs using cmake.

    git clone --recurse-submodules https://github.com/kgori/outsider.git
    cd outsider
    
    cmake \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_CXX_FLAGS="-Wno-interference-size" \
        -DCMAKE_INSTALL_PREFIX=$HOME/.local \
        -B build/ \
        -S source/ && \
    cmake --build build/ -- -j4

    cmake --install build/ --prefix <somewhere in your path>

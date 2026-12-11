# 🔍 Indexra

### High-Performance Search Engine Core Built from Scratch in C++23

[![C++23](https://img.shields.io/badge/C%2B%2B-23-blue.svg?style=flat&logo=c%2B%2B)](https://en.cppreference.com/w/cpp/23)
[![CMake](https://img.shields.io/badge/Build-CMake%203.10%2B-064F8C.svg?style=flat&logo=cmake)](https://cmake.org/)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)
[![Standard](https://img.shields.io/badge/Architecture-Modular-success.svg)](#-system-architecture)

**Indexra** is a C++23 search engine core with stemmed lexical search, ONNX-based semantic search, reciprocal rank fusion (RRF), and trie autocomplete. Its interactive CLI searches a built-in corpus of 15 documents. Semantic search uses a local Python helper and the pretrained all-MiniLM-L6-v2 model.

---

## 📑 Table of Contents

- [System Architecture](#-system-architecture)
- [System Lifecycle & Data Flow](#-system-lifecycle--data-flow)
- [How It Works: Component Deep-Dive](#-how-it-works-component-deep-dive)
  - [1. Tokenization & Normalization](#1-tokenization--normalization)
  - [1.1. Stemming](#11-stemming)
  - [2. Inverted Index Construction](#2-inverted-index-construction)
  - [3. Boolean Query Processor](#3-boolean-query-processor)
  - [4. TF-IDF Ranking Engine & Top-K Selection](#4-tf-idf-ranking-engine--top-k-selection)
  - [5. Trie Autocomplete](#5-trie-autocomplete)
  - [6. Semantic Search](#6-semantic-search)
  - [7. Hybrid Search with RRF](#7-hybrid-search-with-rrf)
- [Algorithmic Complexity](#-algorithmic-complexity)
- [Project Structure](#-project-structure)
- [CLI Walkthrough & Sample Output](#-cli-walkthrough--sample-output)
- [Build & Run](#-build--run)
- [Future Enhancements](#-future-enhancements)

---

## 🏗 System Architecture

Indexra is organized around decoupled modules where each component fulfills a distinct responsibility within the Information Retrieval (IR) pipeline.

```mermaid
flowchart TB
    subgraph ClientLayer["🖥️ Presentation & Interface Layer"]
        CLI["CLI Driver & REPL<br/><code>src/main.cpp</code>"]
    end

    subgraph PreprocessingLayer["🔤 Lexical Analysis Layer"]
        TOK["Tokenizer<br/><code>src/tokenizer.cpp</code><br/><i>Normalization, Filtering, Case-folding</i>"]
    end

    subgraph StorageLayer["🗄️ Indexing & Storage Layer"]
        INV["Inverted Index<br/><code>src/inverted_index.cpp</code><br/><code>std::unordered_map&lt;string, std::unordered_map&lt;int, int&gt;&gt;</code>"]
        TRIE["Prefix Trie<br/><code>src/trie.cpp</code><br/><i>Fast Prefix Tree & DFS Exploration</i>"]
    end

    subgraph RetrievalLayer["⚡ Retrieval & Relevance Engine"]
        QP["Query Processor<br/><code>src/query_processor.cpp</code><br/><i>Boolean AND / OR Postings Evaluator</i>"]
        RE["Ranking Engine<br/><code>src/ranking_engine.cpp</code><br/><i>TF-IDF Scoring & Min-Heap Top-K Selection</i>"]
    end

    STEM["Porter-family stemmer"]
    EMB["Python helper: tokenizer + ONNX Runtime<br/>all-MiniLM-L6-v2"]
    VEC["Semantic index: normalized vectors<br/>and cosine similarity"]
    RRF["Reciprocal Rank Fusion"]

    %% Ingestion Connections
    CLI -->|"1. Raw Corpus Documents"| TOK
    TOK -->|"Stemmed document tokens"| STEM --> INV
    TOK -->|"Unstemmed surface tokens"| TRIE

    %% Query Connections
    CLI -->|"Autocomplete Request (/auto &lt;prefix&gt;)"| TRIE
    TRIE -->|"Word Suggestions"| CLI

    CLI -->|"Search Query String"| TOK
    TOK -->|"Stemmed query tokens"| STEM
    INV -->|"Per-Token Postings Lists"| QP
    QP -->|"Blended & Boosted Postings"| RE
    RE -->|"Ranked Top-K Search Results"| CLI
    CLI -->|"Raw document or query text"| EMB --> VEC
    VEC -->|"Semantic results"| CLI
    RE -->|"Lexical candidates"| RRF
    VEC -->|"Semantic candidates"| RRF
    RRF -->|"Hybrid results"| CLI

    classDef client fill:#e1f5fe,stroke:#0288d1,stroke-width:2px;
    classDef preprocess fill:#fff3e0,stroke:#f57c00,stroke-width:2px;
    classDef storage fill:#e8f5e9,stroke:#388e3c,stroke-width:2px;
    classDef retrieval fill:#ede7f6,stroke:#512da8,stroke-width:2px;

    class CLI client;
    class TOK preprocess;
    class INV,TRIE storage;
    class QP,RE retrieval;
```

---

## 🔄 System Lifecycle & Data Flow

Indexra operates in two discrete phases: **Ingestion & Indexing Time** and **Query & Retrieval Time**.

```mermaid
sequenceDiagram
    autonumber
    actor User as User / Terminal
    participant CLI as CLI Driver (main.cpp)
    participant Tok as Tokenizer
    participant Index as Inverted Index
    participant Trie as Trie
    participant QP as Query Processor
    participant Rank as Ranking Engine
    participant Helper as ONNX helper
    participant Vec as Semantic index

    Note over User, Trie: Phase 1: Corpus Ingestion & Bootstrapping
    CLI->>Tok: tokenize(document_text, stemming disabled)
    Tok-->>CLI: surface tokens
    CLI->>Trie: insert surface tokens
    CLI->>Tok: tokenize(document_text, stemming enabled)
    Tok-->>CLI: stemmed tokens
    CLI->>Index: addDocument(docId, stemmed tokens)
    Note right of Index: Maps word -> {docId: freq}
    CLI->>Helper: embed raw documents as a batch
    Helper-->>CLI: 384-dimensional vectors
    CLI->>Vec: normalize and store document vectors

    Note over User, Rank: Phase 2: Interactive Query Processing
    User->>CLI: query ("data structures")
    CLI->>Tok: tokenize and stem query
    Tok-->>CLI: stemmed query tokens
    loop For each token
        CLI->>Index: search(token)
        Index-->>CLI: postings {docId: term_freq}
    end
    CLI->>QP: processAndQuery(postingsLists)
    QP-->>CLI: andResults {docId: combined_freq}
    CLI->>QP: processOrQuery(postingsLists)
    QP-->>CLI: orResults {docId: combined_freq}
    Note over CLI: Blend results: OR_score + (AND_BOOST * AND_score)
    CLI->>Rank: rank lexical candidates (up to 15)
    Rank-->>CLI: ranked lexical results
    opt Semantic, hybrid or compare mode
        CLI->>Helper: embed raw query
        Helper-->>CLI: query vector
        CLI->>Vec: cosine search (up to 15)
        Vec-->>CLI: ranked semantic results
    end
    opt Hybrid or compare mode
        CLI->>Rank: fuse lexical and semantic ranks with RRF
        Rank-->>CLI: top 5 fused results
    end
    CLI-->>User: Results and execution timing
```

---

## ⚙️ How It Works: Component Deep-Dive

### 1. Tokenization & Normalization

The `Tokenizer` converts unstructured raw strings into normalized, indexable tokens:
- **Filtering:** Strips punctuation, control characters, and whitespace using `std::isalnum`.
- **Case-Folding:** Converts characters to lowercase with `std::tolower` for case-insensitive matching.
- **Pipeline Consistency:** Identical logic is shared across corpus indexing and user query evaluation to guarantee index alignment.

```
"Dynamic Programming is a powerful ALGorithmic technique!"
  │
  ▼ (Alphanumeric filter + std::tolower)
["dynamic", "programming", "is", "a", "powerful", "algorithmic", "technique"]
```

### 1.1. Stemming

The lexical search path applies English Porter-family stemming after
case-folding, so inflected forms share an inverted-index term:

```
"trees"       -> "tree"
"algorithmic" -> "algorithm"
"algorithms"  -> "algorithm"
```

Autocomplete deliberately opts out of stemming. The Trie receives normalized
surface forms, preserving useful suggestions such as `algorithmic` and
`algorithms`; `/auto Alg` is normalized before lookup for case-insensitive
matching.

This is a Porter-family implementation, not a claim of exact Snowball Porter2 conformance.

---

### 2. Inverted Index Construction

The `InvertedIndex` provides $O(1)$ average-time lookup for postings lists using a hash-map-of-hash-maps design:

$$\text{index}: \text{std::string} \longrightarrow \Big( \text{docId} \longrightarrow \text{frequency} \Big)$$

- Each unique term points to a map of document IDs and the term frequency within that document.
- Term frequencies serve as the foundational weight for downstream TF-IDF scoring.
- Average retrieval for a single keyword postings list is $O(1)$.

```mermaid
flowchart LR
    subgraph InvertedIndex["Inverted Index Structure"]
        direction TB
        subgraph Terms["Dictionary (Terms)"]
            T1["'algorithm'"]
            T2["'data'"]
            T3["'structur'"]
        end

        subgraph Postings1["Postings List: 'algorithm'"]
            P1A["Doc 0: freq = 1"]
            P1B["Doc 2: freq = 1"]
            P1C["Doc 12: freq = 1"]
        end

        subgraph Postings2["Postings List: 'data'"]
            P2A["Doc 0: freq = 1"]
            P2B["Doc 1: freq = 1"]
            P2C["Doc 4: freq = 1"]
            P2D["Doc 12: freq = 1"]
        end

        subgraph Postings3["Postings List: 'structur'"]
            P3A["Doc 0: freq = 1"]
            P3B["Doc 1: freq = 1"]
            P3C["Doc 7: freq = 1"]
            P3D["Doc 12: freq = 1"]
        end
    end

    T1 --> Postings1
    T2 --> Postings2
    T3 --> Postings3
```

---

### 3. Boolean Query Processor

Search queries frequently contain multiple terms. The `QueryProcessor` resolves boolean relationships between postings lists:

```mermaid
flowchart TD
    subgraph PostingsInput["Token Postings Lists"]
        PL1["Posting List T1<br/>{Doc0: 2, Doc1: 1, Doc3: 1}"]
        PL2["Posting List T2<br/>{Doc0: 1, Doc2: 3, Doc3: 2}"]
    end

    subgraph ANDLogic["AND Evaluation (Set Intersection)"]
        AND["Intersect DocIDs<br/>Early exit if result is empty<br/>Sum matching frequencies"]
        AND_OUT["AND Result<br/>{Doc0: 3, Doc3: 3}"]
    end

    subgraph ORLogic["OR Evaluation (Set Union)"]
        OR["Union DocIDs<br/>Accumulate all term frequencies"]
        OR_OUT["OR Result<br/>{Doc0: 3, Doc1: 1, Doc2: 3, Doc3: 3}"]
    end

    subgraph Blending["Lexical Blending & Boosting"]
        BLEND["Blended Score Calculation<br/><code>Score = OR_Freq + (AND_BOOST * AND_Freq)</code><br/><i>(AND_BOOST = 10)</i>"]
        BLEND_OUT["Blended Candidate Postings<br/>{Doc0: 33, Doc1: 1, Doc2: 3, Doc3: 33}"]
    end

    PL1 --> AND
    PL2 --> AND
    AND --> AND_OUT

    PL1 --> OR
    PL2 --> OR
    OR --> OR_OUT

    AND_OUT -->|"Weight x 10"| BLEND
    OR_OUT -->|"Base Weight"| BLEND
    BLEND --> BLEND_OUT
```

- **AND Queries:** Computes the set intersection across all query term postings lists. If any term has zero matches or the intermediate intersection becomes empty, evaluation terminates early.
- **OR Queries:** Computes the set union, aggregating term occurrences across documents to ensure maximum recall.
- **Lexical blending with priority boosting:** The AND frequency is multiplied by 10 and added to the OR frequency:

$$\text{BlendedScore}(d) = \text{Freq}_{\text{OR}}(d) + \Big( 10 \times \text{Freq}_{\text{AND}}(d) \Big)$$

---

### 4. TF-IDF Ranking Engine & Top-K Selection

Documents matching query terms are ranked using a TF-IDF-style calculation and heap-based selection. The input frequency is the blended AND/OR frequency above. The same IDF is applied to every candidate for a query: its denominator is the number of blended candidate documents, not a separate document frequency for each term. Consequently this is not a conventional sum of per-term TF-IDF scores.

#### Mathematical Formulation

1. **Log-Normalized Term Frequency:**
   Diminishes the dominance of repetitive keywords within long documents:

   $$\text{TF}(d) = 1.0 + \ln(\text{blended}(d))$$

2. **Smoothed Inverse Document Frequency:**
   Penalizes words that appear across all documents while rewarding discriminative terms:

   $$\text{IDF}(D) = \ln\left(1.0 + \frac{N}{|\text{candidates}|}\right)$$

   Where $N$ is the total corpus size and $|\text{candidates}|$ is the number of blended matches for the query.

3. **Composite Document Score:**

   $$\text{Score}(d) = \text{TF}(d) \times \text{IDF}(D)$$

#### Min-Heap Top-K Selection

Instead of performing a full $O(N \log N)$ sort on the entire document space, the ranking engine maintains a **Min-Heap of size $K$** (`std::priority_queue` with `std::greater`):

```mermaid
flowchart TD
    Candidate["Candidate Document with Score (d, score)"] --> Check{"Heap size < K?"}
    Check -- Yes --> Push["Push (score, d) into Min-Heap"]
    Check -- No --> Compare{"score > heap.top()?"}
    Compare -- Yes --> PopPush["heap.pop()<br/>heap.push(score, d)"]
    Compare -- No --> Discard["Discard Candidate"]

    Push --> Done["Repeat for all Candidates"]
    PopPush --> Done
    Discard --> Done

    Done --> Extract["Drain Heap & Reverse<br/>Yields descending Top-K in O(N log K) time"]
```

---

### 5. Trie Autocomplete

The `Trie` module provides real-time search suggestions with prefix matching:

```mermaid
flowchart TD
    Root["Root Node (empty)"] --> A["'a'"]
    Root --> D["'d'"]
    
    D --> DA["'a'"]
    DA --> DAT["'t'"]
    DAT --> DATA["'a' (isEndOfWord = true) -> 'data'"]
    
    A --> AL["'l'"]
    AL --> ALG["'g' (Prefix Node)"]
    
    subgraph DFS["DFS Traversal from 'alg'"]
        ALG --> ALGO["'o'"]
        ALGO --> ALGOR["'r'"]
        ALGOR --> ALGORI["'i' ..."]
        ALGORI --> ALGORITHM["'m' (isEndOfWord = true) -> 'algorithm'"]
        ALGORITHM --> ALGORITHMS["'s' (isEndOfWord = true) -> 'algorithms'"]
    end

    classDef endWord fill:#c8e6c9,stroke:#2e7d32,stroke-width:2px;
    class DATA,ALGORITHM,ALGORITHMS endWord;
```

- **Prefix Locating:** Advances down the character tree in $O(L)$ time, where $L$ is the prefix length.
- **Subtree Exploration (DFS):** Recursively traverses all child branches to gather matching suffixes in $O(M)$ time, where $M$ is the number of nodes in the prefix subtree.
- **Fast Exit:** Immediately returns an empty result set if any character in the prefix does not exist in the trie.

---

### 6. Semantic Search

The semantic leg embeds **raw text**, independently of the lexical stemmer. The Python helper loads the model tokenizer, truncates to 256 tokens, pads the batch, runs all-MiniLM-L6-v2 with ONNX Runtime on CPU, and applies attention-mask mean pooling to produce 384-dimensional vectors.

```mermaid
flowchart LR
    TEXT["Raw document or query"] --> TOKEN["Model tokenizer<br/>truncate and pad"]
    TOKEN --> ONNX["ONNX Runtime CPU<br/>all-MiniLM-L6-v2"]
    ONNX --> POOL["Attention-mask mean pooling"]
    POOL --> VECTOR["384-dimensional vector"]
    VECTOR --> NORM["L2 normalization"]
    NORM --> SEARCH["Dot product against document vectors"]
    SEARCH --> SORT["Sort by cosine similarity"]
```

The semantic index normalizes document vectors on insertion and normalizes query vectors before search. It computes a dot product against every stored document, sorts the results by descending cosine similarity, and uses document ID to break ties. Empty, zero, non-finite, or mismatched vectors are rejected.

### 7. Hybrid Search with RRF

Hybrid mode combines up to 15 lexical and 15 semantic candidates using their **rank positions**, so their raw scores do not need to share a scale. For each list in which a document appears, it contributes $1 / (60 + \text{rank})$, with ranks starting at 1. The fused scores are sorted descending, ties use ascending document ID, and the CLI displays up to five results.

```mermaid
flowchart LR
    Q["Query"] --> L["Stemmed lexical ranking<br/>up to 15 candidates"]
    Q --> S["Semantic cosine ranking<br/>up to 15 candidates"]
    L --> F["RRF: sum 1 / (60 + rank)"]
    S --> F
    F --> R["Sort fused scores<br/>display top 5"]
```

The helper is started once for the startup document batch and again for each semantic query. It reloads the model each time, so semantic query timings include process and model startup. In lexical mode, query embedding is skipped. Semantic mode still computes lexical candidates before displaying semantic results. `/compare` prints the three tables sequentially and does not change the active mode.

---

## 📊 Algorithmic Complexity

| Component | Operation | Time Complexity | Space Complexity |
| :--- | :--- | :--- | :--- |
| **Tokenizer** | Text tokenization | $O(L)$ where $L$ = string length | $O(T)$ where $T$ = token count |
| **Inverted Index** | Add document | $O(T)$ where $T$ = tokens in document | $O(V \times D)$ unique terms & postings |
| **Inverted Index** | Term lookup | $O(1)$ average | $O(P)$ where $P$ = postings list size |
| **Query Processor** | AND Intersection | $O(\min(P_1, P_2, \dots))$ with early exit | $O(\min(P_1, P_2, \dots))$ |
| **Query Processor** | OR Union | $O(\sum P_i)$ over all term postings | $O(\sum P_i)$ unique matching docs |
| **Ranking Engine** | Top-K Selection | $O(N \log K)$ ($N$ candidates, heap size $K$) | $O(K)$ heap space |
| **Semantic Index** | Cosine scan and sort | $O(Dm + D \log D)$ for $D$ documents and $m$ dimensions, excluding inference | $O(Dm)$ stored vectors; $O(D)$ results |
| **RRF** | Accumulate and sort | $O(L + S + U \log U)$ for list sizes $L$, $S$ and $U$ unique candidates | $O(U)$ |
| **Trie** | Word insertion | $O(W)$ where $W$ = word length | $O(W \times |\Sigma|)$ |
| **Trie** | Prefix Autocomplete | $O(L + M)$ ($L$ = prefix len, $M$ = subtree nodes) | $O(S)$ where $S$ = suggestions size |

---

## 📁 Project Structure

```
Indexra/
├── CMakeLists.txt              # CMake build configuration (C++23)
├── .gitignore                  # Git ignore rules for build artifacts
├── README.md                   # Project documentation and architecture guide
├── requirements-semantic.txt   # Python dependencies for the ONNX helper
├── scripts/onnx_embed.py       # Model tokenizer, ONNX inference & pooling
├── tests/                      # Unit tests and opt-in model integration test
└── src/
    ├── main.cpp                # Interactive REPL CLI and system pipeline orchestrator
    ├── tokenizer.h / .cpp      # String parsing, punctuation filtering & case normalization
    ├── stemmer.h / .cpp        # English Porter-family stemming
    ├── inverted_index.h / .cpp # Postings list management and document mapping
    ├── query_processor.h / .cpp# Boolean logic evaluator (AND intersection & OR union)
    ├── ranking_engine.h / .cpp # TF-IDF-style ranking and RRF
    ├── embedder.h / .cpp       # Invokes Python ONNX helper
    ├── semantic_index.h / .cpp # Normalized vectors and cosine retrieval
    └── trie.h / .cpp           # Prefix tree data structure for autocomplete
```

---

## 🖥️ CLI Walkthrough & Sample Output

### Booting & Ingestion

Illustrative output; startup time includes the document embedding batch when semantic dependencies are available.
```text
[SYSTEM] Booting Indexra and ingesting corpus...
[OK] Indexed 15 documents in 1.42 ms

  ___           _
 |_ _|_ __   __| | _____  ___ __ __ _
  | || '_ \ / _` |/ _ \ \/ / '__/ _` |
  | || | | | (_| |  __/>  <| | | (_| |
 |___|_| |_|\__,_|\___/_/\_\_|  \__,_|

 High-Performance Search Engine Core (C++23)
 Type your query, or type '/exit' to quit.
 Type '/auto <prefix>' for autocomplete demo.
 Use /mode lexical|semantic|hybrid or /compare <query>.
==================================================
```

### Search Query Execution

The following is an illustrative session; timings and scores vary by query and machine:
```text
indexra> /mode lexical
indexra> tree
 [lexical: 2 results found in ... us]
  Rank DocID       Score  Snippet
     1     1      8.7551  advanced data structures like Segment trees a...
     2     7      7.2717  binary search trees heaps and tries are funda...

indexra> /mode semantic
indexra> machine learning
indexra> /mode hybrid
indexra> tree
indexra> /compare tree
indexra> /mode lexical
```

### Prefix Autocomplete
```text
indexra> /auto alg
 Autocomplete for 'alg':
   - algorithmic
   - algorithm
   - algorithms

indexra> /auto dat
 Autocomplete for 'dat':
   - data
```

---

## ▶️ Build & Run

### Quick start on Windows

From PowerShell in the project directory, with a C++23-capable `g++` on your
PATH, build and start Indexra with one command:

```powershell
powershell -ExecutionPolicy Bypass -File .\run.ps1
```

To build without starting the CLI, add `-BuildOnly`. For semantic and hybrid
search, complete the one-time model setup below. If the model is unavailable,
Indexra still starts in lexical mode.

### Semantic and hybrid search

Install Python 3 and the dependencies in `requirements-semantic.txt`, then
download the model and tokenizer to the Hugging Face cache:

```bash
python -m pip install -r requirements-semantic.txt
python -c "from huggingface_hub import snapshot_download; snapshot_download('sentence-transformers/all-MiniLM-L6-v2', allow_patterns=['onnx/model.onnx', 'tokenizer.json'])"
```

Alternatively, set `INDEXRA_MODEL_DIR` to a directory containing
`tokenizer.json` and `onnx/model.onnx`. The engine starts in hybrid mode when
the semantic model is available, and falls back to lexical mode otherwise;
use `/mode semantic` or `/mode hybrid`, and `/compare <query>` to display
the three rankings and timings. Hybrid search fuses up to 15 candidates from
each leg with reciprocal rank fusion. Autocomplete remains unstemmed.

The ONNX helper currently starts a Python process and loads the model for each
embedding request, so semantic queries incur startup latency. Document vectors
are calculated once per application run. If the model or dependencies are
missing, lexical search remains available and a warning is printed.
To run the opt-in real-model integration test from the repository root, use
`python tests/semantic_cli_test.py build/indexra.exe` (adjust the executable
path for your build).

### Prerequisites
- **Compiler:** Any modern C++23 compliant compiler (e.g. GCC 13+, Clang 16+, or MSVC 2022 v19.34+)
- **Build System:** CMake 3.10+ (optional, direct g++ compilation also supported)

### Option 1: Build with CMake (Recommended)

```bash
# Generate build files
cmake -B build -DCMAKE_BUILD_TYPE=Release

# Build the executable
cmake --build build --config Release

# Run unit tests
ctest --test-dir build -C Release --output-on-failure

# Run Indexra
./build/indexra          # On Linux / macOS
./build/Release/indexra  # On Windows (MSVC)
```

### Option 2: Direct Compilation with g++

```bash
cd src
g++ -std=c++23 -O3 -Wall -Wextra main.cpp tokenizer.cpp stemmer.cpp inverted_index.cpp \
    query_processor.cpp ranking_engine.cpp semantic_index.cpp embedder.cpp trie.cpp -o ../indexra

# Execute
cd .. && ./indexra
```

---

## 🚀 Future Enhancements

- [ ] **Persistent ONNX inference:** Keep the helper and model loaded between queries to reduce startup latency.
- [ ] **BM25 Relevance Scoring:** Implement Okapi BM25 ranking with document length normalization ($k_1$, $b$ parameters).
- [ ] **Positional Indexing:** Track term positions within documents to enable exact phrase queries (`"quick brown fox"`) and proximity searching.
- [ ] **Persistence Layer:** Serialize and deserialize inverted index and trie structures to disk using memory-mapped files or protocol buffers.
- [ ] **Fuzzy Search:** Integrate Levenshtein Automaton with the Trie to support spell-checking and typo tolerance.
- [ ] **Multi-threaded Ingestion:** Implement chunk-based parallel indexing using a producer-consumer thread pool.

---

## 📄 License

This project is licensed under the [MIT License](LICENSE).

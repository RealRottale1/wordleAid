#include <array>
#include <fstream>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#define EXPORT extern "C" EMSCRIPTEN_KEEPALIVE
#else
#define EXPORT extern "C"
#endif

struct Node {
    char value;
    Node* chars[26];
    Node* parent;
    unsigned char count = 0;  // number of non-null children
};

Node* initializeNode(char v) {
    return new Node{v, {}, nullptr};
}

// Nodes at the given depth (depth 1 = first letter, depth 5 = last letter).
std::vector<Node*> getGreenNodes(Node* root, int depth) {
    std::vector<Node*> onDepth = {root};
    while (depth > 0) {
        std::vector<Node*> nextDepth = {};
        for (Node* n : onDepth) {
            for (Node* nChild : n->chars) {
                if (nChild != nullptr) {
                    nextDepth.push_back(nChild);
                }
            }
        }
        onDepth = nextDepth;
        depth--;
    }
    return onDepth;
}

// Nodes to remove for a yellow letter: v at position `depth`, or words that never contain v.
std::vector<Node*> getYellowNodes(Node* root, int depth, char v) {
    std::vector<Node*> matchingNodes = {};
    std::vector<Node*> withQueue = {};
    std::vector<Node*> withoutQueue = {root};
    int d = 0;

    while (d < 5) {
        std::vector<Node*> nextWithQueue = {};
        std::vector<Node*> nextWithoutQueue = {};

        for (Node* n : withQueue) {
            for (Node* nChild : n->chars) {
                if (nChild == nullptr) continue;

                if (d + 1 == depth && nChild->value == v) {
                    matchingNodes.push_back(nChild);
                } else {
                    nextWithQueue.push_back(nChild);
                }
            }
        }

        for (Node* n : withoutQueue) {
            for (Node* nChild : n->chars) {
                if (nChild == nullptr) continue;

                if (nChild->value == v) {
                    if (d + 1 == depth) {
                        matchingNodes.push_back(nChild);
                    } else {
                        nextWithQueue.push_back(nChild);
                    }
                } else {
                    nextWithoutQueue.push_back(nChild);
                }
            }
        }

        if (d == 4) {
            for (Node* n : nextWithoutQueue) {
                matchingNodes.push_back(n);
            }
            break;
        }

        withQueue = nextWithQueue;
        withoutQueue = nextWithoutQueue;
        d++;
    }
    return matchingNodes;
}

// Nodes where the running count of v exceeds allowedCount.
std::vector<Node*> getGrayNodes(Node* root, char v, int allowedCount = 0) {
    std::vector<Node*> matchingNodes = {};
    std::vector<std::pair<Node*, int>> exploreQueue = {{root, 0}};
    int depth = 5;

    while (depth > 0 && !exploreQueue.empty()) {
        std::vector<std::pair<Node*, int>> nextToExploreQueue = {};
        for (auto [n, seenCount] : exploreQueue) {
            for (Node* nChild : n->chars) {
                if (nChild == nullptr) {
                    continue;
                }
                int nextCount = seenCount + (nChild->value == v ? 1 : 0);
                if (nextCount > allowedCount) {
                    matchingNodes.push_back(nChild);
                } else {
                    nextToExploreQueue.push_back({nChild, nextCount});
                }
            }
        }
        exploreQueue = nextToExploreQueue;
        depth--;
    }
    return matchingNodes;
}

// Nodes on paths that can no longer reach minCount occurrences of v.
void getAtLeastNodes(Node* n, int depth, int seenCount, char v, int minCount,
                     std::vector<Node*>& out) {
    for (Node* nChild : n->chars) {
        if (nChild == nullptr) continue;
        int nextCount = seenCount + (nChild->value == v ? 1 : 0);
        int lettersLeft = 5 - (depth + 1);
        if (nextCount + lettersLeft < minCount) {
            out.push_back(nChild);
        } else if (depth + 1 < 5) {
            getAtLeastNodes(nChild, depth + 1, nextCount, v, minCount, out);
        }
    }
}

// riser == 1: detach from parent, cascading upward through parents left childless.
void freeNode(Node* node, int riser) {
    if (node == nullptr) {return;}
    if (riser == 1 && node->parent != nullptr) {
        if (node->parent->count == 1 && node->parent->parent != nullptr) {
            freeNode(node->parent, 1);
            return;
        } else {
            node->parent->chars[node->value - 'a'] = nullptr;
            node->parent->count--;
        }
    }
    for (int i = 0; i < 26; i++) {
        if (node->chars[i] != nullptr) {
            freeNode(node->chars[i], 0);
        }
    }
    delete node;
}

void removeNodes(const std::vector<Node*>& nodes) {
    for (Node* n : nodes) {
        freeNode(n, 1);
    }
}

// depth is 1-based letter position (1..5).
void green(Node* root, int depth, char v) {
    std::vector<Node*> toRemove;
    for (Node* n : getGreenNodes(root, depth)) {
        if (n->value != v) {
            toRemove.push_back(n);
        }
    }
    removeNodes(toRemove);
}

void yellow(Node* root, int depth, char v) {
    removeNodes(getYellowNodes(root, depth, v));
}

void gray(Node* root, char v, int allowedCount) {
    removeNodes(getGrayNodes(root, v, allowedCount));
}

// Remove words with letter v at 1-based position depth.
void notAt(Node* root, int depth, char v) {
    std::vector<Node*> toRemove;
    for (Node* n : getGreenNodes(root, depth)) {
        if (n->value == v) {
            toRemove.push_back(n);
        }
    }
    removeNodes(toRemove);
}

void atLeast(Node* root, char v, int minCount) {
    std::vector<Node*> toRemove;
    getAtLeastNodes(root, 0, 0, v, minCount, toRemove);
    removeNodes(toRemove);
}

void collectWords(Node* node, std::string& path, std::vector<std::string>& out) {
    if (node == nullptr) return;
    if (path.size() == 5) {
        out.push_back(path);
        return;
    }
    for (Node* child : node->chars) {
        if (child != nullptr) {
            path.push_back(child->value);
            collectWords(child, path, out);
            path.pop_back();
        }
    }
}

std::string getBestGuess(Node* root) {
    std::vector<std::string> remaining;
    std::string path;
    collectWords(root, path, remaining);

    if (remaining.empty()) return "";
    if (remaining.size() <= 2) return remaining[0];

    std::array<int, 26> globalFreq{};
    std::array<std::array<int, 26>, 5> posFreq{};

    for (const std::string& w : remaining) {
        std::array<bool, 26> seen{};
        for (int pos = 0; pos < 5; pos++) {
            int idx = w[pos] - 'a';
            posFreq[pos][idx]++;
            if (!seen[idx]) {
                globalFreq[idx]++;
                seen[idx] = true;
            }
        }
    }

    std::string bestWord = remaining[0];
    int bestScore = -1;

    for (const std::string& candidate : remaining) {
        int score = 0;
        std::array<bool, 26> seen{};

        for (int pos = 0; pos < 5; pos++) {
            int idx = candidate[pos] - 'a';
            score += posFreq[pos][idx];
            if (!seen[idx]) {
                score += globalFreq[idx];
                seen[idx] = true;
            }
        }

        if (score > bestScore) {
            bestScore = score;
            bestWord = candidate;
        }
    }

    return bestWord;
}

static bool isValidWord(const std::string& w) {
    if (w.size() != 5) return false;
    for (char c : w) {
        if (c < 'a' || c > 'z') return false;
    }
    return true;
}

Node* loadDictionary(const char* path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open " << path << "\n";
        return nullptr;
    }

    Node* root = initializeNode('_');
    std::string line;
    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!isValidWord(line)) continue;

        Node* current = root;
        for (char c : line) {
            int i = c - 'a';
            if (current->chars[i] == nullptr) {
                current->chars[i] = initializeNode(c);
                current->chars[i]->parent = current;
                current->count++;
            }
            current = current->chars[i];
        }
    }
    return root;
}

// Apply one guess's feedback. statuses: 5 chars of 'g' (green), 'y' (yellow), 'b' (gray).
void applyFeedback(Node* root, const std::string& guess, const std::string& statuses) {
    std::array<int, 26> confirmed{};  // green + yellow occurrences per letter in this guess
    for (int i = 0; i < 5; i++) {
        if (statuses[i] == 'g' || statuses[i] == 'y') confirmed[guess[i] - 'a']++;
    }

    for (int i = 0; i < 5; i++) {
        if (statuses[i] == 'g') green(root, i + 1, guess[i]);
    }
    for (int i = 0; i < 5; i++) {
        if (statuses[i] == 'y') yellow(root, i + 1, guess[i]);
    }
    for (int c = 0; c < 26; c++) {
        if (confirmed[c] >= 2) atLeast(root, 'a' + c, confirmed[c]);
    }
    for (int i = 0; i < 5; i++) {
        if (statuses[i] == 'b') {
            char v = guess[i];
            int allowed = confirmed[v - 'a'];
            gray(root, v, allowed);
            if (allowed > 0) notAt(root, i + 1, v);  // gray duplicate still rules out this spot
        }
    }
}

// ---- Exported API (used by the extension via WebAssembly) ----

static Node* gRoot = nullptr;
static std::string gResult;
static const char* kDictPath = "words.txt";

EXPORT void wa_free() {
    if (gRoot != nullptr) {
        freeNode(gRoot, 0);
        gRoot = nullptr;
    }
}

// (Re)build the Trie from the dictionary. Returns 1 on success, 0 on failure.
EXPORT int wa_init() {
    wa_free();
    gRoot = loadDictionary(kDictPath);
    return gRoot != nullptr ? 1 : 0;
}

EXPORT void wa_apply(const char* guess, const char* statuses) {
    if (gRoot == nullptr) return;
    std::string g(guess), s(statuses);
    if (!isValidWord(g) || s.size() != 5) return;
    applyFeedback(gRoot, g, s);
}

// Returns "" when no candidates remain.
EXPORT const char* wa_best() {
    gResult = gRoot != nullptr ? getBestGuess(gRoot) : "";
    return gResult.c_str();
}

#ifndef __EMSCRIPTEN__
// Native CLI for testing: ./helper GUESS STATUSES [GUESS STATUSES ...]
int main(int argc, char** argv) {
    if (!wa_init()) return 1;
    for (int i = 1; i + 1 < argc; i += 2) wa_apply(argv[i], argv[i + 1]);
    std::cout << wa_best() << "\n";
    wa_free();
    return 0;
}
#endif

#include <fstream>
#include <iostream>
#include <string>
#include <memory>
#include <vector>

struct Node {
    char value;
    Node* chars[26];
    Node* parent;
    unsigned char count = 0;
};

Node* initializeNode(char v) {
    return new Node{v, {}, nullptr};
}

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

std::vector<Node*> getYellowNodes(Node* root, int depth, char v) {
    std::vector<Node*> matchingNodes = {};
    std::vector<Node*> withQueue = {};
    std::vector<Node*> withoutQueue = {root};
    int d = 0; 
    while (d < 5) {
        std::vector<Node*> nextWithQueue = {};
        std::vector<Node*> nextWithoutQueue = {};
        for (Node* n : withoutQueue) {
            if (n->chars[v - 'a'] != nullptr) {
                if (d <= depth) {
                    nextWithQueue.push_back(n);
                }
                continue;
            }
            for (Node* nChild : n->chars) {
                if (nChild != nullptr) {
                    nextWithoutQueue.push_back(n);
                }
            }
        }

        for (Node* n : withoutQueue) {
            for (Node* nChild : n->chars) {
                if (nChild == nullptr) {continue;}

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

std::vector<Node*> getGrayNodes(Node* root, char v) {
    std::vector<Node*> matchingNodes = {};
    std::vector<Node*> exploreQueue = {root};
    int depth = 5;
    while (depth > 0 && !exploreQueue.empty()) {
        std::vector<Node*> nextToExploreQueue = {};
        for (Node* n : exploreQueue) {
            for (Node* nChild : n->chars) {
                if (nChild == nullptr) {
                    continue;
                }
                if (nChild->value == v) {
                    matchingNodes.push_back(nChild);
                } else {
                    nextToExploreQueue.push_back(nChild);
                }
            }
        }
        exploreQueue = nextToExploreQueue;
        depth--;
    }
    return matchingNodes;
}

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

void removeNodes(std::vector<Node*> nodes) {
    for (Node* n : nodes) {
        freeNode(n, 1);
    }
}

void green(Node* root, int depth, char v) {
    for (Node* n : getGreenNodes(root, depth)) {
        if (n->value != v) {
            freeNode(n, 1);
        }
    }
}

void yellow(Node* root, int depth, char v) {
    for (Node* n : getYellowNodes(root, depth, v)) {
        freeNode(n, 1);
    }
}

void gray(Node* root, char v) {
    for (Node* n : getGrayNodes(root, v)) {
        freeNode(n, 1);
    }
}

int helper() {
    std::ifstream file("wordleWords.txt");

    if (!file.is_open()) {
        std::cerr << "Error: Could not open file.\n";
        return 1;
    }

    Node* root = initializeNode('_');

    std::string line;
    while (std::getline(file, line)) {
        Node* current = root;
        for (char c : line) {
            int i = c - 'a';
            if (current->chars[i] == nullptr) {
                current->chars[i] = initializeNode(c);
            }
            current->chars[i]->parent = current;
            current->count++;
            current = current->chars[i];
        }
    }



    // The file closes automatically when `file` goes out of scope.
    return 0;
}
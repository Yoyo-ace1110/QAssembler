#ifndef YOYO_ACE1110_QASSEMBLER_AST_HPP
#define YOYO_ACE1110_QASSEMBLER_AST_HPP

#include"forward.hpp"
#include"source.hpp"
#include"vocab_type.hpp"

struct Extra : public std::vector<size_t> {};

struct Node {
    // Every kind of Node and the meaning of its left/right
    enum class Kind : std::uint8_t {
        None,
        // ?
        Program,
        // version/npos
        OpenQASM,
    };
    Kind kind = Kind::None;
    size_t tok_index = npos;
    // index (left, right) have several different meanings:
    // 1. (left child, None)            for only one child
    // 2. (left child, right child)     for only two childs
    // 3. (extra_begin, extra_length)   for three or more childs
    // extra is an array storing more than two childs' index
    // those meanings depend on the kind of the token
    size_t left = npos, right = npos;
};

class AST {
private:
    // Flattened AST Nodes:
    // the root is Node Program
    // Node none will be filled with npos
    // Ordering: 
    //      parents are always behind childs
    //      left child is in front of right child
    //      leaf refers to the token index in tokman
    std::vector<Node> nodes;
    std::vector<Extra> extras;

public:
    inline constexpr AST() noexcept = default;

    [[nodiscard]] inline constexpr size_t length() const noexcept {
        return nodes.size();
    }
    [[nodiscard]] inline constexpr size_t add_node(
        Node::Kind kind, 
        size_t tok_index, 
        size_t left = npos, 
        size_t right = npos
    ) {
        nodes.push_back(Node(kind, tok_index, left, right));
        return (this->length() - 1);
    } 
};

#endif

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
        // the tok_index of Node Program is the first token of the file
        // left=extra_index, right=npos
        Program,
        // tok:version, npos
        OpenQASM,
        // tok:filepath, npos
        Include, 
        // tok:creg_name, creg_size
        CregDecl, 
        // tok:qreg_name, qreg_size
        QregDecl, 
        // reference of a qbit or whole qreg
        // actually, tok_index==left here
        // tok:qreg_name, (index or npos)
        QregRef, 
        // QregDecl, npos
        Reset, 
    };
    // convert Node::Kind into std::stringview
    [[nodiscard]] static constexpr std::string_view kind_name(Kind kind) noexcept {
        switch (kind) {
            case Kind::None:        return "None";
            case Kind::Reset:       return "Reset";
            case Kind::Program:     return "Program";
            case Kind::Include:     return "Include";
            case Kind::QregRef:     return "QregRef";
            case Kind::OpenQASM:    return "OpenQASM";
            case Kind::CregDecl:    return "CregDecl";
            case Kind::QregDecl:    return "QregDecl";
        }
        return "?";
    }
    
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

    // extra childs list for three or more childs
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
    [[nodiscard]] inline constexpr size_t add_list(Extra extra) {
        extras.push_back(std::move(extra));
        return (extras.size()-1);
    }
    [[nodiscard]] inline constexpr const Extra& list(size_t index) const {
        if (index >= extras.size()) [[unlikely]] {
            throw std::out_of_range("AST::list index out of range");
        }
        return extras[index];
    }
    
    // print AST
    inline void dump(std::ostream& os) const {
        auto num = [](size_t v) { 
            return ((v == npos) ? std::string("npos") : std::to_string(v)); 
        };
        std::array<size_t, 5> width = {};
        std::vector<std::array<std::string, 6>> rows;
        for (size_t i = 0; i < nodes.size(); ++i) {
            const Node& node = nodes[i];
            std::array<std::string, 6> row;
            row[0] = to_str("#", std::to_string(i));
            row[1] = std::string(Node::kind_name(node.kind));
            row[2] = (node.tok_index == npos) ? std::string("tok=-")
                : to_str("tok=", std::to_string(node.tok_index), " [", (*tokman)[node.tok_index].text, "]");
            row[3] = "left="  + num(node.left);
            row[4] = "right=" + num(node.right);
            // 補充說明
            std::ostringstream info;
            switch (node.kind) {
                case Node::Kind::Program:
                    if (node.left != npos) {
                        info << "Childs=[";
                        const Extra& extra = this->list(node.left);
                        for (size_t j = 0; j < extra.size(); ++j) {
                            if (j) info << ", ";
                            info << extra[j];
                        }
                        info << "]";
                    }
                    break;
                case Node::Kind::OpenQASM:
                    if (node.left != npos) info << "Version=" << (*tokman)[node.left].text;
                    break;
                default: break;
            }
            row[5] = info.str();
            for (size_t c = 0; c < 5; ++c) width[c] = std::max(width[c], row[c].size());
            rows.push_back(std::move(row));
        }
        std::ios_base::fmtflags flags(os.flags());
        os << std::left;
        for (const auto& row : rows) {
            for (size_t c = 0; c < 5; ++c) os << std::setw(width[c] + 2) << row[c];
            os << row[5] << '\n';
        }
        os.flags(flags);
    }
};

#endif

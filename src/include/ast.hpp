#ifndef YOYO_ACE1110_QASSEMBLER_AST_HPP
#define YOYO_ACE1110_QASSEMBLER_AST_HPP

#include"forward.hpp"
#include"source.hpp"
#include"vocab_type.hpp"

struct Extra : public std::vector<size_t> {
    // avoid triggering aggregate initialization
    using std::vector<size_t>::vector;
};

struct Node {
    // Every kind of Node and the meaning of its left/right
    enum class Kind : std::uint8_t {
        // format of the comments here:
        // "tok:X" means the index of token X
        // "left, right" child's meaning before every key
        // tok_index default points out where keyword can be found
        None,
        // tok_index == the first token index of the file
        // extra_index, npos
        Program,
        // tok:version, npos
        OpenQASM,
        // tok:filepath, npos/file_id
        Include, 
        // tok:creg_name, creg_size
        CregDecl, 
        // tok:qreg_name, qreg_size
        QregDecl, 
        // reference of a bit or whole reg
        // actually, tok_index==left here
        // tok:reg_name, (index or npos)
        QregRef, 
        CregRef, 
        // a list of register reference
        // extra index, npos
        QregRefList, 
        // Qregref, npos
        Reset, 
        // Qregref, Cregref
        Measure, 
        // QregRefList, npos
        Barrier, 
        // expression leafs
        // npos, npos
        Pi, 
        Ident, 
        Number, 
        // expression unary op
        // expression, npos
        Neg, 
        Sin, 
        Cos, 
        Tan, 
        Ln, 
        Exp, 
        Sqrt, 
        // expression binary op
        // tok_index == op itself
        // expression, expression
        Add, 
        Sub, 
        Mul, 
        Div, 
        Power, 
        // expression(parameter) list
        // extra, npos
        ExprList, 
        // ExprList, QRegRefList
        GateCall, 
        // Condition ("creg_name==nnInterger")
        // tok_index == creg name, not "("
        // tok: creg_name, tok: nnInterger
        Condition, 
        // Condition, qop (Reset, Measure, or GateCall)
        If, 
        // store two list for opaque and gate decl
        // param list, qregref list
        // extra, extra
        TwoIdentList, 
        // tok:gate_name, TwoIdentList
        GateHeader, 
        // extra, npos
        GateBody, 
        // GateHeader, npos
        Opaque, 
        // GateHeader, GateBody
        GateDecl
    };
    // convert Node::Kind into std::stringview
    [[nodiscard]] static constexpr std::string_view kind_name(Kind kind) noexcept {
        switch (kind) {
            case Kind::If:          return "If";
            case Kind::Pi:          return "Pi";
            case Kind::Ln:          return "Ln";
            case Kind::Neg:         return "Neg";
            case Kind::Sin:         return "Sin";
            case Kind::Cos:         return "Cos";
            case Kind::Tan:         return "Tan";
            case Kind::Exp:         return "Exp";
            case Kind::Add:         return "Add";
            case Kind::Sub:         return "Sub";
            case Kind::Mul:         return "Mul";
            case Kind::Div:         return "Div";
            case Kind::None:        return "None";
            case Kind::Sqrt:        return "Sqrt";
            case Kind::Reset:       return "Reset";
            case Kind::Power:       return "Power";
            case Kind::Ident:       return "Ident";
            case Kind::Number:      return "Number";
            case Kind::Opaque:      return "Opaque";
            case Kind::Program:     return "Program";
            case Kind::Include:     return "Include";
            case Kind::Measure:     return "Measure";
            case Kind::Barrier:     return "Barrier";
            case Kind::QregRef:     return "QregRef";
            case Kind::CregRef:     return "CregRef";
            case Kind::OpenQASM:    return "OpenQASM";
            case Kind::CregDecl:    return "CregDecl";
            case Kind::QregDecl:    return "QregDecl";
            case Kind::ExprList:    return "ExprList";
            case Kind::GateCall:    return "GateCall";
            case Kind::GateBody:    return "GateBody";
            case Kind::GateDecl:    return "GateDecl";
            case Kind::Condition:   return "Condition";
            case Kind::GateHeader:  return "GateHeader";
            case Kind::QregRefList: return "QregRefList";
            case Kind::TwoIdentList:return "TwoIdentList";
        }
        return "?";
    }
    
    Kind kind = Kind::None;
    // when error happened, point out tok_index in error msg
    size_t tok_index = npos;
    // index (left, right) have several different meanings:
    // 1. (left child, None)            for only one child
    // 2. (left child, right child)     for only two childs
    // 3. (extra_begin, extra_length)   for three or more childs
    // extra is an array storing more than two childs' index
    // those meanings depend on the kind of the token
    size_t left = npos, right = npos;

    // aid functions
    static constexpr Kind exp_leaf_kind(Token::Kind kind) noexcept {
        switch (kind) {
            case Token::Kind::Const_pi:   return Node::Kind::Pi;
            case Token::Kind::nnInteger:  return Node::Kind::Number;
            case Token::Kind::RealNumber: return Node::Kind::Number;
            case Token::Kind::Identifier: return Node::Kind::Ident;
            default:                      return Kind::None;
        }
    }
    static constexpr Kind exp_func_kind(Token::Kind kind) noexcept {
        switch (kind) {
            case Token::Kind::Func_ln:   return Kind::Ln;
            case Token::Kind::Func_sin:  return Kind::Sin;
            case Token::Kind::Func_cos:  return Kind::Cos;
            case Token::Kind::Func_tan:  return Kind::Tan;
            case Token::Kind::Func_exp:  return Kind::Exp;
            case Token::Kind::Func_sqrt: return Kind::Sqrt;
            default:                     return Kind::None;
        }
    }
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

    // aid functions
    [[nodiscard]] static std::string format_extra(const Extra& extra) {
        std::string result = "[";
        for (size_t i = 0; i < extra.size(); ++i) {
            if (i > 0) result += ", ";
            result += std::to_string(extra[i]);
        }
        return result + "]";
    }
    [[nodiscard]] static std::string format_tok(size_t tok_index) {
        if (tok_index == npos) return "tok=-";
        std::string_view text = (*tokman)[tok_index].text;
        return to_str("tok=", std::to_string(tok_index), " [", text, "]");
    }
    [[nodiscard]] static std::string format_num(size_t value) {
        return (value == npos) ? std::string("npos") : std::to_string(value);
    }
    [[nodiscard]] std::string node_info(const Node& node) const {
        switch (node.kind) {
            case Node::Kind::Program:
            case Node::Kind::QregRefList:
                if (node.left == npos) return "";
                return "Childs=" + format_extra(this->list(node.left));
            case Node::Kind::OpenQASM:
                if (node.left == npos) return "";
                return to_str("Version=", (*tokman)[node.left].text);
            default:
                return "";
        }
    }
    
    [[nodiscard]] static std::string tok_text(size_t tok_index) {
        if (tok_index == npos) return "?";
        return std::string((*tokman)[tok_index].text);
    }
    // "a, b, c" from an extra that stores token indices
    [[nodiscard]] std::string join_tokens(size_t extra_index) const {
        if (extra_index == npos) return "?";
        std::string result;
        for (size_t tok : this->list(extra_index)) {
            if (!result.empty()) result += ", ";
            result += tok_text(tok);
        }
        return result;
    }
    // push the children (node indices) of a node in source order
    inline void collect_children(const Node& node, std::vector<size_t>& out) const {
        using Kind = Node::Kind;
        auto add = [&out](size_t index) { if (index != npos) out.push_back(index); };
        switch (node.kind) {
            // lists: the children are stored in extras
            case Kind::Program:
            case Kind::ExprList:
            case Kind::GateBody:
            case Kind::QregRefList: {
                if (node.left != npos) {
                    for (size_t child : this->list(node.left)) {
                        add(child);
                    }
                }
                break;
            }
            // one child
            case Kind::Ln:
            case Kind::Neg:
            case Kind::Sin:
            case Kind::Cos:
            case Kind::Tan:
            case Kind::Exp:
            case Kind::Sqrt:
            case Kind::Reset:
            case Kind::Opaque:
            case Kind::Barrier: {
                add(node.left);
                break;
            }
            // two children
            case Kind::If:
            case Kind::Add:
            case Kind::Sub:
            case Kind::Mul:
            case Kind::Div:
            case Kind::Power:
            case Kind::Measure:
            case Kind::GateCall:
            case Kind::GateDecl: {
                add(node.left);
                add(node.right);
                break;
            }
            // leaves, or the fields are tokens / numbers
            default: { break; }
        }
    }
    // enumerate node and make label (for output)
    [[nodiscard]] std::string node_label(size_t index) const {
        const Node& node = nodes[index];
        std::string label(Node::kind_name(node.kind));
        switch (node.kind) {
            case Node::Kind::OpenQASM:
                label += " " + tok_text(node.left);
                break;
            case Node::Kind::Include:
                label += " \"" + tok_text(node.left) + "\"";
                if (node.right != npos) {
                    label += (" -> file " + std::to_string(node.right));
                }
                break;
            case Node::Kind::QregDecl:
            case Node::Kind::CregDecl:
                label += " " + tok_text(node.left) + "[" + format_num(node.right) + "]";
                break;
            case Node::Kind::QregRef:
            case Node::Kind::CregRef:
                label += " " + tok_text(node.tok_index);
                if (node.right != npos) label += "[" + tok_text(node.right) + "]";
                break;
            case Node::Kind::Condition:
                label += " " + tok_text(node.tok_index) + " == " + tok_text(node.left);
                break;
            case Node::Kind::GateCall:
            case Node::Kind::Number:
            case Node::Kind::Ident:
                label += " " + tok_text(node.tok_index);
                break;
            case Node::Kind::GateHeader:
                label += " " + tok_text(node.left);
                break;
            case Node::Kind::TwoIdentList:
                label += " (" + join_tokens(node.left) + ") " + join_tokens(node.right);
                break;
            default: break;
        }
        return label + "  #" + std::to_string(index);
    }

public:
    // parser will make a tree for each file
    // another file id will be stored in Include.right
    // you can access included file through srcman->getfile(Include.right).root
    // the "root" refers to the index of Node Program of the other file that was included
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
    [[nodiscard]] inline constexpr const Node& at(size_t index) const {
        return nodes.at(index);
    }

    // only for Include Node to store file_id in node.right
    inline void set_right(size_t index, size_t value) {
        if (nodes.at(index).kind == Node::Kind::Include) [[likely]] {
            nodes.at(index).right = value;
            return;
        }
        throw std::invalid_argument("AST::set_right: node kind must be Include");
    }

    // print AST as a tree, root is the index of Node Program
    inline void tree(std::ostream& os, size_t root) const {
        if (root >= nodes.size()) return;
        std::vector<std::pair<size_t, size_t>> stack = {{root, 0}};    // (node, depth)
        std::vector<size_t> children;
        while (!stack.empty()) {
            auto [index, depth] = stack.back();
            stack.pop_back();
            os << std::string(depth * 2, ' ') << this->node_label(index) << '\n';
            children.clear();
            this->collect_children(nodes[index], children);
            // pushed in reverse order, so that the first child is printed first
            for (auto it = children.rbegin(); it != children.rend(); ++it) {
                stack.emplace_back(*it, depth + 1);
            }
        }
    }
    inline void tree(std::ostream& os) const {
        for (size_t i = 0; i < nodes.size(); ++i) {
            if (nodes[i].kind == Node::Kind::Program) this->tree(os, i);
        }
    }

    friend inline std::ostream& operator << (std::ostream& os, const AST& ast) {
        struct Row { std::string id, kind, tok, left, right, info; };
        struct Width { size_t id = 0, kind = 0, tok = 0, left = 0, right = 0; } width;
        std::vector<Row> rows;
        for (size_t i = 0; i < ast.nodes.size(); ++i) {
            const Node& node = ast.nodes[i];
            Row row;
            row.id    = "#" + std::to_string(i);
            row.kind  = std::string(Node::kind_name(node.kind));
            row.tok   = format_tok(node.tok_index);
            row.left  = "left="  + format_num(node.left);
            row.right = "right=" + format_num(node.right);
            row.info  = ast.node_info(node);
            width.id    = std::max(width.id,    row.id.size());
            width.kind  = std::max(width.kind,  row.kind.size());
            width.tok   = std::max(width.tok,   row.tok.size());
            width.left  = std::max(width.left,  row.left.size());
            width.right = std::max(width.right, row.right.size());
            rows.push_back(std::move(row));
        }
        std::ios_base::fmtflags flags(os.flags());
        const size_t gap = 2;
        os << std::left;
        for (const Row& row : rows) {
            os << std::setw(width.id    + gap) << row.id
               << std::setw(width.kind  + gap) << row.kind
               << std::setw(width.tok   + gap) << row.tok
               << std::setw(width.left  + gap) << row.left
               << std::setw(width.right + gap) << row.right
               << row.info << '\n';
        }
        // extras
        if (!ast.extras.empty()) {
            const size_t idx_width = std::to_string(ast.extras.size() - 1).length();
            os << "\nextras:\n";
            for (size_t i = 0; i < ast.extras.size(); ++i) {
                os << "  $" << std::setw(idx_width) << i << " = " << format_extra(ast.extras[i]) << '\n';
            }
        }
        os.flags(flags);
        return os;
    }
};

#endif

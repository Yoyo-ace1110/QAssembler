#ifndef YOYO_ACE1110_QASSEMBLER_PARSER_HPP
#define YOYO_ACE1110_QASSEMBLER_PARSER_HPP

#include"forward.hpp"
#include"source.hpp"
#include"vocab_type.hpp"
#include"ast.hpp"

class Parser {
private:
    // panic mode: once error occurs, this will be true
    // after a new keyword or ";" is found, quit panic mode 
    // in panic mode, error will not be recorded, and finger stops moving
    bool panic = false;
    // use a finger to point at current token
    size_t finger = npos;
    SrcFile* file = nullptr;
    // Include nodes of the file being parsed
    std::vector<size_t> includes;

    // information of every operators
    // including precedence, kind, and right_assoc
    // kind: the kind of operator: "+", "-", "*", "/", "^", negative("-")
    // right_assoc: whether the operator associate with right operand first
    // precedence: the operator whose precedence is greater associate with operand first
    struct [[nodiscard]] OpInfo {
        std::uint8_t precedence = 0;
        Node::Kind kind = Node::Kind::None; 
        bool right_assoc = false;
    };
    static constexpr std::uint8_t neg_prec = 3;
    static constexpr size_t max_expression_depth = 256;
    [[nodiscard]] static constexpr OpInfo binary_op(Token::Kind kind) {
        switch (kind) {
            case Token::Kind::Plus:   return {1, Node::Kind::Add,   false};
            case Token::Kind::Minus:  return {1, Node::Kind::Sub,   false};
            case Token::Kind::Times:  return {2, Node::Kind::Mul,   false};
            case Token::Kind::Devide: return {2, Node::Kind::Div,   false};
            case Token::Kind::Power:  return {4, Node::Kind::Power, true };
            default: return {0, Node::Kind::None,  false}; // not an operator
        }
    }

    // get token tokman[finger-1] if finger is not zero
    [[nodiscard]] inline const Token& last_token() const {
        if (finger == 0) [[unlikely]] {
            std::string msg = "cannot call last_token() when finger == 0";
            throw std::overflow_error(msg);
        }
        return (*tokman)[finger-1];
    }
    
    // get token tokman[finger]
    [[nodiscard]] inline const Token& token() const {
        return (*tokman)[finger];
    }
    
    // get this->kind()
    [[nodiscard]] inline Token::Kind kind() const {
        return this->token().kind;
    }

    // check if token is as expected, return token index or npos if error occured
    inline size_t expected(Token::Kind kind, bool shift = true) {
        if (panic) return npos;
        size_t old_finger = finger;
        // report error if kind does not match
        if (this->kind() != kind) [[unlikely]] {
            std::string_view kind1 = Token::kind_name(kind);
            std::string_view kind2 = Token::kind_name(this->kind());
            std::string msg = to_str("expected ", kind1, ", got ", kind2);
            errman->emplace_back(this->token(), msg);
            panic = true;
            return npos;
        }
        if (shift) { ++finger; }
        return old_finger;
    } 

    // parse a bit or whole reg
    inline size_t expected_ref(Node::Kind kind, bool in_body = false) {
        if (panic) return npos;
        size_t right = npos, tok_index = finger;
        bool is_qref = (kind == Node::Kind::QregRef);
        bool is_cref = (kind == Node::Kind::CregRef);
        if (!is_qref && !is_cref) [[unlikely]] {
            constexpr std::string_view msg = "In expected_ref: Node::Kind must be ";
            throw std::invalid_argument(to_str(msg, "CregRef or QregRef"));
        }
        // an identifier is required
        size_t left = this->expected(Token::Kind::Identifier);
        // it may be only a bit (if "[" appears)
        if (!panic && this->kind() == Token::Kind::LeftBracket) {
            if (in_body) {
                // inside a gate body, an argument is one qubit parameter: nothing to index
                errman->emplace_back(this->token(), "gate body arguments cannot be indexed");
                panic = true;
            }
            else {
                ++finger;
                right = this->expected(Token::Kind::nnInteger);
                this->expected(Token::Kind::RightBracket);
            }
        }
        return ASTptr->add_node(kind, tok_index, left, right);
    }

    // parse a list of qbit or whole qreg
    inline size_t expected_qref_list(bool in_body = false) {
        if (panic) return npos;
        size_t tok_index = finger;
        // ensure there are at least one ref in extra
        Extra extra = {this->expected_ref(Node::Kind::QregRef, in_body)};
        // try to scan for more ref
        // loop(scan "," and a ref)
        while (!panic && this->kind() == Token::Kind::Comma) {
            ++finger;
            extra.push_back(this->expected_ref(Node::Kind::QregRef, in_body));
        }
        size_t left = ASTptr->add_list(std::move(extra));
        return ASTptr->add_node(Node::Kind::QregRefList, tok_index, left);
    }

    // parse a expression (as a classical parameter input)
    inline size_t expected_expression(std::uint8_t min_prec = 1, size_t depth = 0) {
        size_t left = npos;
        size_t right = npos;
        if (panic) return npos;
        // limit the depth of recursive
        if (depth >= max_expression_depth) [[unlikely]] {
            std::string msg = "expression is nested too deeply";
            errman->emplace_back(this->token(), msg);
            panic = true;
            return npos;
        }
        // how does this function work?
        // find out the left operand first, then see #Second
        switch (this->kind()) {
            // strip "()" and call this function again
            case Token::Kind::LeftParen: {
                ++finger;
                size_t inner = this->expected_expression(1, depth+1);
                this->expected(Token::Kind::RightParen);
                left = inner;
                break;
            }
            // negative meaning of "-"
            case Token::Kind::Minus: {
                size_t tok_index = finger++;
                size_t operand = this->expected_expression(neg_prec, depth+1);
                left = ASTptr->add_node(Node::Kind::Neg, tok_index, operand);
                break;
            }
            // leafs
            case Token::Kind::Const_pi:  
            case Token::Kind::nnInteger: 
            case Token::Kind::RealNumber:
            case Token::Kind::Identifier: {
                // the evaluation order of arguments was not specified
                Node::Kind kind = Node::exp_leaf_kind(this->kind());
                left = ASTptr->add_node(kind, finger++);
                break;
            }
            // functions
            case Token::Kind::Func_ln:
            case Token::Kind::Func_sin:
            case Token::Kind::Func_cos:
            case Token::Kind::Func_tan:
            case Token::Kind::Func_exp:
            case Token::Kind::Func_sqrt: {
                Node::Kind kind = Node::exp_func_kind(this->kind());
                size_t tok_index = finger++;
                this->expected(Token::Kind::LeftParen);
                left = this->expected_expression(1, depth+1);
                this->expected(Token::Kind::RightParen);
                left = ASTptr->add_node(kind, tok_index, left);
                break;
            }
            // record error and return
            default: {
                constexpr std::string_view msg = "expected expression, got ";
                std::string_view got = Token::kind_name(this->kind());
                errman->emplace_back(this->token(), to_str(msg, got));
                panic = true;
                return npos;
            }
        }
        // #Second: try to associate with the binary operator on the right, and recursive
        // call again to check if there is another binary operator with greater precedence
        while (!panic) {
            // find out the current operator
            OpInfo op = binary_op(this->kind());
            // not a binary operator or low precedence -> expression ended
            if (op.kind == Node::Kind::None || op.precedence < min_prec) break;
            // move to right operand
            size_t tok_index = finger++;
            // calculate next precedence in advance
            std::uint8_t next_min = op.precedence;
            next_min += static_cast<std::uint8_t>(!op.right_assoc);
            // get the right operand recursively
            right = this->expected_expression(next_min, depth+1);
            // glue (left, binary op, right)
            left = ASTptr->add_node(op.kind, tok_index, left, right);
        }
        return left;
    }

    // parse a list of expression, may be empty ("" or "()")
    inline size_t expected_exprssion_list() {
        Extra extra;
        if (panic) return npos;
        size_t left = npos, tok_index = finger;
        Node::Kind kind = Node::Kind::ExprList;
        // #1: empty expression list without any paren
        if (this->kind() != Token::Kind::LeftParen) {
            left = ASTptr->add_list(extra);
            return ASTptr->add_node(kind, tok_index, left);
        }
        ++finger;
        // empty expression list with a pair of paren
        if (this->kind() == Token::Kind::RightParen) {
            // warn for redundant paren
            std::string msg = "empty () is redundant";
            Error::Level level = Error::Level::Warning;
            errman->emplace_back(this->token(), msg, level);
            // same as #1
            ++finger;
            left = ASTptr->add_list(extra);
            return ASTptr->add_node(kind, tok_index, left);
        }
        // first expression (required)
        extra.push_back(this->expected_expression());
        // loop { parse ", expression" }
        while (!panic && this->kind() == Token::Kind::Comma) {
            ++finger;
            extra.push_back(this->expected_expression());
        }
        // right paran at the end
        this->expected(Token::Kind::RightParen);
        return ASTptr->add_node(kind, tok_index, ASTptr->add_list(extra));
    }

    // parse an ident list, return index of the extra
    inline size_t expected_identifier_list() {
        Extra extra;
        if (panic) return npos;
        // the first identifier is required
        extra.push_back(this->expected(Token::Kind::Identifier));
        // loop { parse ", identifier" }
        while (!panic && this->kind() == Token::Kind::Comma) {
            ++finger;
            extra.push_back(this->expected(Token::Kind::Identifier));
        }
        return ASTptr->add_list(extra);
    }

    // parse two ident lists: (param1, ...) qreg1, ...
    inline size_t expected_two_identifier_list() {
        if (panic) return npos;
        size_t tok_index = finger;
        size_t left = npos, right = npos;
        Node::Kind kind = Node::Kind::TwoIdentList;
        // 1. param list
        if (this->kind() != Token::Kind::LeftParen) {
            // #1: empty param list without any paren
            left = ASTptr->add_list(Extra());
        } else {
            ++finger;
            // empty param list with a pair of paren
            if (this->kind() == Token::Kind::RightParen) {
                // warn for redundant paren
                std::string msg = "empty () is redundant";
                Error::Level level = Error::Level::Warning;
                errman->emplace_back(this->token(), msg, level);
                ++finger;
                // same as #1
                left = ASTptr->add_list(Extra());
            } else {
                left = this->expected_identifier_list();
                this->expected(Token::Kind::RightParen);
            }
        }
        // 2. qregref list
        right = this->expected_identifier_list();
        // 3. node: TwoIdentList
        return ASTptr->add_node(kind, tok_index, left, right);
    }

    // quantum operations (qop)
    // include gate call, measure, and reset
    inline size_t parse_reset() {
        size_t tok_index = finger++;
        size_t left = this->expected_ref(Node::Kind::QregRef);
        this->expected(Token::Kind::Semicolon);
        return ASTptr->add_node(Node::Kind::Reset, tok_index, left);
    }
    inline size_t parse_measure() {
        size_t tok_index = finger++;
        size_t left  = this->expected_ref(Node::Kind::QregRef);
        this->expected(Token::Kind::Arrow);
        size_t right = this->expected_ref(Node::Kind::CregRef);
        this->expected(Token::Kind::Semicolon);
        return ASTptr->add_node(Node::Kind::Measure, tok_index, left, right);
    }
    inline size_t parse_gate_call() {
        size_t tok_index = finger++;
        size_t left  = this->expected_exprssion_list();
        size_t right = this->expected_qref_list();
        this->expected(Token::Kind::Semicolon);
        return ASTptr->add_node(Node::Kind::GateCall, tok_index, left, right);
    }

    // handle qop using the three functions above
    inline size_t expected_qop() {
        if (panic) return npos;
        switch (this->kind()) {
            case Token::Kind::Reset:      return this->parse_reset();
            case Token::Kind::Measure:    return this->parse_measure();
            case Token::Kind::Identifier: return this->parse_gate_call();
            default: {
                constexpr std::string_view msg = "expected quantum operation (qop), got ";
                std::string_view got = Token::kind_name(this->kind());
                errman->emplace_back(this->token(), to_str(msg, got));
                panic = true;
                return npos;
            }
        }
    }

    // parse GateHeader: gate name + two identifier list
    inline size_t expected_gate_header() {
        if (panic) return npos;
        size_t tok_index = finger;
        size_t left  = this->expected(Token::Kind::Identifier);
        size_t right = this->expected_two_identifier_list();
        Node::Kind kind = Node::Kind::GateHeader;
        return ASTptr->add_node(kind, tok_index, left, right);
    }

    // parse gate body: { gate call or barrier }
    inline size_t parse_body_statement() {
        if (panic) return npos;
        size_t tok_index, left, right;
        if (this->kind() == Token::Kind::Barrier) {
            tok_index = finger++;
            Node::Kind kind = Node::Kind::Barrier;
            left = this->expected_qref_list(true);
            this->expected(Token::Kind::Semicolon);
            return ASTptr->add_node(kind, tok_index, left);
        }
        if (this->kind() == Token::Kind::Identifier) {
            tok_index = finger++;
            Node::Kind kind = Node::Kind::GateCall;
            left  = this->expected_exprssion_list();
            right = this->expected_qref_list(true);
            this->expected(Token::Kind::Semicolon);
            return ASTptr->add_node(kind, tok_index, left, right);
        }
        return npos;
    }
    inline size_t expected_gate_body() {
        if (panic) return npos;
        Extra extra;
        size_t left = npos;
        size_t tok_index = finger;
        Node::Kind kind = Node::Kind::GateBody;
        this->expected(Token::Kind::LeftBrace);
        // loop { parse statement}
        while (this->kind() != Token::Kind::RightBrace && this->kind() != Token::Kind::Eof) {
            if (panic) { this->recover(); continue; }
            bool is_barrier = (this->kind() == Token::Kind::Barrier);
            bool is_gate_call = (this->kind() == Token::Kind::Identifier);
            if (is_barrier || is_gate_call) extra.push_back(this->parse_body_statement());
            else {
                constexpr std::string_view msg = "expected gate operation, got ";
                std::string_view kind_name = Token::kind_name(this->kind());
                errman->emplace_back(this->token(), to_str(msg, kind_name));
                panic = true;
            }
        }
        left = ASTptr->add_list(extra);
        this->expected(Token::Kind::RightBrace);
        return ASTptr->add_node(kind, tok_index, left);
    }

    // report error for a unknown token and skip it
    inline void handle_unknown() {
        std::string_view kind = Token::kind_name(this->kind());
        std::string msg = to_str("Unknown token: ", kind); 
        errman->push_back(Error(this->token(), msg));
        // default: shift 1 token
        panic = true;
        ++finger;
    }

    // panic mode recovery
    inline void recover() {
        size_t depth = 0;
        if (!panic) return;
        while (this->kind() != Token::Kind::Eof) {
            Token::Kind kind = this->kind();
            if (kind == Token::Kind::LeftBrace) {
                ++depth;
            }
            else if (kind == Token::Kind::RightBrace) {
                if (depth == 0) break;
                --depth;
                if (depth == 0) { ++finger; break; }
            }
            else if (kind == Token::Kind::Semicolon && depth == 0) {
                ++finger;
                break;
            }
            ++finger;
        }
        panic = false;
    }

public:
    // parse a tree for each file
    inline size_t parse(SrcFile* srcfile) {
        panic = false;
        file = srcfile;
        includes.clear();
        // extra of "Program"
        Extra top_extra;
        size_t program_left;
        finger = file->tok_begin;
        // loop {parse a token, add to ast}
        while (this->kind() != Token::Kind::Eof) {
            if (panic) {
                this->recover(); 
                continue; 
            }
            // declarations
            size_t left  = npos;
            size_t right = npos;
            size_t tok_index = npos;
            // grammer cases
            if (this->kind() == Token::Kind::OpenQASM) {
                tok_index = finger++;
                left = this->expected(Token::Kind::RealNumber);
                this->expected(Token::Kind::Semicolon);
                top_extra.push_back(ASTptr->add_node(Node::Kind::OpenQASM, tok_index, left));
                continue;
            }
            if (this->kind() == Token::Kind::Include) {
                tok_index = finger++;
                left  = this->expected(Token::Kind::StringLiteral);
                this->expected(Token::Kind::Semicolon);
                size_t node = ASTptr->add_node(Node::Kind::Include, tok_index, left);
                top_extra.push_back(node);
                includes.push_back(node);
                continue;
            }
            if (this->kind() == Token::Kind::CReg) {
                tok_index = finger++;
                left  = this->expected(Token::Kind::Identifier);
                this->expected(Token::Kind::LeftBracket);
                if (this->expected(Token::Kind::nnInteger) != npos) {
                    // get creg's size
                    size_t size_of_creg = npos;
                    std::string_view sv = this->last_token().text;
                    bool overflow = convert_sv_to_u64(sv, size_of_creg);
                    if (overflow) [[unlikely]] {
                        std::string msg = "creg size out of range";
                        errman->emplace_back(this->last_token(), msg);
                    } else { right = size_of_creg; }
                    // warning: in case size_of_creg=0
                    if (size_of_creg == 0) [[unlikely]] {
                        std::string msg = "creg size is zero";
                        errman->emplace_back(this->last_token(), msg, Error::Level::Warning);
                    }
                }
                this->expected(Token::Kind::RightBracket);
                this->expected(Token::Kind::Semicolon);
                top_extra.push_back(ASTptr->add_node(Node::Kind::CregDecl, tok_index, left, right));
                continue;
            }
            if (this->kind() == Token::Kind::QReg) {
                tok_index = finger++;
                left = this->expected(Token::Kind::Identifier);
                this->expected(Token::Kind::LeftBracket);
                if (this->expected(Token::Kind::nnInteger) != npos) {
                    // get qreg's size
                    size_t size_of_qreg = npos;
                    std::string_view sv = this->last_token().text;
                    bool overflow = convert_sv_to_u64(sv, size_of_qreg);
                    if (overflow) [[unlikely]] {
                        std::string msg = "qreg size out of range";
                        errman->emplace_back(this->last_token(), msg);
                    } else { right = size_of_qreg; }
                    // warning: in case size_of_qreg=0
                    if (size_of_qreg == 0) [[unlikely]] {
                        std::string msg = "qreg size is zero";
                        errman->emplace_back(this->last_token(), msg, Error::Level::Warning);
                    }
                }
                this->expected(Token::Kind::RightBracket);
                this->expected(Token::Kind::Semicolon);
                top_extra.push_back(ASTptr->add_node(Node::Kind::QregDecl, tok_index, left, right));
                continue;
            }
            if (this->kind() == Token::Kind::Reset) {
                top_extra.push_back(this->expected_qop());
                continue;
            }
            if (this->kind() == Token::Kind::Measure) {
                top_extra.push_back(this->expected_qop());
                continue;
            }
            if (this->kind() == Token::Kind::Barrier) {
                tok_index = finger++;
                left = this->expected_qref_list();
                this->expected(Token::Kind::Semicolon);
                top_extra.push_back(ASTptr->add_node(Node::Kind::Barrier, tok_index, left));
                continue;
            }
            if (this->kind() == Token::Kind::Identifier) {
                top_extra.push_back(this->expected_qop());
                continue;
            }
            if (this->kind() == Token::Kind::If) {
                tok_index = finger++;
                this->expected(Token::Kind::LeftParen);
                size_t condition_index = finger;
                size_t creg = this->expected(Token::Kind::Identifier);
                this->expected(Token::Kind::Equal);
                size_t value = this->expected(Token::Kind::nnInteger);
                this->expected(Token::Kind::RightParen);
                left  = ASTptr->add_node(Node::Kind::Condition, condition_index, creg, value);
                right = this->expected_qop();
                top_extra.push_back(ASTptr->add_node(Node::Kind::If, tok_index, left, right));
                continue;
            }
            if (this->kind() == Token::Kind::Opaque) {
                tok_index = finger++;
                left = this->expected_gate_header();
                this->expected(Token::Kind::Semicolon);
                top_extra.push_back(ASTptr->add_node(Node::Kind::Opaque, tok_index, left));
                continue;
            }
            if (this->kind() == Token::Kind::Gate) {
                tok_index = finger++;
                left  = this->expected_gate_header();
                right = this->expected_gate_body();
                top_extra.push_back(ASTptr->add_node(Node::Kind::GateDecl, tok_index, left, right));
                continue;
            }
            // skip unknown token and report error
            if (!panic) this->handle_unknown();
        }
        program_left = ASTptr->add_list(std::move(top_extra));
        return ASTptr->add_node(Node::Kind::Program, file->tok_begin, program_left);
    }

    // access this->includes
    [[nodiscard]] inline const std::vector<size_t>& include_nodes() const {
        return includes; 
    }
};

#endif

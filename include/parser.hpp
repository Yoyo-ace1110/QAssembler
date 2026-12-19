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
    using ChildPair = std::pair<size_t, size_t>;

    // get token tokman[finger+offset]
    inline const Token& token(size_t offset = 0) const {
        return (*tokman)[finger+offset];
    }
    
    // check if token is as expected, return token index or npos if error occured
    inline size_t expected(Token::Kind kind, bool shift = true) {
        if (panic) return npos;
        size_t old_finger = finger;
        // report error if kind does not match
        if (this->token().kind != kind) [[unlikely]] {
            std::string_view kind1 = Token::kind_name(kind);
            std::string_view kind2 = Token::kind_name(this->token().kind);
            std::string msg = to_str("expected ", kind1, ", got ", kind2);
            errman->emplace_back(this->token(), msg);
            panic = true;
            return npos;
        }
        if (shift) { ++finger; }
        return old_finger;
    } 

    // parse a bit or whole reg
    inline size_t expected_ref(Node::Kind kind) {
        size_t right = npos;
        size_t tok_index = finger;
        bool is_qref = (kind == Node::Kind::QregRef);
        bool is_cref = (kind == Node::Kind::CregRef);
        if (!is_qref && !is_cref) [[unlikely]] {
            std::string msg = "In expected_ref: Node::Kind must be ";
            throw std::invalid_argument(to_str(msg, "CregRef or QregRef"));
        }
        size_t left = this->expected(Token::Kind::Identifier);
        if (this->token().kind == Token::Kind::LeftBracket) {
            ++finger;
            right = this->expected(Token::Kind::nnInteger);
            this->expected(Token::Kind::RightBracket);
        }
        return ASTptr->add_node(kind, tok_index, left, right);
    }

    // parse a list of qbit or whole qreg
    inline size_t expected_qref_list() {
        // ensure there are at least one ref in extra
        size_t first = this->expected_ref(Node::Kind::QregRef);
        Extra extra = {first};
        // try to scan for more ref
        // loop(scan "," and a ref)
        while (this->token().kind == Token::Kind::Comma) {
            ++finger;
            extra.push_back(this->expected_ref(Node::Kind::QregRef));
        }
        return ASTptr->add_list(std::move(extra));
    }

    // report error for a unknown token and skip it
    inline void handle_unknown() {
        std::string_view kind = Token::kind_name(this->token().kind);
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
        while (this->token().kind != Token::Kind::Eof) {
            Token::Kind kind = this->token().kind;
            if (kind == Token::Kind::LeftBrace) {
                ++depth;
            }
            else if (kind == Token::Kind::RightBrace) {
                if (depth == 0) break;
                --depth;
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
    inline size_t parse(SrcFile* srcfile) {
        file = srcfile;
        // extra of "Program"
        Extra top_extra;
        size_t program_left;
        finger = file->tok_begin;
        // loop {parse a token, add to ast}
        while (this->token().kind != Token::Kind::Eof) {
            if (panic) {
                this->recover(); 
                continue; 
            }
            // declarations
            size_t left  = npos;
            size_t right = npos;
            size_t tok_index = npos;
            // grammer cases
            if (this->token().kind == Token::Kind::OpenQASM) {
                tok_index = finger++;
                left = this->expected(Token::Kind::RealNumber);
                this->expected(Token::Kind::Semicolon);
                top_extra.push_back(ASTptr->add_node(Node::Kind::OpenQASM, tok_index, left));
                continue;
            }
            if (this->token().kind == Token::Kind::Include) {
                tok_index = finger++;
                left  = this->expected(Token::Kind::StringLiteral);
                this->expected(Token::Kind::Semicolon);
                top_extra.push_back(ASTptr->add_node(Node::Kind::Include, tok_index, left));
                continue;
            }
            if (this->token().kind == Token::Kind::CReg) {
                tok_index = finger++;
                left  = this->expected(Token::Kind::Identifier);
                this->expected(Token::Kind::LeftBracket);
                if (this->expected(Token::Kind::nnInteger) != npos) {
                    // get creg's size
                    size_t size_of_creg = npos;
                    std::string_view sv = this->token(-1).text;
                    bool overflow = convert_sv_to_u64(sv, size_of_creg);
                    if (overflow) [[unlikely]] {
                        std::string msg = "creg size out of range";
                        errman->emplace_back(this->token(-1), msg);
                    } else { right = size_of_creg; }
                    // warning: in case size_of_creg=0
                    if (size_of_creg == 0) [[unlikely]] {
                        std::string msg = "creg size is zero";
                        errman->emplace_back(this->token(-1), msg, Error::Level::Warning);
                    }
                }
                this->expected(Token::Kind::RightBracket);
                this->expected(Token::Kind::Semicolon);
                top_extra.push_back(ASTptr->add_node(Node::Kind::CregDecl, tok_index, left, right));
                continue;
            }
            if (this->token().kind == Token::Kind::QReg) {
                tok_index = finger++;
                left = this->expected(Token::Kind::Identifier);
                this->expected(Token::Kind::LeftBracket);
                if (this->expected(Token::Kind::nnInteger) != npos) {
                    // get qreg's size
                    size_t size_of_qreg = npos;
                    std::string_view sv = this->token(-1).text;
                    bool overflow = convert_sv_to_u64(sv, size_of_qreg);
                    if (overflow) [[unlikely]] {
                        std::string msg = "qreg size out of range";
                        errman->emplace_back(this->token(-1), msg);
                    } else { right = size_of_qreg; }
                    // warning: in case size_of_qreg=0
                    if (size_of_qreg == 0) [[unlikely]] {
                        std::string msg = "qreg size is zero";
                        errman->emplace_back(this->token(-1), msg, Error::Level::Warning);
                    }
                }
                this->expected(Token::Kind::RightBracket);
                this->expected(Token::Kind::Semicolon);
                top_extra.push_back(ASTptr->add_node(Node::Kind::QregDecl, tok_index, left, right));
                continue;
            }
            if (this->token().kind == Token::Kind::Reset) {
                tok_index = finger++;
                left = this->expected_ref(Node::Kind::QregRef);
                this->expected(Token::Kind::Semicolon);
                top_extra.push_back(ASTptr->add_node(Node::Kind::Reset, tok_index, left));
                continue;
            }
            if (this->token().kind == Token::Kind::Measure) {
                tok_index = finger++;
                left  = this->expected_ref(Node::Kind::QregRef);
                this->expected(Token::Kind::Arrow);
                right = this->expected_ref(Node::Kind::CregRef);
                this->expected(Token::Kind::Semicolon);
                top_extra.push_back(ASTptr->add_node(Node::Kind::Measure, tok_index, left, right));
                continue;
            }
            if (this->token().kind == Token::Kind::Barrier) {
                tok_index = finger++;
                left = this->expected_qref_list();
                this->expected(Token::Kind::Semicolon);
                top_extra.push_back(ASTptr->add_node(Node::Kind::Barrier, tok_index, left));
                continue;
            }
            // skip unknown token and report error
            if (!panic) this->handle_unknown();
        }
        program_left = ASTptr->add_list(std::move(top_extra));
        return ASTptr->add_node(Node::Kind::Program, file->tok_begin, program_left);
    }
};

#endif

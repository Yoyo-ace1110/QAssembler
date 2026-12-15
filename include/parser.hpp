#ifndef YOYO_ACE1110_QASSEMBLER_PARSER_HPP
#define YOYO_ACE1110_QASSEMBLER_PARSER_HPP

#include"forward.hpp"
#include"source.hpp"
#include"vocab_type.hpp"
#include"ast.hpp"

class Parser {
private:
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
        size_t old_finger = finger;
        // report error if kind does not match
        if (this->token().kind != kind) [[unlikely]] {
            std::string_view kind1 = Token::kind_name(kind);
            std::string_view kind2 = Token::kind_name(this->token().kind);
            std::string msg = to_str("expected ", kind1, ", got ", kind2);
            errman->emplace_back(this->token(), msg);
            return npos;
        }
        if (shift) { ++finger; }
        return old_finger;
    } 

    // report error for a unknown token and skip it
    inline void handle_unknown() {
        std::string_view kind = Token::kind_name(this->token().kind);
        std::string msg = to_str("Unknown token: ", kind); 
        errman->push_back(Error(this->token(), msg));
        // default: shift 1 token
        ++finger;
    }

    // parse a qbit or whole qreg
    inline size_t expected_qref() {
        size_t right = npos;
        size_t tok_index = finger;
        size_t left = this->expected(Token::Kind::Identifier);
        if (this->token().kind == Token::Kind::LeftBracket) {
            ++finger;
            right = this->expected(Token::Kind::nnInteger);
            this->expected(Token::Kind::RightBracket);
        }
        return ASTptr->add_node(Node::Kind::QregRef, tok_index, left, right);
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
            size_t tok_index;
            size_t left  = npos;
            size_t right = npos;
            // single case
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
                    // TODO: warn case (size==0)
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
                    // TODO: warn case (size==0)
                }
                this->expected(Token::Kind::RightBracket);
                this->expected(Token::Kind::Semicolon);
                top_extra.push_back(ASTptr->add_node(Node::Kind::QregDecl, tok_index, left, right));
                continue;
            }
            // double cases
            if (this->token().kind == Token::Kind::Reset) {
                tok_index = finger++;
                left = this->expected_qref();
                this->expected(Token::Kind::Semicolon);
                top_extra.push_back(ASTptr->add_node(Node::Kind::Reset, tok_index, left));
                continue;
            }
            // unknown token
            this->handle_unknown();
        }
        program_left = ASTptr->add_list(std::move(top_extra));
        return ASTptr->add_node(Node::Kind::Program, file->tok_begin, program_left);
    }
};

#endif

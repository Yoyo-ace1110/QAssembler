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
            errman->push_back(Error(this->token(), msg));
            return npos;
        }
        if (shift) { ++finger; }
        return old_finger;
    } 

    // report error for a unknown token and skip it
    inline void handle_unknown() noexcept {
        std::string_view kind = Token::kind_name(this->token().kind);
        std::string msg = to_str("Unknown token: ", kind); 
        errman->push_back(Error(this->token(), msg));
        // default: shift 1 token
        ++finger;
    }

public:
    inline void parse(SrcFile* srcfile) {
        file = srcfile;
        finger = file->tok_begin;
        // loop {parse a token, add to ast}
        while (this->token().kind != Token::Kind::Eof) {
            // OpenQASM
            if ((*tokman)[finger].kind == Token::Kind::OpenQASM) {
                size_t tok_index = finger++;
                size_t left  = this->expected(Token::Kind::RealNumber);
                size_t right = this->expected(Token::Kind::Semicolon);
                ASTptr->add_node(Node::Kind::OpenQASM, tok_index, left, right);
                continue;
            }
            // unknown token
            this->handle_unknown();
        }
    }
};

#endif

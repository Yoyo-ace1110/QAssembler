#ifndef YOYO_ACE1110_QASSEMBLER_VOCAB_TYPE_HPP
#define YOYO_ACE1110_QASSEMBLER_VOCAB_TYPE_HPP

#include"forward.hpp"
#include"source.hpp"

struct Token {
    enum class Kind : std::uint8_t {
        Invalid,
        // keywords
        OpenQASM,
        Include,
        If,
        QReg,
        CReg,
        Gate,
        Reset,
        Opaque,
        Measure,
        Barrier,
        // built-in
        Const_pi,   // pi
        Func_ln,    // ln
        Func_sin,   // sin
        Func_cos,   // cos
        Func_tan,   // tan
        Func_exp,   // exp
        Func_sqrt,  // sqrt
        // operators
        Plus,        // +
        Minus,       // -
        Times,       // *
        Devide,      // /
        Power,       // ^
        // symbols
        Arrow,          // ->
        Equal,          // ==
        Comma,          // ,
        Semicolon,      // ;
        LeftBracket,    // [
        RightBracket,   // ]
        LeftBrace,      // {
        RightBrace,     // }
        LeftParen,      // (
        RightParen,     // )
        // dynamic
        nnInteger,
        Identifier,
        RealNumber,
        StringLiteral,
        // End of file
        Eof,
    };
    
    // get the name of the kind
    [[nodiscard]] static constexpr std::string_view kind_name(Kind kind) noexcept {
        switch (kind) {
            case Kind::Invalid:       return "invalid";
            // keywords
            case Kind::OpenQASM:      return "openqasm";
            case Kind::Include:       return "include";
            case Kind::If:            return "if";
            case Kind::QReg:          return "qreg";
            case Kind::CReg:          return "creg";
            case Kind::Gate:          return "gate";
            case Kind::Reset:         return "reset";
            case Kind::Opaque:        return "opaque";
            case Kind::Measure:       return "measure";
            case Kind::Barrier:       return "barrier";
            // built-in
            case Kind::Const_pi:      return "const pi";
            case Kind::Func_ln:       return "func ln";
            case Kind::Func_sin:      return "func sin";
            case Kind::Func_cos:      return "func cos";
            case Kind::Func_tan:      return "func tan";
            case Kind::Func_exp:      return "func exp";
            case Kind::Func_sqrt:     return "func sqrt";
            // operators
            case Kind::Plus:          return "'+'";
            case Kind::Minus:         return "'-'";
            case Kind::Times:         return "'*'";
            case Kind::Devide:        return "'/'";
            case Kind::Power:         return "'^'";
            // symbols
            case Kind::Arrow:         return "'->'";
            case Kind::Equal:         return "'=='";
            case Kind::Comma:         return "','";
            case Kind::Semicolon:     return "';'";
            case Kind::LeftBracket:   return "'['";
            case Kind::RightBracket:  return "']'";
            case Kind::LeftBrace:     return "'{'";
            case Kind::RightBrace:    return "'}'";
            case Kind::LeftParen:     return "'('";
            case Kind::RightParen:    return "')'";
            // dynamic
            case Kind::nnInteger:     return "nninteger";
            case Kind::Identifier:    return "identifier";
            case Kind::RealNumber:    return "realnumber";
            case Kind::StringLiteral: return "stringliteral";
            case Kind::Eof:           return "eof";
        }
        return "invalid";
    }

    // member
    SrcLoc location;
    std::string_view text;
    Kind kind = Kind::Invalid;

    // function
    [[nodiscard]] inline constexpr size_t length() const noexcept {
        return text.size();
    }
    [[nodiscard]] inline constexpr bool is_valid() const noexcept {
        return (kind != Kind::Invalid);
    } 
    [[nodiscard]] inline constexpr bool sep_by_space() const noexcept {
        return (
            kind == Kind::OpenQASM      || 
            kind == Kind::Include       || 
            kind == Kind::If            || 
            kind == Kind::QReg          || 
            kind == Kind::CReg          || 
            kind == Kind::Reset         || 
            kind == Kind::Opaque        || 
            kind == Kind::Measure       || 
            kind == Kind::Barrier       || 
            kind == Kind::Arrow         || 
            kind == Kind::Identifier    || 
            kind == Kind::StringLiteral
        );
    }

    // operator
    friend inline std::ostream& operator << (std::ostream& os, const Token& token) {
        return (os << token.text);
    }
};

struct Error {
    // level of error
    enum class Level : std::uint8_t { Warning, Error };

    // member
    size_t length;
    SrcLoc location;
    std::string message;
    Level level = Level::Error;

    // constructor
    inline Error(const Token& token, const std::string& msg, Level lv = Level::Error) noexcept
    : length(token.length()), location(token.location), message(msg), level(lv) {}
    inline Error(const SrcLoc& srcloc, size_t len, const std::string& msg, Level lv = Level::Error) noexcept
    : length(len), location(srcloc), message(msg), level(lv) {}
    
    // operator
    friend inline std::ostream& operator << (std::ostream& os, const Error& error) {
        // store the flags before output anything to os
        std::ios_base::fmtflags os_flag(os.flags());
        const SrcFile* file = error.location.file_ptr();
        // calculate the line ranges of error
        SrcLoc begin_loc = error.location, end_loc = error.location;
        if (error.length > 0) [[likely]] { end_loc.offset += error.length-1; }
        // making the line ranges save even if tokens were modified 
        begin_loc.offset = std::min(begin_loc.offset, file->length());
        end_loc.offset   = std::min(end_loc.offset,   file->length());
        SrcCoord begin_coord(begin_loc), end_coord(end_loc);
        // prepare for padding
        size_t line_num_width = std::to_string(end_coord.row).length();
        std::string padding(line_num_width, ' ');
        // print error message
        os << "In " << begin_coord.filepath() << ": ";
        os << (error.level == Error::Level::Warning ? "warning" : "error");
        os << ": " << error.message << '\n';
        // print source code and '^' tags
        for (size_t line = begin_coord.row; line <= end_coord.row; ++line) {
            // print source code
            std::string_view line_content = file->get_line(line);
            os << std::setw(line_num_width) << line << " | " << line_content << "\n";
            // prepare for tags: only the first line or the last line may have currect tokens
            size_t start_col = (line == begin_coord.row) ? begin_coord.col : 1;
            size_t end_col   = (line == end_coord.row  ) ? end_coord.col   : line_content.length();
            if (start_col > line_content.length()) { start_col = line_content.length()+1; }
            // padding before tags were printed
            os << padding << " | ";
            for (size_t i = 1; i < start_col; ++i) {
                // padding for the \t char in source code
                if (i <= line_content.length() && line_content[i-1] == '\t') { os << '\t'; } 
                else { os << ' '; }
            }
            // print the error tags
            size_t mark_len = (end_col >= start_col) ? (end_col - start_col + 1) : 1;
            os << std::string(mark_len, '^') << "\n";
        }
        // restore the flags
        os.flags(os_flag);
        return os;
    }
};

struct ErrorManager {
private:
    inline constexpr void update_counter(Error::Level level) noexcept {
        using Level = Error::Level;
        switch (level) {
            case Level::Error  : ++error_count  ; break;
            case Level::Warning: ++warning_count; break;
        }
    }
public:
    size_t error_count = 0;
    size_t warning_count = 0;
    std::vector<Error> errors;

    // function
    [[nodiscard]] inline constexpr size_t size() const noexcept {
        return errors.size();
    }
    [[nodiscard]] bool has_error() const noexcept {
        return (error_count > 0);
    }
    inline constexpr void push_back(const Error& error) {
        this->update_counter(error.level);
        errors.push_back(error);
    }
    inline constexpr void emplace_back(
        const Token& token, 
        const std::string& msg, 
        Error::Level level = Error::Level::Error
    ) { 
        this->update_counter(level);
        errors.emplace_back(token, msg, level); 
    }
    inline constexpr void emplace_back(
        const SrcLoc& srcloc, 
        size_t len, 
        const std::string& msg, 
        Error::Level level = Error::Level::Error
    ) { 
        this->update_counter(level);
        errors.emplace_back(srcloc, len, msg, level); 
    }

    // operator
    inline constexpr Error& operator [] (size_t index) noexcept {
        return errors[index];
    }
    inline constexpr const Error& operator [] (size_t index) const noexcept {
        return errors[index];
    }
    friend inline std::ostream& operator << (std::ostream& os, const ErrorManager& error_manager) {
        for (size_t i = 0; i < error_manager.size(); i++) {
            os << error_manager[i] << "\n";
        }
        return os;
    }
};

struct TokenManager {
    std::deque<Token> tokens;
    std::deque<std::string> fixed_str;
    
    // constructor
    inline TokenManager() noexcept = default;

    // function
    [[nodiscard]] inline size_t size() const noexcept {
        return tokens.size();
    }
    inline void push_back(const Token& token) {
        tokens.push_back(token);
    }
    inline void emplace_back(const SrcLoc& srcloc, std::string_view str, Token::Kind kind_) {
        tokens.emplace_back(srcloc, str, kind_);
    }
    inline void add_fixed_token(const SrcLoc& srcloc, const std::string& str, Token::Kind kind_) {
        fixed_str.push_back(str);
        std::string_view sv = fixed_str.back();
        this->emplace_back(srcloc, sv, kind_);
    }
    
    // operator
    [[nodiscard]] inline Token& operator [] (size_t index) noexcept {
        return tokens[index];
    }
    [[nodiscard]] inline const Token& operator [] (size_t index) const noexcept {
        return tokens[index];
    }
    friend inline std::ostream& operator << (std::ostream& os, const TokenManager& token_manager) {
        for (size_t i = 0; i < token_manager.size(); i++) {
            os << token_manager[i] << "\n";
        }
        return os;
    }
};

#endif

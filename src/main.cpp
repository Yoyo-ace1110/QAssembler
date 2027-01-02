// version: OPENQASM 2.0
// Only U and CX are built-in gates
// Third-party library: see NOTICE file

#include"include/init.hpp"

namespace{ namespace filesys = std::filesystem; }

// input filename (std::string_view name), return abs path or {}
// including_file: the file where "include" statement was written
[[nodiscard]] inline static filesys::path find_include(const filesys::path& including_file, std::string_view name) {
    std::error_code ec;
    filesys::path wanted(name);
    // absolute path
    if (wanted.is_absolute()) {
        return filesys::is_regular_file(wanted, ec) ? wanted : filesys::path();
    }
    // search for wanted
    for (const filesys::path& dir : {including_file.parent_path(), get_program_dir()}) {
        filesys::path candidate = (dir/wanted); // Append one path to another
        if (filesys::is_regular_file(candidate, ec)) return candidate;
    }
    return {};
}

// find if file "target" has been processed
// return file_id if it has been processed else npos
[[nodiscard]] inline static size_t find_loaded(const filesys::path& target) {
    std::error_code ec;
    for (size_t i = 0; i < srcman->size(); ++i) {
        ec.clear();
        filesys::path path = std::string(srcman->get_path(i));
        if (filesys::equivalent(target, path, ec)) return i;
    }
    return npos;
}

// process includes, the last step of parsing every file
inline static void process_includes(size_t file_id, const std::vector<size_t>& nodes, std::vector<size_t>& pending) {
    for (size_t node : nodes) {
        // search for the file
        size_t tok_index = ASTptr->at(node).left;
        if (tok_index == npos) continue;
        const Token& token = (*tokman)[tok_index];
        filesys::path found = find_include(std::string(srcman->get_path(file_id)), token.text);
        // cannot found it -> error
        if (found.empty()) [[unlikely]] {
            std::string msg = "cannot find include file '";
            errman->emplace_back(token, to_str(msg, token.text, "'"));
            continue;
        }
        size_t id = find_loaded(found);
        // already loaded, just put file id at the right
        if (id != npos) {
            ASTptr->set_right(node, id);
            continue;
        }
        // hasn't loaded yet, try to read it
        std::ifstream ifs(found);
        if (!ifs) [[unlikely]] {
            std::string msg = "cannot open include file '";
            errman->emplace_back(token, to_str(msg, token.text, "'"));
            continue;
        }
        // add it into source manager
        std::ostringstream ss;
        ss << ifs.rdbuf();
        id = srcman->add_file(found.string(), ss.str());
        ASTptr->set_right(node, id);
        pending.push_back(id);
    }
}

int main(int argc, char* argv[]) {
    /* ----- load file -----
     * there should be two arguments
     * QAssembler.exe target.qasm
     * argv[0] is QAssembler.exe
     * argv[1] is Target.qasm
    */
    if (argc != 2) [[unlikely]] {
        std::cout << "Fatal Error: No input files\n";
        std::cout << "Usage: QAssembler <filepath>\n";
        return 1;
    }
    std::string main_path(argv[1]);
    std::ifstream main_ifs(argv[1]);
    if (!main_ifs) [[unlikely]] {
        std::cout << "Fatal Error: Cannot open file" << main_path << "\n";
        return 1;
    }
    std::ostringstream ss;  
    ss << main_ifs.rdbuf();
    
    // ----- setup managers -----
    SrcManager   source_manager;
    ErrorManager error_manager;
    TokenManager token_manager;
    AST          ast;
    // always use ptr->...
    srcman = &source_manager;
    errman = &error_manager;
    tokman = &token_manager;
    ASTptr = &ast;
    // processors
    Lexer lexer;
    Parser parser;
    Preprocessor preprocessor;

    // ----- parse every file -----
    size_t main_id = source_manager.add_file(main_path, ss.str());
    std::vector<size_t> unanalysed_file_id = {main_id};
    while (!unanalysed_file_id.empty()) {
        // get the current file and pop
        size_t current_file_id = unanalysed_file_id.back();
        SrcFile& current_file = srcman->get_file(current_file_id);
        unanalysed_file_id.pop_back();
        // Process pipeline
        preprocessor.preprocess(&current_file);
        lexer.tokenize(&current_file);
        current_file.root = parser.parse(&current_file);
        process_includes(current_file_id, parser.include_nodes(), unanalysed_file_id);
    }

    // output
    std::cout << "----- SourceManager -----\n";
    for (size_t i = 0; i < srcman->size(); i++) {
        std::cout << "File " << srcman->get_path(i) << ": ";
        std::cout << srcman->get_file(i).length() << " characters\n";
    }
    std::cout << "----- TokenManager -----\n" << (*tokman);
    std::cout << "----- ErrorManager -----\n" << (*errman);
    std::cout << "----- AST -----\n" << ast;
    std::cout << "\n----- AST tree -----\n";
    ast.tree(std::cout);
}

// g++ main.cpp -o main.exe -O3 -Wall -Wextra -g3 -std=c++20 -static -static-libgcc -static-libstdc++
// FIXME: report circular reference as an error

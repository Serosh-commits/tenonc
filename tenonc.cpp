#include<iostream>
#include<sstream>
#include<fstream>
#include<cstdlib>
#include<string>
#include<vector>

std::string g_path;
std::string g_source;

enum class TokenKind{
    Int, 
    Ident,
    NewLine,
    Eof
};

struct Token{
    TokenKind kind;
    std::string text;
    int line;
    int col;
};

struct lexer{
    std::string src;
    size_t pos = 0;
    int line = 1;
    int col = 1;
    std::vector<Token> tokens;

    char peek(size_t ahead = 0) const {
        size_t i = pos + ahead;
        if(i < src.size()){
            return src[i];
        }

        return '\0';
    }

    char advance(){
        char c = src[pos];
        pos++;
        if(c == '\n'){
            line++;
            col = 1;
        } else {
            col++;
        }

        return c;
    }

    void add(TokenKind kind, const std::string& text, int tok_line, int tok_col){
        tokens.push_back(Token{kind, text, line, col});
    }

};

[[noreturn]]void error_at(int line,int col, const std::string& message){
    std::cerr<< g_path << ":" << line <<":"<<col<<": error:"<<message<<"\n";

    size_t start = 0;
    int current = 1;

    while(current < line && start < g_source.size()){
        if (g_source[start] == '\n'){
            current++;
        }

        start++;
    }

    size_t end = g_source.find('\n', start);
    if(end == std::string::npos){
        end = g_source.size();
    }

    std::cerr<<"  "<<g_source.substr(start, end - start);
    std::cerr<<"  "<<std::string(col-1,' ')<<"\n";
    std::exit(EXIT_FAILURE);
}

std::string read_file(const std::string& path){
    std::ifstream file(path);

    if(!file){
        std::cerr<<"cannot open the file\n";
        std::exit(EXIT_FAILURE);
    }
    std::stringstream buffer;
    buffer << file.rdbuf();

    return buffer.str();
}

int main(int argc, char *argv[]){
    if(argc != 2){
        std::cerr<<"Usage: ./tenonc <input file>\n";
        return EXIT_FAILURE;
    }

    std::string path = argv[1];
    if(!path.ends_with(".tn")){
        std::cerr<<"the input file path should end with .tn\n";
        return EXIT_FAILURE;
    }
    
    g_path = path;
    g_source = read_file(g_path);
    std::cout<<g_source;
    return EXIT_SUCCESS;
}

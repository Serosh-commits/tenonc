#include<iostream>
#include<sstream>
#include<fstream>
#include<cstdlib>
#include<string>
#include<vector>
#include<algorithm>
#include<map>
#include<climits>

std::string g_path;
std::string g_source;

enum class TokenKind{
    Int, 
    Ident,
    Fn,
    Let,
    Var,
    If,
    Else,
    While,
    Return,
    True,
    False,
    LeftParen,
    RightParen,
    LBrace,
    RBrace,
    Comma,
    Colon,
    SemiColon,
    Arrow,
    Plus,
    Minus,
    Star,
    Slash,
    Percent,
    Assign,
    Eq,
    Noteq,
    Less,
    Greater,
    Greatereq,
    Lessereq,
    And,
    Or,
    Not,
    NewLine,
    Eof
};

enum class ExprKind{
    Int,
    Bool, 
    Var,
    Unary,
    Binary,
    Call,
};

const char* KIND_NAMES[] = {
    "Int", "Ident","Fn","Let","Var","If","Else","While","Return","True","False", "LeftParen", "RightParen", "LBrace", "RBrace",
    "Comma", "Colon", "SemiColon", "Arrow", "Plus", "Minus", "Star",
    "Slash", "Percent", "Assign", "Eq", "Noteq", "Less", "Greater",
    "Greatereq", "Lessereq", "And", "Or", "Not", "NewLine", "Eof"
};

const std::map<std::string, TokenKind> Keywords = {
   {"fn", TokenKind::Fn},
   {"let",TokenKind::Let},
   {"var",TokenKind::Var},
   {"if", TokenKind::If},
   {"else",TokenKind::Else},
   {"while",TokenKind::While},
   {"return",TokenKind::Return},
   {"true", TokenKind::True},
   {"false", TokenKind::False}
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
    std::cerr<<"  "<<std::string(col-1,' ')<<"^\n";
    std::exit(EXIT_FAILURE);
}

struct Token{
    TokenKind kind;
    std::string text;
    int line;
    int col;
};

struct Expr{
    ExprKind kind = ExprKind::Int;
    int line = 0;
    int col = 0;

    long long value  = 0;
    std::string name; 

    TokenKind op = TokenKind::Eof;

    Expr* left = nullptr;
    Expr* right = nullptr;
    std::vector<Expr*>args;
};

enum class StmtKind{
    Let,
    Assign,
    ExprStmt,
    Return,
    If,
    While,
    Block,
};

struct Stmt{
    StmtKind kind = StmtKind::ExprStmt;
    int line = 0;
    int col = 0;
    std::string name;
    bool is_var = false;
    std::string type_name;
    Expr* expr = nullptr;
    std::vector<Stmt*> body;
    std::vector<Stmt*> else_body;
};

struct Parser {
    std::vector<Token> tokens;
    size_t pos = 0;

    const Token& peek() const {
        return tokens[pos];
    }

    bool check(TokenKind kind) const{
        return peek().kind == kind;
    }

    Token advance() {
        Token t = tokens[pos]; 
        if(t.kind != TokenKind::Eof){
            pos++;
        }

        return t;
    }
    
    bool match(TokenKind kind){
        if(check(kind)){
            advance();
            return true;
        }

        return false;
    }

    std::string describe(const Token& t) const {
        if(t.kind == TokenKind::NewLine){
            return "end of line";
        }

        if(t.kind == TokenKind::Eof){
            return "end of the file";
        }

        return "'" + t.text + "'";
    }

    [[noreturn]] void error_here(const std::string& message){
        error_at(peek().line, peek().col, message);
    }

    Token expect(TokenKind kind, const std::string& what){
        if(!check(kind)){
            error_here("excepted" + what + ", found" + describe(peek()));
        }

        return advance();
    }

    Expr* new_expr(ExprKind kind, const Token& at){
        Expr* e = new Expr();
        e->kind = kind;
        e->line = at.line;
        e->col = at.col;
        return e;
    }

    long long parse_int(const Token& t){
        long long value = 0;
        for(char c : t.text){
            int digit = c - '0';
            if(value > (LLONG_MAX - digit) / 10){
                error_at(t.line, t.col, "the number " + t.text + "is too large for i64");
            }

            value = value * 10 + digit;
        }

        return value;
    }

    Expr* parse_primary(){
        Token t = peek();
        if(t.kind == TokenKind::Int){
            advance();
            Expr* e = new_expr(ExprKind::Int , t);
            e->value = parse_int(t);
            return e;
        }

        if(t.kind == TokenKind::True || t.kind == TokenKind::False){
            advance();
            Expr* e = new_expr(ExprKind::Bool, t);
            e->value = (t.kind == TokenKind::True) ? 1 : 0;
            return e;
        }

        if(t.kind == TokenKind::Ident){
            advance();
            if(check(TokenKind::LeftParen)){
                advance();
                Expr* call = new_expr(ExprKind::Call, t);
                call->name = t.text;
                if(!check(TokenKind::RightParen)){
                    do {
                        call->args.push_back(parse_expr());
                    } while(match(TokenKind::Comma));
                }

                expect(TokenKind::RightParen, "')' after the arguments");
                return call;
            }

            Expr* e = new_expr(ExprKind::Var, t);
            e->name = t.text;
            return e;
        }

        if(t.kind == TokenKind::LeftParen){
            advance();
            Expr* inner = parse_expr();
            expect(TokenKind::RightParen, "')'");
            return inner;
        }

        error_here("expected an expression, found" + describe(t));
    }
    
    Expr* parse_unary(){
        if(check(TokenKind::Minus) || check(TokenKind::Not)){
            Token op = advance();
            Expr* e = new_expr(ExprKind::Unary, op);
            e->op = op.kind;
            e->left = parse_unary();

            return e;
        }
        return parse_primary();
    }
    
    int precedence(TokenKind kind) const{
        switch(kind){
            case TokenKind::Or:
                return 1;
            case TokenKind::And:
                return 2;
            case TokenKind::Eq:
            case TokenKind::Noteq:
            case TokenKind::Less:
            case TokenKind::Lessereq:
            case TokenKind::Greater:
            case TokenKind::Greatereq:
                return 3;
            case TokenKind::Plus:
            case TokenKind::Minus:
                return 4;
            case TokenKind::Star:
            case TokenKind::Slash:
            case TokenKind::Percent:
                return 5;
            default:
                return 0;
        }
    }
    
    Expr* parse_expr(int min_prec = 1){
        Expr* left = parse_unary();
        while(true){
            int prec = precedence(peek().kind);
            if(prec == 0 || prec < min_prec){
                break;
            }

            Token op = advance();
            Expr* right = parse_expr(prec + 1);
            Expr* e = new_expr(ExprKind::Binary, op);
            e->op = op.kind;
            e->left = left;
            e->right = right;
            left = e;

            if(prec == 3 && precedence(peek().kind) == 3){
                error_here("comparisions can't be chained joint them with && or ||");
            }

        }
        return left;
    }
};

std::string op_text(TokenKind op){
    switch(op){
        case TokenKind::Plus:
            return "+";
        case TokenKind::Minus:
            return "-";
        case TokenKind::Star:
            return "*";
        case TokenKind::Slash:
            return "/";
        case TokenKind::Percent:
            return "%";
        case TokenKind::Eq:
            return "==";
        case TokenKind::Noteq:
            return "!=";
        case TokenKind::Less:
            return "<";
        case TokenKind::Lessereq:
            return "<=";
        case TokenKind::Greater:
            return ">";
        case TokenKind::Greatereq:
            return ">=";
        case TokenKind::And:
            return "&&";
        case TokenKind::Or:
            return "||";
        case TokenKind::Not:
            return "!";
        default:
            return "?";
    }
}

std::string expr_str(const Expr* e){
    switch(e->kind){
        case ExprKind::Int:
            return std::to_string(e->value);
        case ExprKind::Bool:
            return e->value ? "true" : "false";
        case ExprKind::Var:
            return e->name;
        case ExprKind::Unary:
            return "(" + op_text(e->op) + " " + expr_str(e->left) + ")";
        case ExprKind::Binary:
            return "(" + op_text(e->op) + " " + expr_str(e->left) + " " + expr_str(e->right) + ")";
        case ExprKind::Call:{
            std::string s = "(call" + e->name;
            for(const Expr* arg : e->args){
                s += " " + expr_str(arg);
            }
            return s + ")";
        }
            
    }

    return "?";
}

bool is_digit(char c){
    return c >= '0' && c <= '9';
}

bool is_alpha(char c){
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

bool is_alnum(char c){
    return is_alpha(c) || is_digit(c);
}

struct Lexer{
    std::string src;
    size_t pos = 0;
    int line = 1;
    int col = 1;
    int paren_depth = 0;
    std::vector<Token> tokens;

    bool ends_statement() const{
        if(tokens.empty() || paren_depth > 0){
            return false;
        }

        switch(tokens.back().kind){
            case TokenKind::Int:
            case TokenKind::Ident:
            case TokenKind::True:
            case TokenKind::False:
            case TokenKind::Return:
            case TokenKind::RBrace:
            case TokenKind::RightParen:
                return true;
            default:
                return false;
        }
    }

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

    void add_token(TokenKind kind, const std::string& text, int tok_line, int tok_col){
        tokens.push_back(Token{kind, text, tok_line, tok_col});
    }
    
    bool match(char excpected){
        if(peek() == excpected){
            advance();
            return true;
        }

        return false;
    }
    void number(int tok_line, int tok_col){
        size_t start = pos;
        
        while(is_digit(peek())){
            advance();
        }    
        
        add_token(TokenKind::Int, src.substr(start, pos - start), tok_line, tok_col);
    }    
    
    void identifier(int tok_line, int tok_col){
        size_t start = pos;

        while(is_alnum(peek())){
            advance();
        }
        
        std::string word = src.substr(start, pos - start);
        auto keyword = Keywords.find(word);
        if(keyword != Keywords.end()){
            add_token(keyword->second, word, tok_line, tok_col);
        } else {
            add_token(TokenKind::Ident, src.substr(start, pos - start), tok_line, tok_col);        
        }
    }
    
    void symbol(int tok_line, int tok_col){
        size_t start = pos;
        char c = advance();
        //by default keep the token as eof
        TokenKind kind = TokenKind::Eof;
        switch(c){
            case '(':
                kind = TokenKind::LeftParen;
                paren_depth++;
                break;
            case ')':
                kind = TokenKind::RightParen;
                paren_depth--;
                break;
            case '{':
                kind = TokenKind::LBrace;
                break;
            case '}':
                kind = TokenKind::RBrace;
                break;
            case ',':
                kind = TokenKind::Comma;
                break;
            case ';':
                kind = TokenKind::SemiColon;
                break;
            case '+':
                kind = TokenKind::Plus;
                break;
            case '*':
                kind = TokenKind::Star;
                break;
            case '/':
                kind = TokenKind::Slash;
                break;
            case '%':
                kind = TokenKind::Percent;
                break;
            case ':':
                kind = TokenKind::Colon;
                break;
            case '-':
                kind = match('>') ? TokenKind::Arrow : TokenKind::Minus;
                break;
            case '=':
                kind = match('=') ? TokenKind::Eq : TokenKind::Assign;
                break;
            case '!':
                kind = match('=') ? TokenKind::Noteq : TokenKind::Not;
                break;
            case '<':
                kind = match('=') ? TokenKind::Lessereq: TokenKind::Less;
                break;
            case '>':
                kind = match('=') ? TokenKind::Greatereq : TokenKind::Greater;
                break;
            case '&':
                //we need better diag handling for this and [no bitwise handling for now]
                if(!match('&')){
                    error_at(tok_line, tok_col, "excpected '&&'");
                }

                kind = TokenKind::And;
                break;
            case '|' :
                if(!match('|')){
                    error_at(tok_line, tok_col, "excpected '||'");
                }

                kind = TokenKind::Or;
                break;
                
            default:
                error_at(tok_line, tok_col, std::string("unexpected character ") + c + "'");
        }
       add_token(kind, src.substr(start, pos - start), tok_line, tok_col);
    }

    void run(){
        while(pos < src.size()){
            char c = peek();
            int tok_line = line;
            int tok_col = col;

            if(c == '\n'){
                advance();
                add_token(TokenKind::NewLine, "\n", tok_line, tok_col);
                continue;
            }

            if(c == ' '||  c == '\t' || c == '\r' ){    
               
                advance();
                continue;
            }
            
            if(is_digit(c)){
                number(tok_line, tok_col);
                continue;
            }
            
            if(is_alpha(c)){
                identifier(tok_line, tok_col);
                continue;
            }

            if(c == '/' && peek(1) == '/'){
                while(pos < src.size() && peek() != '\n'){
                    advance();
                }
                
                continue;
            }
            
            symbol(tok_line, tok_col);
        }

        //file whose last line has no line break still ends its last statement
        if(ends_statement()){
            add_token(TokenKind::NewLine, "", line, col);
        }
        add_token(TokenKind::Eof,"",line, col );
    }
};

std::vector<Token> lex(const std::string& src){
    Lexer lexer;
    lexer.src = src;
    lexer.run();
    return lexer.tokens;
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

void dump_tokens(const std::vector<Token>& tokens){
    for(const Token& t : tokens){
        std::cout<< t.line << ":" << t.col << "\t" <<KIND_NAMES[static_cast<int>(t.kind)];
        
        if(!t.text.empty()){
            std::cout<< "\t" << t.text;
        }
        

        std::cout<<"\n";
    }

    std::cout<<tokens.size()<<"\n";
}

int main(int argc, char *argv[]){
    
    std::string mode = "build";
    std::string path;
    for(int i = 1; i < argc; ++i){
        std::string arg = argv[i];
        if(arg == "--tokens"){
            mode = "tokens";
        } else if(arg == "--ast"){
          mode = "ast";  
        } else {
            path = arg;
        }
    }

    if(path.empty()){
        std::cerr<<"Usage : tenonc [--tokens] [--ast] <file.tn>\n";
        return EXIT_FAILURE;
    }

    if(!path.ends_with(".tn")){
        std::cerr<<"the input file path should end with .tn\n";
        return EXIT_FAILURE;
    }
    
    g_path = path;
    g_source = read_file(g_path);
    
    std::vector<Token> tokens = lex(g_source);
    if(mode == "tokens"){
        dump_tokens(tokens);
        return EXIT_SUCCESS;
    }

    Parser parser;
    parser.tokens = tokens;
    if(mode == "ast"){
        Expr* e = parser.parse_expr();
        std::cout<<expr_str(e);
        return EXIT_SUCCESS;
    }
    return EXIT_SUCCESS;
}

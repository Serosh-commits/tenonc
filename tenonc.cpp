#include<iostream>
#include<sstream>
#include<fstream>
#include<cstdlib>
#include<string>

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
    
    std::string source = read_file(path);
    
    std::cout<<source; 
    return EXIT_SUCCESS;
}

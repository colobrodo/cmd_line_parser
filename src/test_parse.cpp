#ifdef __GNUC__
#include <cxxabi.h>
#endif

#include "../include/parser.hpp"

std::string demangle(std::string const& name) {
#ifdef __GNUC__
    int status = 0;
    char* tmp = abi::__cxa_demangle(name.c_str(), 0, 0, &status);
    std::string demagled(tmp);
    free(tmp);
    return demagled;
#else
    return name;
#endif
}

template <typename T>
void info(T val) {
    std::cout << "value: " << val << "; type: " << demangle(typeid(val).name()) << std::endl;
}

template <typename T>
void test(std::string const& value) {
    info(cmd_line_parser::parse<T>(value));
}

int main(int argc, char** argv) {
    cmd_line_parser::parser parser(argc, argv);

    test<char>("a");
    test<signed char>("a");
    test<unsigned char>("a");

    test<short int>("-2423");
    test<int>("-93811");
    test<long int>("-8284239");

    test<unsigned short int>("1452");
    test<unsigned int>("1841");
    test<unsigned long int>("82757188104");

    test<float>("234.2");
    test<double>("0.11");
    test<long double>("-22.1111");

    test<bool>("true");
    test<bool>("false");

    // not supported: test<wchar_t>(parser, "c");

    return 0;
}
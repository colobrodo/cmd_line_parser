#include "../include/parser.hpp"

void configure(cmd_line_parser::parser& parser) {
    // positional arguments are supported, but the order of declaration is the same
    // order of parsing
    parser.add_positional("input_filename", "An input file name.", true);

    // optional positional parameter should all be specified after required ones
    parser.add_positional("output_filename",       // name
                          "An output file name.",  // description
                          false);                  // required positional argument

    parser.add("perc",                 // name
               "A percentage value.",  // description
               "-p",                   // shorthand
               true,                   // required argument
               false                   // not boolean option (default is false)
    );
    parser.add("num_trials", "Number of trials.", "-n", false, false);

    parser.add("sorted", "Sort output.", "--sort", false,
               true  // boolean option: a value is not expected after the shorthand
    );
    parser.add("buffered", "Buffer input.", "--buffer", false, true);

    parser.add("ram", "Amount of ram to use.", "--ram", false, false);
}

int main(int argc, char** argv) {
    // declare the parser
    cmd_line_parser::parser parser(argc, argv);
    // configure the parser
    configure(parser);

    // parse command line and return on failure
    bool success = parser.parse();
    if (!success) return 1;

    // now get some variables
    auto perc = parser.get<float>("perc");                            // deduced type is float
    auto input_filename = parser.get<std::string>("input_filename");  // deduced type is std::string
    auto output_filename =
        parser.get<std::string>("output_filename", "/tmp/");  // deduced type is std::string
    auto sorted_output = parser.get<bool>("sorted");          // deduced type is bool
    auto buffered_input = parser.get<bool>("buffered");       // deduced type is bool
    // default values can be specified via `get`
    auto ram = parser.get<size_t, cmd_line_parser::parse_big_number>(
        "ram", 999);  // deduced type is size_t

    std::cout << "perc: " << perc << std::endl;
    std::cout << "input_filename: " << input_filename << std::endl;
    std::cout << "output_filename: " << output_filename << std::endl;
    std::cout << "sorted_output: " << sorted_output << std::endl;
    std::cout << "buffered_input: " << buffered_input << std::endl;
    std::cout << "ram: " << ram << std::endl;

    try {
        auto val = parser.get<int>("bar");  // fail: no name 'bar' was specified
        (void)val;                          // shut up, compiler!
    } catch (std::runtime_error const& e) {
        std::cerr << e.what() << std::endl;
        return 1;
    }
    return 0;
}
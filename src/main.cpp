#include <cstdlib>
#include <filesystem>
#include <print>
#include <string>
#include <string_view>

import goal.net   ;
import goal.scrape;

using namespace std;
using namespace std::literals;

namespace fs = std::filesystem;

auto main() -> int
{
    const auto base       = "https://goalkicker.com/"sv;
    const auto output_dir = fs::path{ "pdfs" };

    goal::net::client client {
        goal::net::opts {
            .user_agent = "Mozilla/5.0 (compatible; goalcraper/1.0)"s,
            .verify_ssl = false,
        }
    };

    auto html = client.get( base );
    if ( html.empty() ) {
        println( stderr, "GET {} failed: {}", base, client.error() );
        return EXIT_FAILURE;
    }

    fs::create_directories( output_dir );

    auto books = goal::scrape::parse_index( html, base, output_dir );
    if ( books.empty() ) {
        println( stderr, "no books found" );
        return EXIT_FAILURE;
    }

    println( "{} books found", books.size() );

    for ( const auto &[name, output ] : books )
        if ( client.download( name, output ) )
            println( "{} -> {} [ok]", name, output.string() );
        else
            println( stderr, "{} -> {} [failed: {}]", name, output.string(), client.error() );
}


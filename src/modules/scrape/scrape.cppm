module;

#include <filesystem>
#include <format>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// ---------------------------------------------------------------------------------------------- //
                                      export module goal.scrape;
// ---------------------------------------------------------------------------------------------- //

import goal.html;

using namespace std;

namespace fs = std::filesystem;

export namespace goal::scrape
{
    struct book
    {
        string   pdf  ; // direct download URL
        fs::path local; // local output path as filesystem::path
    };

    // Direct download URL for a goalkicker book link.
    // Goalkicker hrefs are relative and always contain "Book";
    // links that do not match are skipped rather than mangled.
    inline auto pdf_url( string_view href, string_view base ) -> string
    {
        auto pos = href.find( "Book" );
        if ( pos == string_view::npos )
            return {};
        return format( "{}{}{}NotesForProfessionals.pdf",
                        base, href, href.substr( 0, pos ) );
    }

    // Local path where a download is stored.
    inline auto local_name( string_view pdf, const fs::path& output_dir = "pdfs" ) -> fs::path
    {
        auto pos = pdf.rfind( '/' );
        auto file_name = ( pos != string_view::npos ) ? pdf.substr( pos + 1 ) : pdf;
        return output_dir / file_name;
    }

    // Parse the goalkicker index page into the list of downloadable books.
    inline auto parse_index( string_view html, string_view base, const fs::path& output_dir = "pdfs" ) -> vector<book>
    {
        using goal::html::document;
        using goal::html::node    ;
        using goal::html::query   ;
        using goal::html::operator""_xml;

        auto dom = document { html };

        if ( not dom )
            return {};

        constexpr auto expr = R"(
            //div[contains(concat(' ', normalize-space(@class), ' '), ' bookContainer ')
                and contains(concat(' ', normalize-space(@class), ' '), ' grow ')]
            /a[@href]
        )"_xml;

        return query( dom, expr )
            | views::transform([] ( const node& node ) { return node.attr( "href" ); } )
            | views::filter   ([] ( string_view href ) { return not href.empty()   ; } )
            | views::transform([&]( string_view href )
                {
                    auto pdf   = pdf_url( href, base );
                    auto local = local_name( pdf, output_dir );
                    return book {
                        std::move( pdf   ),
                        std::move( local )
                    };
                })
            | views::filter   ([] ( const book& book ) { return not book.pdf.empty(); } )
            | ranges::to<vector<book>>();
    }
}


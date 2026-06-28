#include <print>
#include <fstream>
#include <vector>
#include <memory>
#include <string>
#include <ranges>
#include <memory>
#include <array>

#include <curl/curl.h>
#include <libxml/HTMLparser.h>
#include <libxml/xpath.h>

import lbyte.stx;

using namespace std; // Just because is a small script
using namespace std::literals;
using namespace lbyte::stx;

// TYPES AND HELPERS ---------------------------------------------------------------------------
using XPathContextPtr = unique_ptr<xmlXPathContext, decltype( &xmlXPathFreeContext )>;
using XPathObjectPtr  = unique_ptr<xmlXPathObject , decltype( &xmlXPathFreeObject  )>;
using CurlPtr         = unique_ptr<CURL           , decltype( &curl_easy_cleanup   )>;
using XmlCharPtr      = unique_ptr<xmlChar        , decltype(  xmlFree             )>;

namespace details
{
    template <ct::fixed_string Str>
    struct xml_storage {
        static constexpr auto buf = []{
            constexpr auto formatted = ct::str<
                Str,
                ct::fmt::strip,
                ct::fmt::trim_left,
                ct::fmt::replace_all<"\n", " ">
            >;

            std::array<xmlChar, formatted.size() + 1> out{};
            std::copy_n(formatted.data(), formatted.size(), out.data());
            return out;
        }();
    };

}

template <ct::fixed_string Str>
consteval const xmlChar* operator""_xml() {
    return details::xml_storage<Str>::buf.data();
}

// CONSTANT ------------------------------------------------------------------------------------
const auto USER_AGENT = "Mozilla/5.0 (compatible; goalcraper/1.0.1)"sv;
const auto BASE_URL   = "https://goalkicker.com/"sv                   ;

// PROTOTYPES ----------------------------------------------------------------------------------
auto get_request           ( const string&   url         ) -> string;
auto make_doc              ( const string&   html        ) -> unique_ptr<xmlDoc, void(*)( xmlDocPtr )>;
auto extract_href_location ( const xmlDocPtr doc         ) -> string;
auto download_file         ( const string&   url,
                             const string&   output_path ) -> bool;

// BEGIN ---------------------------------------------------------------------------------------
auto main() -> int
{
    struct CurlGlobalGuard {
         CurlGlobalGuard() { curl_global_init( CURL_GLOBAL_ALL ); }
        ~CurlGlobalGuard() { curl_global_cleanup(); }
    } curl_guard;

    auto html_document = get_request( BASE_URL );

    auto doc = make_doc( html_document );
    if ( not doc ) {
        println( stderr, "Failed to parse HTML from base URL" );
        return 1;
    }

    const xmlChar* xpath_books = R"(
        //div[contains(concat(' ', normalize-space(@class), ' '), ' bookContainer ')
            and contains(concat(' ', normalize-space(@class), ' '), ' grow ')]
        /a[@href]
    )"_xml;

    auto context = XPathContextPtr{ xmlXPathNewContext( doc.get() ), xmlXPathFreeContext };
    if ( not context ) {
        println( stderr, "Failed to create XPath context" );
        return 1;
    }

    auto elements = XPathObjectPtr{
        xmlXPathEvalExpression( xpath_books , context.get() ),
        xmlXPathFreeObject
    };

    vector<string> all_href;

    if (    elements
        and elements->nodesetval
        and elements->nodesetval->nodeNr > 0
    ) {
        auto nodes = span {
            elements->nodesetval->nodeTab,
            scast<size_t>( elements->nodesetval->nodeNr )
        };

        all_href = nodes
            | views::transform([]( xmlNodePtr node ) -> string {
                    auto href = XmlCharPtr { xmlGetProp( node, "href"_xml ), xmlFree };
                    if ( not href ) return {};

                    auto url = string { rcast<const char*>( href.get() ) };
                    if ( url.empty() ) return {};

                    auto pos_prefix { url.find("Book") };
                    return format( "{}{}{}NotesForProfessionals.pdf",
                            BASE_URL,
                            url,
                            url.substr( 0, pos_prefix)
                        );
                })
            | views::filter([]( const string& href ) { return not href.empty(); })
            | ranges::to<vector<string>>();
    }

    auto output_file =  ofstream{ "links.txt", ios::trunc };

    for ( auto &href : all_href ) {

        println("Processing URL: {}", href );
        auto pdf_path = string{ "pdfs" + href.substr( href.rfind( '/' ) ) }; // pdfs/<name.pdf>

        println( "{} -> {}", href, pdf_path );

        if ( not download_file( href, pdf_path ))
            println( stderr, "\t-> Failed to download", href );
        else
            println("\t-> SAVE");
    }

    return EXIT_SUCCESS;
}


// DEFINITIONS ---------------------------------------------------------------------------------
auto get_request( const std::string &url ) -> string
{

    CurlPtr curl   { curl_easy_init(), curl_easy_cleanup };
    string  result {};

    if ( not curl ) return {};

    curl_easy_setopt( curl.get(), CURLOPT_USERAGENT     , USER_AGENT.data()  );
    curl_easy_setopt( curl.get(), CURLOPT_SSL_VERIFYPEER, 0L                 );
    curl_easy_setopt( curl.get(), CURLOPT_URL           , url.c_str()        );
    curl_easy_setopt( curl.get(), CURLOPT_WRITEDATA     , &result            );
    curl_easy_setopt( curl.get(), CURLOPT_WRITEFUNCTION ,
        +[]( char* contents, size_t size, size_t nmemb, string *response ) {
            response->append( contents, size * nmemb );
            return size * nmemb;
    });

    if ( curl_easy_perform( curl.get() ) != CURLE_OK)
        return {};

    return result;
}


auto make_doc( const string& html ) -> unique_ptr<xmlDoc, void(*)( xmlDocPtr )>
{
    htmlDocPtr doc { htmlReadMemory (
        html.c_str(),
        scast<int>( html.size() ),
        nullptr,
        nullptr,
        HTML_PARSE_NOERROR | HTML_PARSE_NOWARNING
    )};

    return { doc, xmlFreeDoc };
}


auto download_file ( const string& url, const string& output_path ) -> bool
{
    auto curl = CurlPtr{ curl_easy_init(), curl_easy_cleanup };
    if ( not curl ) return false;

    auto file = ofstream{ output_path, ios::binary };
    if ( not file.is_open() ) return false;

    curl_easy_setopt( curl.get(), CURLOPT_USERAGENT    , USER_AGENT.data() );
    curl_easy_setopt( curl.get(), CURLOPT_URL          , url.c_str()       );
    curl_easy_setopt( curl.get(), CURLOPT_WRITEDATA    , &file             );
    curl_easy_setopt( curl.get(), CURLOPT_WRITEFUNCTION,
        +[]( const char *ptr, size_t size, size_t nmemb, ofstream *file ) {
            auto count = scast<streamsize>( size * nmemb );
            file->write( ptr, count );
            return count;
        });

    const auto res = curl_easy_perform( curl.get() );
    return res == CURLE_OK;
}


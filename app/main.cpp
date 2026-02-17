#include <print>
#include <fstream>
#include <vector>
#include <memory>
#include <string>
#include <ranges>
#include <memory>

#include <curl/curl.h>
#include <libxml/HTMLparser.h>
#include <libxml/xpath.h>

using namespace std; // Just because is a small script

// TYPES AND HELPERS ---------------------------------------------------------------------------
using XPathContextPtr = unique_ptr<xmlXPathContext, decltype( &xmlXPathFreeContext )>;
using XPathObjectPtr  = unique_ptr<xmlXPathObject,  decltype( &xmlXPathFreeObject  )>;
using CurlPtr         = unique_ptr<CURL, void(*)( void* )>;

template<class Type> inline
Type rcast( auto value ) noexcept {
    return reinterpret_cast<Type>( value );
}

template<class Type> inline
constexpr Type scast( auto value ) noexcept {
    return static_cast<Type>( value );
}

const xmlChar* operator""_xml( const char* str, size_t ) {
    return rcast<const xmlChar*>( str );
}


// CONSTANT ------------------------------------------------------------------------------------
const string USER_AGENT { "Mozilla/5.0 (compatible; cpp-downloader/1.0)" };
const string BASE_URL   { "https://goalkicker.com/"                      };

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

    vector<string> all_href {};
    string html_document { get_request( BASE_URL )};

    auto doc { make_doc( html_document ) };
    if ( not doc ) {
        println( stderr, "Failed to parse HTML from base URL" );
        return 1;
    }

    const xmlChar* xpath_books {
        R"(
            //div[contains(concat(' ', normalize-space(@class), ' '), ' bookContainer ')
              and contains(concat(' ', normalize-space(@class), ' '), ' grow ')]
            /a[@href]
        )"_xml
    };

    XPathContextPtr context { xmlXPathNewContext( doc.get() ), xmlXPathFreeContext };
    if ( not context ) {
        println( stderr, "Failed to create XPath context" );
        return 1;
    }

    XPathObjectPtr elements { xmlXPathEvalExpression( xpath_books , context.get() ), xmlXPathFreeObject };

    if (    elements
        and elements->nodesetval
        and elements->nodesetval->nodeNr > 0
    ) {
        span nodes {
            elements->nodesetval->nodeTab,
            scast<size_t>( elements->nodesetval->nodeNr )
        };

        all_href = nodes
            | views::transform([]( xmlNodePtr node ) -> string {
                    xmlChar* href { xmlGetProp( node, rcast<const xmlChar*>("href")) };
                    if ( not href ) return {};

                    string url { rcast<const char*>( href ) };

                    xmlFree( href );
                    return url;
                })
            | views::filter   ([ ]( const string& url ) { return not url.empty(); })
            | views::transform([&]( string url ) {
                    if ( not url.starts_with( "http" ))
                        return string{ BASE_URL } + url;

                    return url;
                })
            | ranges::to<vector<string>>();
    }

    ofstream output_file { "links.txt", ios::trunc };

    for ( auto &href : all_href) {
        html_document = get_request( href );
        doc = make_doc(html_document);

        if ( not doc ) {
            println(stderr, "Failed to parse HTML for {}", href);
            continue;
        }

        string redirected_path { extract_href_location( doc.get() ) };
        if ( not redirected_path.empty() ) href += redirected_path;

        println( "{} -> {}", href, redirected_path );
        println( output_file, "{}", href );

        if ( not download_file( href, redirected_path ))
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

    curl_easy_setopt( curl.get(), CURLOPT_USERAGENT     , USER_AGENT.c_str() );
    curl_easy_setopt( curl.get(), CURLOPT_SSL_VERIFYPEER, 0L                 );
    curl_easy_setopt( curl.get(), CURLOPT_URL           , url.c_str()        );
    curl_easy_setopt( curl.get(), CURLOPT_WRITEDATA     , &result            );
    curl_easy_setopt( curl.get(), CURLOPT_WRITEFUNCTION ,
        +[]( char* contents, size_t size, size_t nmemb, string *response ) {
            response->append( contents, size * nmemb );
            return size * nmemb;
    });

    if ( curl_easy_perform( curl.get()) != CURLE_OK)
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


auto extract_href_location( const xmlDocPtr doc ) -> string
{
    const xmlChar* xpath_expr {
        R"(
            substring-before(
                substring-after(
                    (//*[@id='footer']//button[starts-with(@onclick, "location.href=")])[1]/@onclick,
                    "location.href='"
                ),
                "'"
            )
        )"_xml
    };

    XPathContextPtr context { xmlXPathNewContext( doc ), xmlXPathFreeContext };
    if ( not context ) return {};

    XPathObjectPtr eval { xmlXPathEvalExpression( xpath_expr, context.get() ), xmlXPathFreeObject };

    if ( eval and eval->type == XPATH_STRING and eval->stringval ) {
        return rcast<const char*>( eval->stringval );
    }

    return {};
}


auto download_file ( const string& url, const string& output_path ) -> bool
{
    CurlPtr curl { curl_easy_init(), curl_easy_cleanup };

    if ( not curl ) return false;

    ofstream file { output_path.c_str(), ios::binary };
    if ( not file.is_open() ) return false;

    curl_easy_setopt( curl.get(), CURLOPT_USERAGENT    , USER_AGENT.c_str() );
    curl_easy_setopt( curl.get(), CURLOPT_URL          , url.c_str()        );
    curl_easy_setopt( curl.get(), CURLOPT_WRITEDATA    , &file              );
    curl_easy_setopt( curl.get(), CURLOPT_WRITEFUNCTION,
        +[]( const char *ptr, size_t size, size_t nmemb, ofstream *file ) {
            auto count = scast<streamsize>( size * nmemb );
            file->write( ptr, count );
            return count;
        });


    CURLcode res { curl_easy_perform( curl.get() )};

    file.close();

    return ( res == CURLE_OK );
}

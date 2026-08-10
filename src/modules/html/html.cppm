module;

#include <libxml/HTMLparser.h>
#include <libxml/xpath.h>

#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include <ranges>

// ---------------------------------------------------------------------------------------------- //
                                      export module goal.html;
// ---------------------------------------------------------------------------------------------- //

import lbyte.stx.ct;
import lbyte.stx.core;

using namespace std;
using namespace lbyte::stx;

export namespace goal::html
{
    class node;
    class document;

    template <ct::fixed_string Str>
    consteval const xmlChar* operator""_xml()
    {
        constexpr auto formatted_str = ct::str<Str, xmlChar,
            ct::fmt::strip,
            ct::fmt::trim_left,
            ct::fmt::replace_all<"\n", " ">>;
        return formatted_str.data();
    }

    class node
    {
        public:
            node() = default;

            [[nodiscard]]
            auto attr( string attr_name ) const -> string
            {
                if ( not raw_node or attr_name.empty() ) return {};

                auto attr_val = unique_ptr<xmlChar, decltype(xmlFree)>{
                    xmlGetProp(
                        raw_node,
                        rcast<const xmlChar*>(attr_name.c_str())
                    ),
                    xmlFree
                };

                if ( not attr_val )
                    return {};

                return {
                    rcast<const char*>(attr_val.get())
                };
            }

            [[nodiscard]]
            auto text() const -> string
            {
                if ( not raw_node )
                    return {};

                auto text_content = unique_ptr<xmlChar, decltype(xmlFree)>{
                    xmlNodeGetContent( raw_node ), xmlFree
                };

                if ( not text_content )
                    return {};

                return {
                    rcast<const char*>(text_content.get())
                };
            }

        private:
            explicit node( xmlNodePtr node_handle ) : raw_node{ node_handle } {}

            xmlNodePtr raw_node = nullptr;

            friend class document;
            friend auto query( const document& html_doc, const xmlChar* expression ) -> vector<node>;
    };

    class document
    {
        public:
            document() = default;

            explicit document( string_view html_content )
                : native_doc {
                        htmlReadMemory(
                            html_content.data(),
                            scast<i32>(html_content.size()),
                            nullptr,
                            nullptr,
                            HTML_PARSE_NOERROR | HTML_PARSE_NOWARNING
                        ),
                        &xmlFreeDoc
                    }
            {}

            document( document&& ) noexcept            = default;
            document& operator=( document&& ) noexcept = default;

            document( const document& )                = delete;
            document& operator=( const document& )     = delete;

            [[nodiscard]]
            explicit operator bool() const noexcept {
                return native_doc != nullptr;
            }

        private:
            using xml_doc_handle = unique_ptr<xmlDoc, void(*)(xmlDoc*)>;
            xml_doc_handle native_doc { nullptr, &xmlFreeDoc };

            friend auto query( const document& html_doc, const xmlChar* expression ) -> vector<node>;
    };

    inline auto query( const document& html_doc, const xmlChar* expression ) -> vector<node>
    {
        if ( not html_doc or not expression )
            return {};

        auto xpath_ctx = unique_ptr<xmlXPathContext, decltype(&xmlXPathFreeContext)>{
            xmlXPathNewContext(
                html_doc.native_doc.get()
            ),
            &xmlXPathFreeContext
        };

        if ( not xpath_ctx ) return {};

        auto eval_result = unique_ptr<xmlXPathObject, decltype(&xmlXPathFreeObject)>{
            xmlXPathEvalExpression(
                expression,
                xpath_ctx.get()
            ),
            &xmlXPathFreeObject
        };

        if ( not eval_result or not eval_result->nodesetval )
            return {};

        auto& node_set = *eval_result->nodesetval;
        if ( node_set.nodeNr <= 0 or not node_set.nodeTab )
            return {};

        return span{ node_set.nodeTab, scast<size_t>( node_set.nodeNr ) }
            | views::transform([]( xmlNodePtr raw_xml_node ) { return node{ raw_xml_node }; })
            | ranges::to<vector<node>>();
    }
}


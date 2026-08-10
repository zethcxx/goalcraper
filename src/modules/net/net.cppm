module;

#include <cpr/cpr.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <string_view>
#include <utility>

// ---------------------------------------------------------------------------------------------- //
                                      export module goal.net;
// ---------------------------------------------------------------------------------------------- //

import lbyte.stx.core;

using namespace std;
using namespace lbyte::stx;

namespace fs = std::filesystem;

export namespace goal::net
{
    struct opts
    {
        string user_agent = "goalcraper/1.0";
        i64    timeout_s  = 30;
        bool   verify_ssl = true;
    };

    class client
    {
        public:
            // -- Constructors ---------------------------------------------------------------------
            explicit client( opts cfg_ = {} )
              : cfg    { std::move( cfg_ )                }
              , session{ std::make_unique<cpr::Session>() }
            {
                session->SetUserAgent( cpr::UserAgent{ cfg.user_agent                   } );
                session->SetTimeout  ( cpr::Timeout  { chrono::seconds( cfg.timeout_s ) } );
                session->SetVerifySsl( cpr::VerifySsl{ cfg.verify_ssl                   } );
            }

            // Move constructor and assignment work automatically via unique_ptr!
            client( client&& ) noexcept            = default;
            client& operator=( client&& ) noexcept = default;

            client( const client& )            = delete;
            client& operator=( const client& ) = delete;

            // -- Destructors ----------------------------------------------------------------------
            ~client() = default;

            // -- Methods --------------------------------------------------------------------------
            auto get( string_view url ) -> string
            {
                if ( not session ) return {};

                session->SetUrl( cpr::Url{ url } );

                cpr::Response res = session->Get();
                last_err = res.error;

                if ( res.status_code != 200 or res.error )
                    return {};

                return res.text;
            }

            auto download( string_view url, const fs::path& path ) -> bool
            {
                if ( not session ) return false;

                auto temp_path = path;
                temp_path += ".part";

                ofstream file{ temp_path, ios::binary };

                if ( not file.is_open() )
                    return false;

                session->SetUrl( cpr::Url{ url } );

                cpr::Response res = session->Download( file );
                last_err = res.error;

                file.close();

                if ( res.status_code != 200 or res.error )
                {
                    fs::remove( temp_path );
                    return false;
                }

                fs::rename( temp_path, path );
                return true;
            }

            [[nodiscard]]
            auto bad() const noexcept -> bool
            {
                return session == nullptr or static_cast<bool>( last_err );
            }

            [[nodiscard]]
            auto error() const noexcept -> string_view
            {
                return last_err.message;
            }

        private:
            // -- members --------------------------------------------------------------------------
            opts                          cfg     ;
            std::unique_ptr<cpr::Session> session ;
            cpr::Error                    last_err;
    };
}


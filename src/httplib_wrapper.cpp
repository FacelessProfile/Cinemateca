#define CPPHTTPLIB_OPENSSL_SUPPORT
#include "httplib.h"

namespace httplib {
    namespace detail {
        void ssl_init_wrapper() {
            SSL_library_init();
            SSL_load_error_strings();
            OpenSSL_add_all_algorithms();
        }
    }
}
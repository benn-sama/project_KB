#ifndef CONNECT_TYPE_HPP
#define CONNECT_TYPE_HPP

#include <cstdlib>
#include <memory>
#include <stdexcept>
#include <vector>

#include <openssl/evp.h>
#include <openssl/pem.h>
#include <openssl/bio.h>

using PKey = std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)>;
using Bio = std::unique_ptr<BIO, decltype(&BIO_free)>;
using Signature = std::vector<unsigned char>;

Signature   sign_api_key(const std::string& api_key, const std::string& secret_key_pem);
PKey        load_private_key(const std::string& pem); // loads api key
std::string sign(EVP_PKEY* private_key,const std::string& message); // use this
Signature   sign(EVP_PKEY* private_key, const std::vector<unsigned char>& message);
std::string base64_encode(const std::vector<unsigned char>& data);
#endif
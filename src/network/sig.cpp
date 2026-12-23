#include "network/sig.hpp"

// build signed key with message
Signature sign(EVP_PKEY* private_key, const std::vector<unsigned char>& message) {
    if (private_key == nullptr ||
        EVP_PKEY_id(private_key) != EVP_PKEY_ED25519) {
            throw std::runtime_error("Invalid Ed25519 private key");
        }

    using MdCtx = std::unique_ptr<
    EVP_MD_CTX,
    decltype(&EVP_MD_CTX_free)
    >;
    
    MdCtx ctx(EVP_MD_CTX_new(), EVP_MD_CTX_free);

    if (!ctx) {
        throw std::runtime_error("Failed to allocate context");
    }
    
    if (EVP_DigestSignInit(
        ctx.get(),
        nullptr,
        nullptr,
        nullptr,
        private_key
    ) != 1) {
        throw std::runtime_error("Signing initialization failed");
    }
    
    size_t signature_size = 0;
    
    if (EVP_DigestSign(
        ctx.get(),
        nullptr,
        &signature_size,
        message.data(),
        message.size()
    ) != 1) {
        throw std::runtime_error("Failed to determine signature size");
    }
    
    Signature signature(signature_size);
    
    if (EVP_DigestSign(
        ctx.get(),
        signature.data(),
        &signature_size,
        message.data(),
        message.size()
    ) != 1) {
        throw std::runtime_error("Signing failed");
    }
    
    signature.resize(signature_size);
    
    return signature;
}

PKey load_private_key(const std::string& pem) {
    Bio bio(
        BIO_new_mem_buf(pem.data(), static_cast<int>(pem.size())),
        BIO_free
    );

    if (!bio) {
        throw std::runtime_error("Failed to create BIO");
    }

    PKey key(
        PEM_read_bio_PrivateKey(bio.get(), nullptr, nullptr, nullptr),
        EVP_PKEY_free
    );

    if (!key) {
        throw std::runtime_error("Failed to load private key");
    }

    if (EVP_PKEY_id(key.get()) != EVP_PKEY_ED25519) {
        throw std::runtime_error("Private key is not Ed25519");
    }

    return key;
}

Signature sign_api_key(
    const std::string& api_key,
    const std::string& secret_key_pem
) {
    PKey private_key = load_private_key(secret_key_pem);

    std::vector<unsigned char> message(
        api_key.begin(),
        api_key.end()
    );

    return sign(private_key.get(), message);
}



std::string sign(
    EVP_PKEY* private_key,
    const std::string& message
) {
    if (private_key == nullptr ||
        EVP_PKEY_id(private_key) != EVP_PKEY_ED25519) {
        throw std::runtime_error("Invalid Ed25519 private key");
    }

    using MdCtx = std::unique_ptr<
        EVP_MD_CTX,
        decltype(&EVP_MD_CTX_free)
    >;

    MdCtx ctx(EVP_MD_CTX_new(), EVP_MD_CTX_free);

    if (!ctx) {
        throw std::runtime_error("Failed to allocate context");
    }

    if (EVP_DigestSignInit(
        ctx.get(),
        nullptr,
        nullptr,
        nullptr,
        private_key
    ) != 1) {
        throw std::runtime_error("Signing initialization failed");
    }

    size_t signature_size = 0;

    if (EVP_DigestSign(
        ctx.get(),
        nullptr,
        &signature_size,
        reinterpret_cast<const unsigned char*>(message.data()),
        message.size()
    ) != 1) {
        throw std::runtime_error("Failed to determine signature size");
    }

    std::vector<unsigned char> signature(signature_size);

    if (EVP_DigestSign(
        ctx.get(),
        signature.data(),
        &signature_size,
        reinterpret_cast<const unsigned char*>(message.data()),
        message.size()
    ) != 1) {
        throw std::runtime_error("Signing failed");
    }

    signature.resize(signature_size);

    // Base64 encode the binary signature.
    return base64_encode(signature);
}

std::string base64_encode(const std::vector<unsigned char>& data) {
    if (data.empty()) {
        return {};
    }

    std::string encoded(4 * ((data.size() + 2) / 3), '\0');

    int encoded_size = EVP_EncodeBlock(
        reinterpret_cast<unsigned char*>(encoded.data()),
        data.data(),
        static_cast<int>(data.size())
    );

    if (encoded_size < 0) {
        throw std::runtime_error("Base64 encoding failed");
    }

    encoded.resize(encoded_size);

    return encoded;
}
#pragma once

#include <string>
#include <cstdint>

// Компактная реализация SHA-256 (FIPS 180-4).
// Используется для хеширования паролей: hash = SHA256(password + salt).
namespace Sha256 {

// Возвращает hex-строку длиной 64 символа.
std::string hash(const std::string& input);

// Генерирует случайную соль — 16 байт в hex (32 символа).
std::string generateSalt();

// Хеширует "password + salt".
std::string hashWithSalt(const std::string& password, const std::string& salt);

} // namespace Sha256
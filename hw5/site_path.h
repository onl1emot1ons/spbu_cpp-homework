#pragma once
#include <algorithm>
#include <filesystem>
#include <string>

namespace fs = std::filesystem;

inline bool is_inside_root(const fs::path& root, const fs::path& file) {
    // Сравниваем имена папок по порядку: www и www_other — разные папки.
    return std::mismatch(root.begin(), root.end(), file.begin(), file.end()).first == root.end();
}

inline fs::path site_file(const fs::path& root, std::string target) {
    target = target.substr(0, target.find('?'));  // Параметры после ? не входят в имя файла.
    if (target == "/") target = "/index.html";
    if (target.empty() || target.front() != '/') return {};
    const fs::path relative = target.substr(1);
    if (relative.has_root_path() || target.find(':') != std::string::npos) return {};

    std::error_code ec;
    const fs::path file = fs::canonical(root / relative, ec);  // Разрешаем .. и ссылки; файл должен существовать.
    if (ec || !is_inside_root(root, file) || !fs::is_regular_file(file, ec)) return {};
    return file;
}

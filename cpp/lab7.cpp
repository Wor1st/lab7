#include <algorithm>
#include <cctype>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <regex>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

using CodePoint = std::uint32_t;

std::vector<CodePoint> decode_utf8(const std::string& text) {
    std::vector<CodePoint> result;
    for (std::size_t i = 0; i < text.size();) {
        const auto first = static_cast<unsigned char>(text[i]);
        CodePoint value = 0xFFFD;
        std::size_t length = 1;
        if (first < 0x80) {
            value = first;
        } else if ((first & 0xE0) == 0xC0 && i + 1 < text.size()) {
            value = ((first & 0x1F) << 6) |
                    (static_cast<unsigned char>(text[i + 1]) & 0x3F);
            length = 2;
        } else if ((first & 0xF0) == 0xE0 && i + 2 < text.size()) {
            value = ((first & 0x0F) << 12) |
                    ((static_cast<unsigned char>(text[i + 1]) & 0x3F) << 6) |
                    (static_cast<unsigned char>(text[i + 2]) & 0x3F);
            length = 3;
        } else if ((first & 0xF8) == 0xF0 && i + 3 < text.size()) {
            value = ((first & 0x07) << 18) |
                    ((static_cast<unsigned char>(text[i + 1]) & 0x3F) << 12) |
                    ((static_cast<unsigned char>(text[i + 2]) & 0x3F) << 6) |
                    (static_cast<unsigned char>(text[i + 3]) & 0x3F);
            length = 4;
        }
        result.push_back(value);
        i += length;
    }
    return result;
}

std::string encode_utf8(CodePoint value) {
    std::string result;
    if (value <= 0x7F) {
        result.push_back(static_cast<char>(value));
    } else if (value <= 0x7FF) {
        result.push_back(static_cast<char>(0xC0 | (value >> 6)));
        result.push_back(static_cast<char>(0x80 | (value & 0x3F)));
    } else if (value <= 0xFFFF) {
        result.push_back(static_cast<char>(0xE0 | (value >> 12)));
        result.push_back(static_cast<char>(0x80 | ((value >> 6) & 0x3F)));
        result.push_back(static_cast<char>(0x80 | (value & 0x3F)));
    } else {
        result.push_back(static_cast<char>(0xF0 | (value >> 18)));
        result.push_back(static_cast<char>(0x80 | ((value >> 12) & 0x3F)));
        result.push_back(static_cast<char>(0x80 | ((value >> 6) & 0x3F)));
        result.push_back(static_cast<char>(0x80 | (value & 0x3F)));
    }
    return result;
}

bool is_space(CodePoint value) {
    return value == 0x20 || (value >= 0x09 && value <= 0x0D) ||
           value == 0x00A0 || value == 0x1680 ||
           (value >= 0x2000 && value <= 0x200A) || value == 0x2028 ||
           value == 0x2029 || value == 0x202F || value == 0x205F ||
           value == 0x3000;
}

std::vector<std::string> split_words(const std::string& text) {
    std::vector<std::string> words;
    std::string current;
    for (CodePoint value : decode_utf8(text)) {
        if (is_space(value)) {
            if (!current.empty()) {
                words.push_back(std::move(current));
                current.clear();
            }
        } else {
            current += encode_utf8(value);
        }
    }
    if (!current.empty()) {
        words.push_back(std::move(current));
    }
    return words;
}

std::size_t character_count(const std::string& text) {
    return decode_utf8(text).size();
}

bool is_letter_or_digit(CodePoint value) {
    return (value >= 'a' && value <= 'z') || (value >= 'A' && value <= 'Z') ||
           (value >= '0' && value <= '9') ||
           (value >= 0x0410 && value <= 0x044F) || value == 0x0401 ||
           value == 0x0451;
}

CodePoint lower_code_point(CodePoint value) {
    if (value >= 'A' && value <= 'Z') {
        return value + ('a' - 'A');
    }
    if (value >= 0x0410 && value <= 0x042F) {
        return value + 0x20;
    }
    if (value == 0x0401) {
        return 0x0451;
    }
    return value;
}

bool is_palindrome(const std::string& text) {
    std::vector<CodePoint> cleaned;
    for (CodePoint value : decode_utf8(text)) {
        if (is_letter_or_digit(value)) {
            cleaned.push_back(lower_code_point(value));
        }
    }
    return std::equal(cleaned.begin(), cleaned.end(), cleaned.rbegin());
}

std::string caesar_cipher(const std::string& text, int shift) {
    shift = ((shift % 26) + 26) % 26;
    std::string result;
    result.reserve(text.size());
    for (unsigned char value : text) {
        if (value >= 'A' && value <= 'Z') {
            result.push_back(static_cast<char>('A' + (value - 'A' + shift) % 26));
        } else if (value >= 'a' && value <= 'z') {
            result.push_back(static_cast<char>('a' + (value - 'a' + shift) % 26));
        } else {
            result.push_back(static_cast<char>(value));
        }
    }
    return result;
}

std::string trim_ascii(const std::string& value) {
    const std::size_t first = value.find_first_not_of(" \t\n\r");
    if (first == std::string::npos) {
        return "";
    }
    const std::size_t last = value.find_last_not_of(" \t\n\r");
    return value.substr(first, last - first + 1);
}

bool is_valid_email(const std::string& value) {
    static const std::regex pattern(
        R"([A-Za-z0-9._%+-]+@[A-Za-z0-9-]+(\.[A-Za-z0-9-]+)*\.[A-Za-z]{2,})");
    return std::regex_match(trim_ascii(value), pattern);
}

bool is_valid_phone(const std::string& value) {
    static const std::regex pattern(R"(\+?[0-9][0-9 ()-]{8,}[0-9])");
    const std::string cleaned = trim_ascii(value);
    const auto digits = std::count_if(cleaned.begin(), cleaned.end(), [](unsigned char c) {
        return std::isdigit(c) != 0;
    });
    return digits >= 10 && digits <= 15 && std::regex_match(cleaned, pattern);
}

bool is_valid_url(const std::string& value) {
    static const std::regex pattern(
        R"(https?://([A-Za-z0-9]([A-Za-z0-9-]{0,61}[A-Za-z0-9])?\.)+[A-Za-z]{2,}(:[0-9]{1,5})?(/[^\s]*)?)",
        std::regex_constants::icase);
    return std::regex_match(trim_ascii(value), pattern);
}

bool is_edge_punctuation(CodePoint value) {
    if (value < 128) {
        return std::ispunct(static_cast<unsigned char>(value)) != 0;
    }
    return value == 0x00AB || value == 0x00BB || value == 0x2013 ||
           value == 0x2014 || value == 0x2018 || value == 0x2019 ||
           value == 0x201A || value == 0x201C || value == 0x201D ||
           value == 0x2026;
}

std::string trim_edge_punctuation(const std::string& word) {
    const auto characters = decode_utf8(word);
    std::size_t first = 0;
    std::size_t last = characters.size();
    while (first < last && is_edge_punctuation(characters[first])) {
        ++first;
    }
    while (last > first && is_edge_punctuation(characters[last - 1])) {
        --last;
    }
    std::string result;
    for (std::size_t i = first; i < last; ++i) {
        result += encode_utf8(characters[i]);
    }
    return result;
}

std::string longest_word(const std::string& text) {
    std::string result;
    std::size_t longest_length = 0;
    for (const std::string& token : split_words(text)) {
        const std::string word = trim_edge_punctuation(token);
        const std::size_t length = character_count(word);
        if (length > longest_length) {
            result = word;
            longest_length = length;
        }
    }
    return result;
}

std::string pad_right(const std::string& text, std::size_t width) {
    const std::size_t length = character_count(text);
    return text + std::string(width > length ? width - length : 0, ' ');
}

std::string pad_left(const std::string& text, std::size_t width) {
    const std::size_t length = character_count(text);
    return std::string(width > length ? width - length : 0, ' ') + text;
}

void print_student_table() {
    const std::vector<std::pair<std::string, std::pair<int, double>>> students = {
        {"Иван", {25, 4.50}},
        {"Мария", {22, 4.85}},
        {"Пётр", {30, 4.20}},
        {"Анна", {20, 4.95}},
    };
    const std::size_t name_width = 5;
    const std::size_t age_width = 7;
    const std::size_t score_width = 4;
    const std::string separator(40, '-');
    std::cout << pad_right("Имя", name_width) << "  " << pad_left("Возраст", age_width)
              << "  " << pad_left("Балл", score_width) << "\n";
    std::cout << separator << "\n";
    double total = 0.0;
    for (const auto& student : students) {
        total += student.second.second;
        std::ostringstream score;
        score << std::fixed << std::setprecision(2) << student.second.second;
        std::cout << pad_right(student.first, name_width) << "  "
                  << pad_left(std::to_string(student.second.first), age_width) << "  "
                  << pad_left(score.str(), score_width) << "\n";
    }
    std::cout << separator << "\n";
    std::cout << "Средний балл " << std::fixed << std::setprecision(2)
              << total / static_cast<double>(students.size()) << "\n";
}

std::string read_line(const std::string& prompt) {
    std::cout << prompt;
    std::string value;
    std::getline(std::cin, value);
    return value;
}

int run_task(int task_number) {
    if (task_number == 1) {
        const std::string text = read_line("Введите строку: ");
        std::cout << "Количество слов: " << split_words(text).size() << "\n";
    } else if (task_number == 2) {
        const std::string text = read_line("Введите строку: ");
        std::cout << "Палиндром: " << (is_palindrome(text) ? "да" : "нет") << "\n";
    } else if (task_number == 3) {
        const std::string text = read_line("Введите текст: ");
        const std::string shift_text = read_line("Введите сдвиг K: ");
        try {
            const int shift = std::stoi(shift_text);
            std::cout << "Результат: " << caesar_cipher(text, shift) << "\n";
        } catch (const std::exception&) {
            std::cout << "Ошибка: сдвиг должен быть целым числом.\n";
            return 2;
        }
    } else if (task_number == 4) {
        const std::string email = read_line("Email: ");
        const std::string phone = read_line("Телефон: ");
        const std::string url = read_line("URL: ");
        std::cout << "Email корректен: " << (is_valid_email(email) ? "да" : "нет") << "\n";
        std::cout << "Телефон корректен: " << (is_valid_phone(phone) ? "да" : "нет") << "\n";
        std::cout << "URL корректен: " << (is_valid_url(url) ? "да" : "нет") << "\n";
    } else if (task_number == 5) {
        print_student_table();
    } else if (task_number == 6) {
        const std::string text = read_line("Введите текст: ");
        const std::string word = longest_word(text);
        if (word.empty()) {
            std::cout << "В тексте нет слов.\n";
        } else {
            std::cout << "Самое длинное слово: " << word << " (" << character_count(word)
                      << " символов)\n";
        }
    } else {
        std::cout << "Номер задания должен быть от 1 до 6.\n";
        return 2;
    }
    return 0;
}

}  // namespace

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    if (argc < 2) {
        std::cout << "Использование: lab7.exe <номер задания 1-6>\n";
        std::cout << "Задания 1-5 — основные; задание 6 — вариант 2.\n";
        return 0;
    }
    if (argc != 2) {
        std::cout << "Ошибка: укажите ровно один номер задания.\n";
        return 2;
    }
    try {
        std::size_t parsed = 0;
        const std::string argument = argv[1];
        const int task_number = std::stoi(argument, &parsed);
        if (parsed != argument.size()) {
            std::cout << "Ошибка: номер задания должен быть целым числом.\n";
            return 2;
        }
        return run_task(task_number);
    } catch (const std::exception&) {
        std::cout << "Ошибка: номер задания должен быть целым числом.\n";
        return 2;
    }
}

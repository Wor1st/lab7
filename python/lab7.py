"""Лабораторная работа № 7: обработка строк и текста."""

from __future__ import annotations

import re
import sys
from collections.abc import Sequence


EMAIL_PATTERN = re.compile(
    r"[A-Za-z0-9._%+-]+@[A-Za-z0-9-]+(?:\.[A-Za-z0-9-]+)*\.[A-Za-z]{2,}"
)
URL_PATTERN = re.compile(
    r"https?://(?:[A-Za-z0-9](?:[A-Za-z0-9-]{0,61}[A-Za-z0-9])?\.)+"
    r"[A-Za-z]{2,}(?::\d{1,5})?(?:/[^\s]*)?",
    re.IGNORECASE,
)
PHONE_PATTERN = re.compile(r"\+?[0-9][0-9 ()-]{8,}[0-9]")
EDGE_PUNCTUATION = "\"'.,;:!?()[]{}<>«»„“”‘’—–…"

STUDENTS = (
    ("Иван", 25, 4.50),
    ("Мария", 22, 4.85),
    ("Пётр", 30, 4.20),
    ("Анна", 20, 4.95),
)


def count_words(text: str) -> int:
    """Считает фрагменты, разделённые пробельными символами."""
    return len(text.split())


def normalized_alphanumeric(text: str) -> str:
    """Оставляет буквы и цифры, приводя Unicode-текст к нижнему регистру."""
    return "".join(character.casefold() for character in text if character.isalnum())


def is_palindrome(text: str) -> bool:
    """Проверяет палиндром без учёта регистра, пробелов и пунктуации."""
    cleaned = normalized_alphanumeric(text)
    return cleaned == cleaned[::-1]


def caesar_cipher(text: str, shift: int) -> str:
    """Сдвигает латинские буквы; остальные символы не меняет."""
    shift %= 26
    result: list[str] = []
    for character in text:
        if "A" <= character <= "Z":
            base = ord("A")
        elif "a" <= character <= "z":
            base = ord("a")
        else:
            result.append(character)
            continue
        result.append(chr((ord(character) - base + shift) % 26 + base))
    return "".join(result)


def is_valid_email(value: str) -> bool:
    """Проверяет базовую структуру email-адреса."""
    return EMAIL_PATTERN.fullmatch(value.strip()) is not None


def is_valid_phone(value: str) -> bool:
    """Проверяет формат телефона и наличие от 10 до 15 цифр."""
    cleaned = value.strip()
    digit_count = sum(character.isdigit() for character in cleaned)
    return 10 <= digit_count <= 15 and PHONE_PATTERN.fullmatch(cleaned) is not None


def is_valid_url(value: str) -> bool:
    """Проверяет URL с протоколом HTTP или HTTPS и доменным именем."""
    return URL_PATTERN.fullmatch(value.strip()) is not None


def format_student_table(
    students: Sequence[tuple[str, int, float]] = STUDENTS,
) -> str:
    """Формирует таблицу оценок и строку со средним баллом."""
    name_width = max(len("Имя"), *(len(name) for name, _, _ in students))
    age_width = max(len("Возраст"), *(len(str(age)) for _, age, _ in students))
    score_width = max(len("Балл"), 5)
    separator = "-" * 40
    lines = [
        f"{'Имя':<{name_width}}  {'Возраст':>{age_width}}  {'Балл':>{score_width}}",
        separator,
    ]
    for name, age, score in students:
        lines.append(
            f"{name:<{name_width}}  {age:>{age_width}}  {score:>{score_width}.2f}"
        )
    average = sum(score for _, _, score in students) / len(students)
    lines.extend((separator, f"Средний балл {average:.2f}"))
    return "\n".join(lines)


def trim_edge_punctuation(word: str) -> str:
    """Удаляет знаки пунктуации в начале и конце слова."""
    return word.strip(EDGE_PUNCTUATION)


def longest_word(text: str) -> str:
    """Возвращает первое самое длинное слово, пропуская пустые токены."""
    words = (trim_edge_punctuation(word) for word in text.split())
    return max(words, key=len, default="")


def _read_line(prompt: str) -> str:
    try:
        return input(prompt)
    except EOFError:
        return ""


def run_task(task_number: int) -> int:
    if task_number == 1:
        text = _read_line("Введите строку: ")
        print(f"Количество слов: {count_words(text)}")
    elif task_number == 2:
        text = _read_line("Введите строку: ")
        result = "да" if is_palindrome(text) else "нет"
        print(f"Палиндром: {result}")
    elif task_number == 3:
        text = _read_line("Введите текст: ")
        try:
            shift = int(_read_line("Введите сдвиг K: "))
        except ValueError:
            print("Ошибка: сдвиг должен быть целым числом.")
            return 2
        print(f"Результат: {caesar_cipher(text, shift)}")
    elif task_number == 4:
        email = _read_line("Email: ")
        phone = _read_line("Телефон: ")
        url = _read_line("URL: ")
        print(f"Email корректен: {'да' if is_valid_email(email) else 'нет'}")
        print(f"Телефон корректен: {'да' if is_valid_phone(phone) else 'нет'}")
        print(f"URL корректен: {'да' if is_valid_url(url) else 'нет'}")
    elif task_number == 5:
        print(format_student_table())
    elif task_number == 6:
        text = _read_line("Введите текст: ")
        word = longest_word(text)
        if word:
            print(f"Самое длинное слово: {word} ({len(word)} символов)")
        else:
            print("В тексте нет слов.")
    else:
        print("Номер задания должен быть от 1 до 6.")
        return 2
    return 0


def main(arguments: Sequence[str] | None = None) -> int:
    args = list(sys.argv[1:] if arguments is None else arguments)
    if not args:
        print("Использование: py python/lab7.py <номер задания 1–6>")
        print("Задания 1–5 — основные; задание 6 — вариант 2.")
        return 0
    if len(args) != 1:
        print("Ошибка: укажите ровно один номер задания.")
        return 2
    try:
        task_number = int(args[0])
    except ValueError:
        print("Ошибка: номер задания должен быть целым числом.")
        return 2
    return run_task(task_number)


if __name__ == "__main__":
    raise SystemExit(main())
